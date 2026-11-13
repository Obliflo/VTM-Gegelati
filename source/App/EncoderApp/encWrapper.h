
#ifndef ENC_WRAPPER_H
#define ENC_WRAPPER_H 

#include <functional>
#include <gegelati.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "EncApp.h"
#include "EncLibCommon.h"

class EncWrapper : public Learn::LearningEnvironment {
private:
    double lambda;
public:
	static const std::vector<double> actions;

    std::function<std::vector<double>(void)> la_act = nullptr;
    EncApp* encApp = nullptr;
    State CU_state;
    std::vector<Data::PointerWrapper<double>> data;
    double accumulated_reward;

    EncWrapper(double _lambda);
    EncWrapper(const EncWrapper& other);

    Learn::LearningEnvironment* clone() const override;

    bool isCopyable() const override;

    virtual std::vector<std::reference_wrapper<const Data::DataHandler>> getDataSources(void) override;

    virtual void reset(size_t seed, Learn::LearningMode mode, uint16_t iterationNumber = 0, uint64_t generationNumber = 0) override;

    virtual void doAction(double actionID) override;

    virtual double getScore(void) const override;

    virtual bool isTerminal(void) const override;

    static int getAction(EncWrapper *wrapper, State state);

    static void reconCallback(EncWrapper *wrapper, Picture* pic);

private:
    // encode file (like the encmain.cpp) 
    void encode(void);
};


#endif // ENC_WRAPPER_H