
#include "eventLearningAgent.h"
#include "encWrapper.h"

std::shared_ptr<Learn::EvaluationResult> EventLearningAgent::evaluateJob(
            TPG::TPGExecutionEngine& tee, const Learn::Job& job,
            uint64_t generationNumber, Learn::LearningMode mode,
            Learn::LearningEnvironment& le) const
{
    // Only consider the first root of jobs
    const TPG::TPGVertex* root = job.getRoot();

    // Skip the root evaluation process if enough evaluations were already
    // performed. In the evaluation mode only.
    std::shared_ptr<Learn::EvaluationResult> previousEval;
    if (mode == Learn::LearningMode::TRAINING &&
        this->isRootEvalSkipped(*root, previousEval)) {
        return previousEval;
    }

    // Init results
    double result = 0.0;

    // Init utility
    double utility = 0.0;

    // Number of evaluations
    uint64_t nbEvaluation = (mode == Learn::LearningMode::TRAINING)
                                ? this->params.nbIterationsPerPolicyEvaluation
                                : this->params.nbIterationsPerPolicyValidation;

    // Init global selection metric
    std::shared_ptr<Selector::SelectionMetrics> globalSelectionMetrics =
        this->selector->createSelectionMetrics();

    globalSelectionMetrics->initMetrics(root, le);

    // Evaluate nbIteration times
    for (auto iterationNumber = 0; iterationNumber < nbEvaluation;
         iterationNumber++) {
        // Compute a Hash
        Data::Hash<uint64_t> hasher;
        uint64_t hash = hasher(generationNumber) ^ hasher(iterationNumber);

        // Init selectionMetrics for this episode.
        std::shared_ptr<Selector::SelectionMetrics> selectionMetrics =
            this->selector->createSelectionMetrics();

        selectionMetrics->initMetrics(root, le);

        uint64_t nbActions = 0;
        static_cast<EncWrapper&>(le).la_act = std::bind(EventLearningAgent::action_command, this, tee, job, le, nbActions);

        // Reset the learning Environment
        le.reset(hash, mode, iterationNumber, generationNumber);
    
        // Extract the metrics.
        selectionMetrics->extractMetricsEpisode(root, nbActions, le);
        
        // Add the extracted metrics to the total.
        globalSelectionMetrics->weightedSum(selectionMetrics, iterationNumber,
                                            1);
    }

    // Create the EvaluationResult
    auto evaluationResult = std::shared_ptr<Learn::EvaluationResult>(
        new Learn::EvaluationResult(globalSelectionMetrics, nbEvaluation));

    // Combine it with previous one if any
    if (previousEval != nullptr) {
        *evaluationResult += *previousEval;
    }
    return evaluationResult;
}

void EventLearningAgent::action_command(
            TPG::TPGExecutionEngine& tee, const Learn::Job& job,
            Learn::LearningEnvironment& le, uint64_t& nbActions) const
{
    // Only consider the first root of jobs
    const TPG::TPGVertex* root = job.getRoot();
    // Get the actions
    std::vector<double> actionsID = tee.executeFromRoot(*root, le.getInitActions()).second;
    // Do it
    le.doActions(actionsID);
    // Count actions
    nbActions++;
}