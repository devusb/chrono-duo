/* convert_int.h: between base.c and convert.c alone. */
#ifndef CONVERT_INT_H
#define CONVERT_INT_H

#include <setjmp.h>

extern jmp_buf convert_failed;                  /* where fail() goes, with why in convert_why */
extern char convert_why[512];
void convert_free_memory(void);

#endif
