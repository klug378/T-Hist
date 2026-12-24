/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef MEMORY_H
#define MEMORY_H

void* MyMalloc(int);
void MyFree(void**);

// =========================================================================================== 

void ProgExit(const char*, const char*, int);	// defined in t-hist.c, lnkstat.c or dmphist.c

// =========================================================================================== 

#endif