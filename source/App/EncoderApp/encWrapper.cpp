#include "encWrapper.h"

const std::vector<double> EncWrapper::actions{
  22, 
  // 23, 
  // 24, 
  // 25, 
  // 26, 
  27, 
  // 28, 
  // 29, 
  30, 
  // 31, 
  // 32, 
  33, 
  // 34, 
  // 35, 
  36, 
  // 37, 
  // 38,
  39, 
  // 40, 
  // 41, 
  42, 
  // 43, 
  // 44, 
  45, 
  // 46, 
  // 47, 
  // 48, 
  // 49, 
  50, 
  // 51, 
  // 52, 
  // 53, 
  // 54, 
  55,
};

std::vector<DatasetImage> EncWrapper::dataset;
std::string EncWrapper::initialConfigPath = "";

EncWrapper::EncWrapper(double lambda)
  : ReinforcementEnvironment({ Dimensions::Requirement(Data::DataType::type<double>({ 7 })),
                               Dimensions::Requirement(Data::DataType::type<int16_t>({ 128, 128 })) },
                             Dimensions::Requirement(Data::DataType::type<size_t>(),
                                                     Constraints::NumericRange<size_t>::atMost(actions.size())))
  , lambda(lambda)
{
  this->dataSources.push_back(Data::DataValue::zeros<double>({ 7 }));
  this->dataSources.push_back(Data::DataValue::zeros<int16_t>({ 128, 128 }));
}

std::shared_ptr<Evaluation::ReinforcementEnvironment> EncWrapper::cloneSharedPtr() const {
    return std::make_shared<EncWrapper>(this->lambda);
}

bool EncWrapper::isCopyable() const {
    return true;
}

void EncWrapper::setUpDataset(const char* csvFile, const char* rootPath) {
  std::ifstream file(csvFile);
  std::string line;

  if (!file.is_open()) return;

  // Skip header
  std::getline(file, line);

  while (std::getline(file, line)) {
      std::stringstream ss(line);
      std::string value;
      std::vector<std::string> row;

      while (std::getline(ss, value, ',')) {
          row.push_back(value);
      }
      if (row.size() < 13) continue;

      DatasetImage img;
      img.filename   = rootPath + row[0] + ".cfg";
      img.nbBitsOrig  = std::stoull(row[5]);
      img.nbBitsQP22  = std::stoull(row[6]);
      img.nbBitsQP27  = std::stoull(row[8]);
      img.nbBitsQP32  = std::stoull(row[10]);
      img.nbBitsQP37  = std::stoull(row[12]);
      img.distQP22    = std::stof(row[7]);
      img.distQP27    = std::stof(row[9]);
      img.distQP32    = std::stof(row[11]);
      img.distQP37    = std::stof(row[13]);

      EncWrapper::dataset.push_back(img);
  }
}

void EncWrapper::reset(size_t seed) {
  this->rng.setSeed(seed);

  selectedImageIdx = this->rng.getUnsignedInt64(0, EncWrapper::dataset.size() - 1);
  accumulated_reward = 0.0;
  is_terminal = false;
  encode();
}

void EncWrapper::encode(void)
{
  if (EncWrapper::initialConfigPath.compare("") == 0) {
    return;
  }
  // Create a new EncApp, set the options correctly
  std::vector<std::string> strings{ 
    "./Encoder", "-v", "0",
    "-c", EncWrapper::initialConfigPath,
  };
  if (!inference_file) {
    strings.push_back("-c");
    strings.push_back(dataset[selectedImageIdx].filename);
  } else {
    strings.push_back("-c");
    strings.push_back(inference_file);
    strings.push_back("-o");
    strings.push_back(result_file);
  }

  std::vector<char*> cstrings;
  cstrings.reserve(strings.size());

  for (size_t i = 0; i < strings.size(); i++) {
    cstrings.push_back(const_cast<char*>(strings[i].c_str()));
  }

  int argc = cstrings.size();
  char** argv = &cstrings[0];

  std::string                 SIMD;
  ProgramOptionsLite::Options opts;
  opts.addOptions()("SIMD", SIMD, std::string(""), "")("c", ProgramOptionsLite::parseConfigFile, "");
  ProgramOptionsLite::SilentReporter err;
  ProgramOptionsLite::scanArgv(opts, argc, (const char**) argv, err);

  std::fstream bitstream;
  EncLibCommon encLibCommon;

  encApp = new EncApp(bitstream, &encLibCommon);
  encApp->create();

  encApp->parseCfg(argc, argv);

  encApp->createLib(0);

  // Inject the methods to use the Agent for QP selection
  encApp->getEncLib()->getCuEncoder()->getAgentQP = std::bind(EncWrapper::getAction, this, std::placeholders::_1);
  encApp->getEncLib()->getGOPEncoder()->recon_callback = std::bind(EncWrapper::reconCallback, this, std::placeholders::_1, std::placeholders::_2);

  // Start the encoding
  bool eos = false;

  while (!eos)
  {
    // read GOP
    bool keepLoop = true;
    while (keepLoop)
    {
      keepLoop = encApp->encodePrep(eos);
    }
    // encode GOP
    keepLoop = true;
    while (keepLoop)
    {
      keepLoop = encApp->encode();
    }
  }
  if (encApp->getNNPostFilterEnabled())
  {
    encApp->applyNnPostFilter();
  }

  // Destroy EncApp and set the attribute to nullptr
  encApp->destroyLib();

  // destroy application encoder class per layer
  encApp->destroy();

  delete encApp;
  encApp = nullptr;
}

void EncWrapper::applyAction(const Data::DataValue& action) {
    chosenQP = actions[action.getScalar<size_t>()];
}

double EncWrapper::getLastReward(void) const {
    return accumulated_reward;
}

bool EncWrapper::isTerminal(void) const {
    return is_terminal;
}

int EncWrapper::getAction(EncWrapper *wrapper, State state) {
  // Set the state
  wrapper->dataSources.at(0).setScalarAt(state.w,             0);
  wrapper->dataSources.at(0).setScalarAt(state.h,             1);
  wrapper->dataSources.at(0).setScalarAt(state.depth,         2);
  wrapper->dataSources.at(0).setScalarAt(state.average,       3);
  wrapper->dataSources.at(0).setScalarAt(state.variance,      4);
  wrapper->dataSources.at(0).setScalarAt(state.near_average,  5);
  wrapper->dataSources.at(0).setScalarAt(state.near_variance, 6);

  wrapper->dataSources[1] = Data::DataValue::array2d<std::vector<std::vector<int16_t>>>(*state.cu_pixels);

  if (wrapper->la_act == nullptr) {
    return 0;
  }
  
  // Get the actions
  wrapper->la_act();

  return wrapper->chosenQP;
}


void EncWrapper::reconCallback(EncWrapper *wrapper, Picture* pic, double psnr) {
  wrapper->is_terminal = true;
  // Get the distortion and bits used by the encoder
  uint64_t dist = pic->cs->dist;
  uint64_t fracBits = pic->cs->fracBits;
#if USE_SEGMENTATION
  // Get the reconstructed image
  PelUnitBuf picYuvRec = pic->getRecoBuf();
  PelBuf picY = picYuvRec.get(COMPONENT_Y);
  PelBuf picCr = picYuvRec.get(COMPONENT_Cr);
  PelBuf picCb = picYuvRec.get(COMPONENT_Cb);

  int height = picY.height;
  int width = picY.width;
  int stride = picY.stride;

  cv::Mat matY(
    height,
    width,
    CV_16UC1,
    picY.buf,
    stride * sizeof(Pel)
  );
  
  cv::Mat matCr(
    height,
    width,
    CV_16UC1,
    picCr.buf,
    stride * sizeof(Pel)
  );
  
  cv::Mat matCb(
    height,
    width,
    CV_16UC1,
    picCb.buf,
    stride * sizeof(Pel)
  );
  
  cv::Mat matY8, matCb8, matCr8;
  matY.convertTo(matY8, CV_8U, 255.0 / 4091.0);
  matCr.convertTo(matCr8, CV_8U, 255.0 / 4091.0);
  matCb.convertTo(matCb8, CV_8U, 255.0 / 4091.0);

  cv::Mat channels[3] = {matY8, matCr8, matCb8};
  cv::Mat matRecon;
  cv::merge(channels, 3, matRecon);
  cv::cvtColor(matRecon, matRecon, cv::COLOR_YCrCb2BGR);

  // TODO : Segmentation & diff between original
  // Model should be initialized before hand

  // Update reward
  wrapper->accumulated_reward += 0.0;
#else
  // Update reward
  DatasetImage image = EncWrapper::dataset[wrapper->selectedImageIdx];
  double compression = ((double) image.nbBitsOrig) / (fracBits >> SCALE_BITS);
  wrapper->accumulated_reward += (compression < 200) ? (compression - 200) * 10 : 0;
  wrapper->accumulated_reward += psnr;
#endif
}