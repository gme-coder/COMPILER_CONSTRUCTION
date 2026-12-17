#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "ir.h"

void optimize_ir(IRProgram *program);
void ir_print(IRProgram *program, const char *heading);

#endif