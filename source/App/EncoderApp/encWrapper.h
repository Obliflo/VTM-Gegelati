
#ifndef ENC_WRAPPER_H
#define ENC_WRAPPER_H 

#include <functional>
#include <gegelati.h>

#include "EncApp.h"

class EncWrapper : public Learn::LearningEnvironment {
public:
	static const std::vector<double> actions;

    std::function<void()> la_act;
    EncApp* m_encApp;
    
    EncWrapper();
    EncWrapper(const EncWrapper& other);

    Learn::LearningEnvironment* clone() const override;

    bool isCopyable() const override;

    virtual std::vector<std::reference_wrapper<const Data::DataHandler>> getDataSources(void) override;

    virtual void reset(size_t seed, Learn::LearningMode mode, uint16_t iterationNumber = 0, uint64_t generationNumber = 0) override;

    virtual void doAction(double actionID) override;

    virtual double getScore(void) const override;

    virtual bool isTerminal(void) const override;
};


#endif