
#ifndef CODEGEN_H
#define CODEGEN_H

#include "ir.h"

/*
 * Converts optimized intermediate code into
 * Linux x86-64 NASM assembly.
 *
 * Returns 1 on success and 0 on failure.
 */
int generate_assembly(IRProgram *program, const char *filename);

#endif

