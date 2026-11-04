// #include <iostream>
// #include <iomanip>
// #include <thread>
#include <gegelati.h>

#include "encWrapper.h"

int main(int argc, char** argv) {

	// Create the instruction instructionSet for programs
	Instructions::Set instructionSet;
	// fillInstructionSet(instructionSet); // TODO : add InstructionSet

	// Set the parameters for the learning process.
	// Controls mutations probability, program lengths, and graph size among 
	// other things. Loads them from the file params.json
	Learn::LearningParameters params;
	// File::ParametersParser::loadParametersFromJson(ROOT_DIR "/params.json", params);

	// Setup the Learning Environment (LE)
	EncWrapper encWrapper;
    encWrapper.reset(0,Learn::LearningMode::TESTING);
}
