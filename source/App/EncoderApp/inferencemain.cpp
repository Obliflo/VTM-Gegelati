// #include <iostream>
// #include <iomanip>
// #include <thread>
#include <gegelati.h>

#include "encWrapper.h"
#include "eventLearningAgent.h"

static std::vector<double> getActions(
            TPG::TPGExecutionEngine& tee, const TPG::TPGVertex* root,
            uint64_t& nbActions)
{
    // Get the actions
    std::vector<double> actionsID = tee.executeFromRoot(*root).second;
    // Count actions
    nbActions++;

    return actionsID;
}

int main(int argc, char** argv) {

	// Create the instruction instructionSet for programs
	Instructions::Set instructionSet;
	auto minus = [](double a, double b) -> double { return a - b; };
	auto add = [](double a, double b) -> double { return a + b; };
	auto mult = [](double a, double b) -> double { return a * b; };
	auto div = [](double a, double b) -> double { return a / b; };
	auto max = [](double a, double b) -> double { return std::max(a, b); };
	auto ln = [](double a) -> double { return std::log(a); };
	auto exp = [](double a) -> double { return std::exp(a); };
	auto sinus = [](double a) -> double { return std::sin(a); };

	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(minus, "$0 = $1 - $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(add, "$0 = $1 + $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(mult, "$0 = $1 * $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(div, "$0 = $1 / $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(max, "$0 = (($1) < ($2)) ? ($2) : ($1);")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double>(exp, "$0 = exp($1);")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double>(ln, "$0 = log($1);")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double>(sinus, "$0 = sin($1);")));


	// Set the parameters for the learning process.
	// Controls mutations probability, program lengths, and graph size among 
	// other things. Loads them from the file params.json
	Learn::LearningParameters params;
	File::ParametersParser::loadParametersFromJson(ROOT_DIR "/params.json", params);

	// Setup the Learning Environment (LE)
    initROM();

	EncWrapper encWrapper(0.01);

	EventLearningAgent la(encWrapper, instructionSet, params);
	la.init();

	// Load the TPG from the file
	File::TPGGraphDotImporter importer(ROOT_DIR "/dat/best_tpg.dot", la.getEnvironment(), *la.getTPGGraph());
	importer.importGraph();

    // Prepare for inference
	// Create an execution engine for executing the TPG.
	TPG::TPGExecutionEngine tee(la.getEnvironment());
	// Get the root of the TPG (there should be a single one)
	const TPG::TPGVertex* root(la.getTPGGraph()->getRootVertices().back());

    uint64_t nbActions = 0;
    encWrapper.la_act = std::bind(&getActions, tee, root, nbActions);
    
    // Reset pendulum state
    encWrapper.reset(0, Learn::LearningMode::TESTING);

    // Display the score obtained
    std::cout << "Score: " << encWrapper.getScore() << std::endl;
	
	for (unsigned int i = 0; i < instructionSet.getNbInstructions(); i++) {
		delete (&instructionSet.getInstruction(i));
	}

    destroyROM();
}