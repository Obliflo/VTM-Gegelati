import os
import subprocess
import csv
import re
from dotenv import load_dotenv
from concurrent.futures import ProcessPoolExecutor

load_dotenv()

# --- Configuration ---
IMAGES_DIR = os.path.realpath(os.getenv("IMAGES_DIR"))
OUTPUT_DIR = os.path.realpath(os.getenv("OUTPUT_DIR"))
VTM_ENCODER_BIN = os.path.realpath(os.getenv("VTM_ENCODER_BIN"))
VTM_CONFIG_BIN = os.path.realpath(os.getenv("VTM_CONFIG_BIN"))
QPS = [int(qp) for qp in os.getenv("QPS", "22,27,32,37").split(",")]
EXTENSIONS = (".png", ".jpg", ".tiff")
CSV_FILE=os.path.realpath(os.getenv("CSV_FILE"))
CROP_WIDTH = int(os.getenv("CROP_WIDTH", "576"))
CROP_HEIGHT = int(os.getenv("CROP_HEIGHT", "576"))

os.makedirs(OUTPUT_DIR, exist_ok=True)

def run_cmd(cmd):
    return subprocess.check_output(cmd, shell=True, stderr=subprocess.STDOUT).decode()

def get_image_info(path):
    cmd = f'ffprobe -v error -select_streams v:0 -show_entries stream=width,height,pix_fmt -of csv=p=0 "{path}"'
    info = run_cmd(cmd).strip().split(',')
    return info[0], info[1], info[2]

def get_yuv_format(pix_fmt):
    # Map common FFmpeg pixel formats to bit depth
    # This handles typical formats (rgb24, gbrp, etc.)
    bit_depth_map = {
        'rgb24': 8, 'bgr24': 8, 'yuv420p': 8, 'yuv444p': 8,
        'rgb48': 16, 'bgr48': 16, 'yuv444p16le': 16,
        'rgb48be': 16, 'bgr48be': 16
    }
    
    depth = bit_depth_map.get(pix_fmt)
    if not depth:
        depth = 8 # Default

    mapping = {
        8: "yuv444p",
        10: "yuv444p10le",
        12: "yuv444p12le",
        14: "yuv444p14le",
        16: "yuv444p16le"
    }
    return mapping.get(depth, "yuv444p"), depth

def convert_to_yuv(input_path, output_path, pix_fmt):
    yuv_fmt, depth = get_yuv_format(pix_fmt)
    cmd = f'ffmpeg -y -i "{input_path}" -vf "crop={CROP_WIDTH}:{CROP_HEIGHT}" -pix_fmt {yuv_fmt} -f rawvideo "{output_path}"'
    run_cmd(cmd)
    return depth

def encode_vtm(cfg_path, qp):
    cmd = f'{VTM_ENCODER_BIN} -c {VTM_CONFIG_BIN} -c {cfg_path} -q {qp}'
    output = run_cmd(cmd)
    
    bits = re.search(r"POC\s+\d+.*?(\d+)\s+bits", output)
    dist = re.search(r"(\d+)\s+a\s+[\d.]+\s+[\d.]+\s+[\d.]+\s+[\d.]+\s+([\d.]+)", output)
    
    print(bits.group(1), dist.group(2))
    return qp, int(bits.group(1)) if bits else 0, float(dist.group(2)) if dist else 0.0

def process_image(file):
    img_path = os.path.join(IMAGES_DIR, file)
    _, _, pix_fmt = get_image_info(img_path)
    raw_path = os.path.join(OUTPUT_DIR, f"{os.path.splitext(file)[0]}.yuv")
    depth = convert_to_yuv(img_path, raw_path, pix_fmt)

    raw_path_relative = os.path.relpath(raw_path, IMAGES_DIR)
    row = {"file": raw_path_relative, "width": f"{CROP_WIDTH}", "height": f"{CROP_HEIGHT}", "pix_fmt": f"{pix_fmt}", "bit_depth": f"{depth}", "raw_bits": os.path.getsize(raw_path) * 8}

    cfg_path = f"{raw_path}.cfg"
    with open(cfg_path, "w") as f:
        f.write(f"InputFile : {raw_path}\nInputBitDepth : {depth}\nInputChromaFormat : 444\n")
        f.write(f"SourceWidth : {CROP_WIDTH}\nSourceHeight : {CROP_HEIGHT}\nFramesToBeEncoded : 1\n")
        f.write(f'FrameRate : 24\nInternalBitDepth : {depth}\nBitstreamFile : /dev/null')
    
    # Parallelize QPs for this image
    with ProcessPoolExecutor(4) as executor:
        futures = [executor.submit(encode_vtm, cfg_path, qp) for qp in QPS]
        for future in futures:
            qp, bits, dist = future.result()
            row[f"bits_QP{qp}"] = bits
            row[f"dist_QP{qp}"] = dist
            
    return row

def main():
    # Load existing processed files
    processed_files = set()
    existing_results = []
    if os.path.exists(CSV_FILE):
        with open(CSV_FILE, "r", newline="") as f:
            reader = csv.DictReader(f)
            for row in reader:
                existing_results.append(row)
                # Identify image from raw_path
                filename = os.path.basename(row["file"]).replace(".yuv", "")
                # Match back to original extension
                processed_files.add(filename)

    all_files = [f for f in os.listdir(IMAGES_DIR) if f.lower().endswith(EXTENSIONS)]
    # Filter files whose stem (without extension) is not in processed_files
    files_to_process = [f for f in all_files if os.path.splitext(f)[0] not in processed_files]
    
    if not files_to_process:
        print("No new files to process.")
        return

    print(f"Processing {len(files_to_process)} new files...")
    with ProcessPoolExecutor(2) as executor:
        new_results = list(executor.map(process_image, files_to_process))

    total_results = existing_results + new_results
    
    if total_results:
        keys = total_results[0].keys()
        with open(CSV_FILE, "w", newline="") as f:
            dict_writer = csv.DictWriter(f, fieldnames=keys)
            dict_writer.writeheader()
            dict_writer.writerows(total_results)

if __name__ == "__main__":
    main()