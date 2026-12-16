// #include <iostream>
// #include <iomanip>
// #include <thread>
#include <gegelati.h>

#include "encWrapper.h"
#include "eventReinforcementProblem.h"
#include "gegelatiHelper.h"

int main(int argc, char** argv) {
	// Get the environment variables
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
	std::shared_ptr<EncWrapper> encWrapper = std::make_shared<EncWrapper>(0.5);
	if (argc != 4) {
		printf("Wrong number of arguments. Try `./encInference <dotFile> <inputConfigFile> <outputFile>`\n");
		exit(1);
	}
	// Set files
	encWrapper->inference_file = argv[2];
	encWrapper->result_file = argv[3];

	std::shared_ptr<EventReinforcementProblem> problem = std::make_shared<EventReinforcementProblem>(encWrapper, 0, "EncodingProblem");

	// Configure representation
	auto lgpRep = std::make_shared<Representations::LGP>(problem->getInputDimensions(), Data::DataType::type<double>({8}), instructionSet, Data::DataType::type<double>({1}), 0, 20, "MyLGP");
	auto representation = std::make_shared<Representations::TPG>(problem->getInputDimensions(), encWrapper->actions.size(), 2, 10, "MyTPG");

	Evolution::OriginTPGEvolutionConfig config;
	config.memberRepresentation = lgpRep;
	config.teamDestinationProbability = 0.10;

	config.representation = representation;
	config.problem = problem;
	config.nbTrainingIterations = 1;
	config.nbValidationIterations = 1;
	config.sizePopulation = 1;
	config.nbOffspring = 1;
	config.nbThreads = 1;

	// Configure modules
	std::shared_ptr<Evolution::Module> module = config.buildModule();
	std::vector<std::string> representations = {"MyTPG", "MyLGP"};
	module->setInitialization(std::make_shared<Evolution::ImportStep>(config.names.population, argv[1], representations, "Import"));

	module->remove("ParentSelection");
	module->remove("Reproduction");
	module->remove("UpdateGenerator");
	module->remove("Mutation");
	module->remove("TrainingEvaluation");
	module->remove("TrainingFitness");
	module->remove("SurvivorSelection");
	module->remove("ProtectAggregated");
	module->remove("UpdateArchive");
	auto logModule = module->findStep("Log");
	logModule->remove("Fit_Min");
	logModule->remove("Fit_Avg");
	logModule->remove("Fit_Max");
	
	// Summary of module
	std::cout << module->summary(1) << std::endl;

	// Initialization and inference
	Evolution::EvolutionData& data = module->evolve(1, 0);
	
	// Summary
	std::cout << data.summary() << std::endl;

    destroyROM();
}
