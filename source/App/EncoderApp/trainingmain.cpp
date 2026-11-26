// #include <iostream>
// #include <iomanip>
// #include <thread>
#include <gegelati.h>

#include "encWrapper.h"
#include "eventReinforcementProblem.h"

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

	instructionSet.add(*(new Instructions::LambdaInstruction<double, double, double>(minus, "$0 = $1 - $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double, double>(add, "$0 = $1 + $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double, double>(mult, "$0 = $1 * $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double, double>(div, "$0 = $1 / $2;")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double, double>(max, "$0 = (($1) < ($2)) ? ($2) : ($1);")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(exp, "$0 = exp($1);")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(ln, "$0 = log($1);")));
	instructionSet.add(*(new Instructions::LambdaInstruction<double, double>(sinus, "$0 = sin($1);")));

	// Setup the Learning Environment (LE)
    initROM();

	// Setup environment and problem 
	std::shared_ptr<EncWrapper> encWrapper = std::make_shared<EncWrapper>(0.01);
	std::shared_ptr<EventReinforcementProblem> problem = std::make_shared<EventReinforcementProblem>(encWrapper, 0, "EncodingProblem");

	// Configure representation
	auto lgpRep = std::make_shared<Representations::LGP>(problem->getInputDimensions(), Data::DataType::type<double>({8}), instructionSet, Data::DataType::type<double>({1}), 1, 20, "MyLGP");
	auto representation = std::make_shared<Representations::TPG>(problem->getInputDimensions(), encWrapper->actions.size(), 2, 10, "MyTPG");

	Evolution::OriginTPGEvolutionConfig config;
	config.memberRepresentation = lgpRep;
	config.teamDestinationProbability = 0.99;

	config.representation = representation;
	config.problem = problem;
	config.nbTrainingIterations = 1;
	config.nbValidationIterations = 0;
	config.sizePopulation = 20;
	config.nbOffspring = 20;
	config.nbThreads = 8;

	// Configure modules
	std::shared_ptr<Evolution::Module> module = config.buildModule();
	module->addSubModule(std::make_shared<Evolution::ExportStep>(config.names.population, ROOT_DIR "/dat/", true, config.names.trainingFitness, "myExport"));

	// Summary of module
	std::cout << module->summary(1) << std::endl;

	// Initialization and evolution
	Evolution::EvolutionData& data = module->evolve(10, 2);

	std::cout << data.summary() << std::endl;

	for (unsigned int i = 0; i < instructionSet.getNbInstructions(); i++) {
		delete (&instructionSet.getInstruction(i));
	}

    destroyROM();
}
