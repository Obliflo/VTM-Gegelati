#include "encWrapper.h"
// const std::vector<double> EncWrapper::actions{-10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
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

EncWrapper::EncWrapper(double lambda): LearningEnvironment(actions.size()), lambda(lambda), data(7) {
  data.at(0).setPointer(&this->CU_state.w);             // width
  data.at(1).setPointer(&this->CU_state.h);             // height
  data.at(2).setPointer(&this->CU_state.depth);         // Depth
  data.at(3).setPointer(&this->CU_state.average);       // average
  data.at(4).setPointer(&this->CU_state.variance);      // variance
  data.at(5).setPointer(&this->CU_state.near_average);  // n_average
  data.at(6).setPointer(&this->CU_state.near_variance); // n_variance
}

EncWrapper::EncWrapper(const EncWrapper& other): LearningEnvironment(other), lambda(other.lambda), data(other.data) {
  data.at(0).setPointer(&this->CU_state.w);             // width
  data.at(1).setPointer(&this->CU_state.h);             // height
  data.at(2).setPointer(&this->CU_state.depth);         // Depth
  data.at(3).setPointer(&this->CU_state.average);       // average
  data.at(4).setPointer(&this->CU_state.variance);      // variance
  data.at(5).setPointer(&this->CU_state.near_average);  // n_average
  data.at(6).setPointer(&this->CU_state.near_variance); // n_variance
}

Learn::LearningEnvironment* EncWrapper::clone() const {
    return new EncWrapper(*this);
}

bool EncWrapper::isCopyable() const {
    return true;
}

std::vector<std::reference_wrapper<const Data::DataHandler>> EncWrapper::getDataSources(void) {
    std::vector<std::reference_wrapper<const Data::DataHandler>> result;

    result.push_back(this->data.at(0));
    result.push_back(this->data.at(1));
    result.push_back(this->data.at(2));
    result.push_back(this->data.at(3));
    result.push_back(this->data.at(4));

    return result;
}

void EncWrapper::reset(size_t seed, Learn::LearningMode mode, uint16_t iterationNumber, uint64_t generationNumber) {
    // TODO : change input file based on seed/iterationNumber/generationNumber
    accumulated_reward = 0.0;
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
    (char*) "-i",
    (char*) ROOT_DIR "/data/museum_small.yuv",
    (char*) "-b",
    (char*) "/dev/null",
  };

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

  // TODO Inject the method to use the Agent for QP selection
  encApp->getEncLib()->getCuEncoder()->getAgentQP = std::bind(EncWrapper::getAction, this, std::placeholders::_1);
  encApp->getEncLib()->getGOPEncoder()->recon_callback = std::bind(EncWrapper::reconCallback, this, std::placeholders::_1);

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

void EncWrapper::doAction(double actionID) {
    // TODO should put the given QP in a variable that will then be accessed by VTM
}

double EncWrapper::getScore(void) const {
    // TODO compare bitrate and reward lower bitrate score += -bitrate
    // and also reward semantic fidelity (so compute semantic map and difference to original)
    // should use a parameter to see how important the two are to each other
    return accumulated_reward;
}

bool EncWrapper::isTerminal(void) const {
    // TODO : should return true when encoding is finished
    return false;
}

int EncWrapper::getAction(EncWrapper *wrapper, State state) {
  // Set the state
  wrapper->CU_state = state;

  if (wrapper->la_act == nullptr) {
    return 0;
  }
  
  // Get the actions
  std::vector<double> actions = wrapper->la_act();
  double action = wrapper->actions[actions.front()]; 
  
  // Return action
  return action;
}


void EncWrapper::reconCallback(EncWrapper *wrapper, Picture* pic) {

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
  wrapper->accumulated_reward += -(wrapper->lambda * dist + fracBits);
#endif
}