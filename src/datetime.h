/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef DATETIME_H
#define DATETIME_H

// =========================================================================================== 

//#define TIMESTAMP_1991 0x277FD100	// unix time of January 1, 1991 at 00:00:00 UTC
#define TIMESTAMP_1990 0x259E9D80	// unix time of January 1, 1991 at 00:00:00 UTC

// =========================================================================================== 

#if defined(_T_HIST) || defined(_LNKSTAT) || defined(_DMPHIST)

#ifndef	_TIME_H
#include <time.h>
#endif

int safe_gmtime(const time_t*, struct tm*);

#if defined(_T_HIST) || defined(_LNKSTAT)

int safe_localtime(const time_t*, struct tm*);

long GetUTCoffset(time_t);

char* sPrintTimePeriod(char*, unsigned int, int);

#ifdef _LNKSTAT
time_t GetDateTimestamp(const char*, int);
#else
time_t GetDateTimestamp(const char*);
#endif

#endif

#endif

#endif