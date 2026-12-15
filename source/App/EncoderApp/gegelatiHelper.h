/**
* The purpose of this file is to provide a utility function
* filling a given Instructions::Set with instruction.
* The objective of this file is to specify the instructions
* used in all pendulum related project in a single place.
*/

#ifndef GEGELATI_HELPER_H
#define GEGELATI_HELPER_H

#include <gegelati.h>

/**
* Fill the given instruction set.
*/
void fillInstructionSet(Instructions::Set& set);

/**
 * Get the value of the environment variable, or def if undefined.
 */
const char* GetEnv(const char* tag, const char* def=nullptr) noexcept;

#endif // GEGELATI_HELPER_H