
#ifndef ENC_WRAPPER_H
#define ENC_WRAPPER_H 

#include <functional>
#include <gegelati.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "EncApp.h"
#include "EncLibCommon.h"

class EncWrapper : public Evaluation::ReinforcementEnvironment {
private:
    double lambda;
    int chosenQP; // Set by doAction and used in la_act 
public:
	static const std::vector<double> actions;

    std::function<void(void)> la_act = nullptr;
    EncApp* encApp = nullptr;
    double accumulated_reward;

    EncWrapper(double _lambda);
    EncWrapper(const EncWrapper& other);

	virtual std::shared_ptr<ReinforcementEnvironment> cloneSharedPtr() const override;

    bool isCopyable() const override;

    virtual void reset(size_t seed = 0) override;

    virtual void doAction(const Data::DataValue& action) override;

    virtual double getLastReward(void) const override;

    virtual bool isTerminal(void) const override;

    static int getAction(EncWrapper *wrapper, State state);

    static void reconCallback(EncWrapper *wrapper, Picture* pic);

private:
    // encode file (like the encmain.cpp) 
    void encode(void);
};


#endif // ENC_WRAPPER_H