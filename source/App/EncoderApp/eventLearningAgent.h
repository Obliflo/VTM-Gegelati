
#ifndef EVENT_LEARNING_AGENT_H
#define EVENT_LEARNING_AGENT_H

#include <gegelati.h>

class EventLearningAgent : public Learn::ParallelLearningAgent {
public:
  EventLearningAgent(Learn::LearningEnvironment& le, const Instructions::Set& iSet, const Learn::LearningParameters& p,
                     const TPG::TPGFactory& factory = TPG::TPGFactory())
    : Learn::ParallelLearningAgent(le, iSet, p, factory) {};

  std::shared_ptr<Learn::EvaluationResult> evaluateJob(TPG::TPGExecutionEngine& tee, const Learn::Job& job,
                                                       uint64_t generationNumber, Learn::LearningMode mode,
                                                       Learn::LearningEnvironment& le) const override;
  static std::vector<double> getActions(TPG::TPGExecutionEngine& tee, const Learn::Job& job, uint64_t& nbActions);
};

#endif