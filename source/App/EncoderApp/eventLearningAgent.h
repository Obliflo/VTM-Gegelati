
#ifndef EVENT_LEARNING_AGENT_H
#define EVENT_LEARNING_AGENT_H

#include <gegelati.h>

class EventLearningAgent : public Learn::ParallelLearningAgent {
public:
    std::shared_ptr<Learn::EvaluationResult> evaluateJob(
            TPG::TPGExecutionEngine& tee, const Learn::Job& job,
            uint64_t generationNumber, Learn::LearningMode mode,
            Learn::LearningEnvironment& le) const override;
    void action_command(
            TPG::TPGExecutionEngine& tee, const Learn::Job& job,
            Learn::LearningEnvironment& le, uint64_t& nbActions) const;
};


#endif