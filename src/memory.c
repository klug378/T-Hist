/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <malloc.h>
#include <string.h>

#include "memory.h"

void* MyMalloc(int size)
{
        void* pointer = malloc(size);
        if(!pointer) ProgExit("Memory allocation failed.", NULL, -1);
        memset(pointer, 0, size);
        return pointer;
}

void MyFree(void** ppointer)
{
	if(*ppointer)
	{
		free(*ppointer);
		*ppointer = NULL;
	}
}
