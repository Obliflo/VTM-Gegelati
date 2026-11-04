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

void EncWrapper::reset(size_t seed, Learn::LearningMode mode, uint16_t iterationNumber = 0, uint64_t generationNumber = 0) {
    // TODO destroy the EncApp and set it to null, init the encApp and launch an encoding 
    // TODO add a destructor to free the encApp at the end of everything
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