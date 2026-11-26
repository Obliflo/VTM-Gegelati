
#ifndef EVENT_REINFORCEMENT_PROBLEM_H
#define EVENT_REINFORCEMENT_PROBLEM_H

#include <gegelati.h>

class EventReinforcementProblem : public Evaluation::ReinforcementProblem {
public:
  EventReinforcementProblem(const std::shared_ptr<Evaluation::ReinforcementEnvironment>& env, uint64_t problemSeed = 0,
                            std::string name = "EventReinforcementProblem")
    : ReinforcementProblem(env, problemSeed, std::move(name)) {};

  /**
   * \brief Return a copy of the problem with a copy of its environment, throw std::runtime_error if the environment cannot be copied.
   */
  virtual std::unique_ptr<Problem> cloneUniquePtr() const;

  /**
   * \brief Evaluate the individual with one episode per hash.
   *
   * Each episode resets the environment with the hash as seed, then the individual
   * react until the environment is terminal or its maximum number of steps is reached.
   */
  virtual void extractMetrics(
      const Individual& individual, Metrics::MetricMap& metrics,
      const std::set<uint64_t>& hashes) const override;

  static void getActions(const Individual* individual, Metrics::MetricMap* metrics, const uint64_t* hash,
                         const EventReinforcementProblem* problem);

  // static std::vector<double> getActions(TPG::TPGExecutionEngine* tee, const Learn::Job& job, uint64_t* nbActions);
};

#endif