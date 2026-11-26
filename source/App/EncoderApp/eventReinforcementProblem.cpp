
#include "eventReinforcementProblem.h"
#include "encWrapper.h"

std::unique_ptr<Evaluation::Problem> EventReinforcementProblem::cloneUniquePtr() const
{
  if(this->env->isCopyable()) {
    return std::make_unique<EventReinforcementProblem>(this->env->cloneSharedPtr(), this->problemSeed, this->getName());
  } else {
    throw std::runtime_error("Evaluation::ReinforcementProblem::cloneUniquePtr: Cannot clone problem with unclonable environment");
  }
}

void EventReinforcementProblem::extractMetrics(const Individual& individual, Metrics::MetricMap& metrics,
                                               const std::set<uint64_t>& hashes) const
{
  for (const uint64_t& hash: hashes)
  {    
    // Give the LE a callback to call when an action must be made
    static_cast<EncWrapper&>(*this->env).la_act = std::bind(&EventReinforcementProblem::getActions, &individual, &metrics, &hash, this);

    // Reset the Environment
    this->env->reset(hash);

    // Extract at the end of episode and extract compute metric
    metrics.extractionEnd(hash, individual, *this);
  }
}

void EventReinforcementProblem::getActions(const Individual* individual, Metrics::MetricMap* metrics,
                                           const uint64_t* hash, const EventReinforcementProblem* problem)
{
    // Get input sources
    const std::vector<Data::DataValue>& inputSources = problem->env->getDataSources();

    // Extract before execution (can be interpreted as "after environment action")
    metrics->extractBeforeExecution(*hash, *individual, inputSources, *problem);

    // Execute individual
    Data::DataValue executionReturn = individual->execute(inputSources);

    // Extract after execution
    metrics->extractAfterExecution(*hash, *individual, executionReturn, *problem);

    // Do environment action
    problem->env->doAction(executionReturn);
}
