// #include <iostream>
// #include <iomanip>
// #include <thread>
#include <gegelati.h>

#include "encWrapper.h"
#include "eventReinforcementProblem.h"
#include "gegelatiHelper.h"

int main(int argc, char** argv) {
	// Get the environment variables
	const char* exportPath = GetEnv("VTM_EXPORT_PATH", ROOT_DIR "/dat/");
	const char* datasetCsvPath = GetEnv("VTM_DATASET_CSV_PATH", ROOT_DIR "/data/dataset_results.csv");
	const char* datasetRootPath = GetEnv("VTM_DATASET_ROOT_PATH", ROOT_DIR "/data/dataset/");
	const char* initialConfigFile = GetEnv("VTM_INITIAL_CONFIG", ROOT_DIR "/cfg/encoder_intra_vtm.cfg");

	// Create the instruction instructionSet for programs
	Instructions::Set instructionSet;
	fillInstructionSet(instructionSet);

	// Setup the dataset
	EncWrapper::initialConfigPath = std::string(initialConfigFile);
	EncWrapper::setUpDataset(datasetCsvPath, datasetRootPath);

	// Setup the Encoder ROM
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
	module->addSubModule(std::make_shared<Evolution::ExportStep>(config.names.population, exportPath, true, config.names.trainingFitness, "myExport"));
	// Summary of module
	std::cout << module->summary(1) << std::endl;

	// Initialization and evolution
	Evolution::EvolutionData& data = module->evolve(10, 2);

	std::cout << data.summary() << std::endl;

    destroyROM();
}
