// #include <iostream>
// #include <iomanip>
// #include <thread>
#include <gegelati.h>

#include "encWrapper.h"
#include "eventLearningAgent.h"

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

	EncWrapper encWrapper(4.00);

	EventLearningAgent la(encWrapper, instructionSet, params, TPG::TPGInstrumentedFactory());
	la.init();

	File::TPGGraphDotExporter dotExporter(ROOT_DIR "/dat/tpg_0000.dot", *la.getTPGGraph());

	Log::LABasicLogger basicLogger(la);
	
	// Train for params.nbGenerations generations
	for (int i = 0; i < params.nbGenerations; i++) {
		la.trainOneGeneration(i);

		char buff[100];
		sprintf(buff, ROOT_DIR "/dat/tpg_%04d.dot", i);
		dotExporter.setNewFilePath(buff);
		dotExporter.print();
	}

	// Clean unused vertices and teams
	std::shared_ptr<TPG::TPGGraph> tpg = la.getTPGGraph();
	// TPG::TPGInstrumentedFactory().clearUnusedTPGGraphElements(*tpg);
	
	la.getSelector()->keepBestPolicy();
	
	tpg->clearProgramIntrons();
	dotExporter.setNewFilePath(ROOT_DIR "/dat/best_tpg.dot");
	dotExporter.print();
	
	for (unsigned int i = 0; i < instructionSet.getNbInstructions(); i++) {
		delete (&instructionSet.getInstruction(i));
	}

    destroyROM();
}
