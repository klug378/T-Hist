/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef ADDR_H
#define ADDR_H

#ifndef _STDINT_H
#include <stdint.h>
#endif

// =========================================================================================== 

struct __attribute__((packed)) _addr		// 8 bytes; disabe alignment
{
	int16_t Zone;
        int16_t Net;
        int16_t Node;
        int16_t Point;
};

#define A_WILDCARD -1           	// 0xFFFF

#if defined(_T_HIST) || defined(_LNKSTAT)

#define PREDEFINED_ADDR_ZERO		0x0000000000000000
#define PREDEFINED_ADDR_WILDCARD_ALL	0xFFFFFFFFFFFFFFFF

struct _PredefinedAddr
{	
	const unsigned int  Len;
	const char* const  Name;
	const uint64_t Addr_u64;
	const uint16_t TypeMask;

};

extern const struct _PredefinedAddr PredefinedAddr[];

#define PREDEFINED_ADDRESS_NUM 21

#define PREDEFINED_ADDR_WILDCARD_INDEX 0

#endif

// =========================================================================================== 

//static inline int isAddrZero(const struct _addr* pA) { return !pA->Zone && !pA->Net && !pA->Node && !pA->Point; }
static inline int isAddrZero(const struct _addr* pA) { return !*((const uint64_t*)pA); } // _addr is a structure of 8 bytes 

int sPrintAddr(const struct _addr*, uint16_t, char*, int);

char* sSkipAddrZone(char*, int);

#if defined(_T_HIST) || defined(_LNKSTAT)

int AddrCmp(const struct _addr*, const struct _addr*);

int isAddrBelongsToGroupOrEqual(const struct _addr*, const struct _addr*);		// 1 if PlainAddr == ExtendedAddr strictly or PlainAddr belong to ExtendedAddr

int ParseAddr(const char*, struct _addr*);

char* AddrStringWithoutComment(char* str);

#endif

#endif