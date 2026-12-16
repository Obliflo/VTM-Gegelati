
#ifndef ENC_WRAPPER_H
#define ENC_WRAPPER_H 

#include <functional>
#include <gegelati.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string.h>

#include "EncApp.h"
#include "EncLibCommon.h"

struct DatasetImage {
    std::string filename;
    size_t nbBitsOrig;
    size_t nbBitsQP22;
    size_t nbBitsQP27;
    size_t nbBitsQP32;
    size_t nbBitsQP37;

    float distQP22;
    float distQP27;
    float distQP32;
    float distQP37;
};

class EncWrapper : public Evaluation::ReinforcementEnvironment {
private:
    double lambda;
    int chosenQP; // Set by doAction and used in la_act 
    bool is_terminal;

    RNG::RNG rng;
    static std::vector<DatasetImage> dataset;
    int selectedImageIdx;

public:
	static const std::vector<double> actions;
    static std::string initialConfigPath;
    
    std::function<void(void)> la_act = nullptr;
    EncApp* encApp = nullptr;
    double accumulated_reward;
    char* inference_file = nullptr;
    char* result_file = (char *) ROOT_DIR "/result.yuv";

    EncWrapper(double _lambda);
    EncWrapper(const EncWrapper& other);

	virtual std::shared_ptr<ReinforcementEnvironment> cloneSharedPtr() const override;

    bool isCopyable() const override;

    virtual void reset(size_t seed = 0) override;

    virtual void applyAction(const Data::DataValue& action) override;

    virtual double getLastReward(void) const override;

    virtual bool isTerminal(void) const override;

    static int getAction(EncWrapper *wrapper, State state);

    static void reconCallback(EncWrapper *wrapper, Picture* pic, double psnr);

    static void setUpDataset(const char* csvFile, const char* rootPath);

private:
    // encode file (like the encmain.cpp) 
    void encode(void);
};


#endif // ENC_WRAPPER_H