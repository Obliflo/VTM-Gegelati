#include "encWrapper.h"
const std::vector<double> EncWrapper::actions{2, 6, 10, 14, 18, 22, 26, 30, 34, 38, 42, 46, 50, 54, 58, 62, 66, 70};

EncWrapper::EncWrapper(): LearningEnvironment(actions.size()) {};

EncWrapper::EncWrapper(const EncWrapper& other): LearningEnvironment(other) {};

Learn::LearningEnvironment* EncWrapper::clone() const {
    return new EncWrapper(*this);
}

bool EncWrapper::isCopyable() const {
    return true;
}

std::vector<std::reference_wrapper<const Data::DataHandler>> EncWrapper::getDataSources(void) {
    std::vector<std::reference_wrapper<const Data::DataHandler>> result;
    // TODO Add data source
    // The data given by result should point to the data of attributes of this class
    // VTM should change these attributes when needed
    
    return result;
}

void EncWrapper::reset(size_t seed, Learn::LearningMode mode, uint16_t iterationNumber, uint64_t generationNumber) {
    // TODO : change input file based on seed/iterationNumber/generationNumber
    
    encode();
}

void EncWrapper::encode(void)
{
  // Create a new EncApp, set the options correctly
  int   argc   = 9;
  char* argv[] = {
    (char*) "./Encoder",
    (char*) "-c",
    (char*) ROOT_DIR "/cfg/encoder_intra_vtm.cfg",
    (char*) "-c",
    (char*) ROOT_DIR  "/cfg/museum_small.yuv.cfg",
    (char*) "-b",
    (char*) ROOT_DIR "/museum_small_gege.bin",
    (char*) "-o",
    (char*) ROOT_DIR "/museum_small_gege.yuv",   // TODO Change to use the correct config file
  };
  std::string                 SIMD;
  ProgramOptionsLite::Options opts;
  opts.addOptions()("SIMD", SIMD, std::string(""), "")("c", ProgramOptionsLite::parseConfigFile, "");
  ProgramOptionsLite::SilentReporter err;
  ProgramOptionsLite::scanArgv(opts, argc, (const char**) argv, err);

  std::fstream bitstream;
  EncLibCommon encLibCommon;
  initROM();   // TODO move in the main (values should be ReadOnly)

  encApp = new EncApp(bitstream, &encLibCommon);
  encApp->create();

  encApp->parseCfg(argc, argv);

  encApp->createLib(0);

  // TODO Inject the method to use the Agent for QP selection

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
  destroyROM();   // TODO move in the main (values should be ReadOnly)
}

void EncWrapper::doAction(double actionID) {
    // TODO should put the given QP in a variable that will then be accessed by VTM
}

double EncWrapper::getScore(void) const {
    // TODO compare bitrate and reward lower bitrate score += -bitrate
    // and also reward semantic fidelity (so compute semantic map and difference to original)
    // should use a parameter to see how important the two are to each other
    return 0.0;
}

bool EncWrapper::isTerminal(void) const {
    // TODO : should return true when encoding is finished
    return false;
}