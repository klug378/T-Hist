/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef LINEITEM_H
#define LINEITEM_H

#ifndef _STDINT_H
#include <stdint.h>
#endif

#ifndef MEMORY_H
#include "memory.h"
#endif

#ifndef _MAX_PATH
#define _MAX_PATH 1024
#endif

// =========================================================================================== 

// bit masks for LineItem::HistogramMask
#define H_TOTAL   0x01
#define H_IN      0x02
#define H_OUT     0x04
#define H_PROT    0x08
#define H_UNPROT  0x10

#define H_NOEMPTY 0x20

#define H_ALL	  H_TOTAL | H_IN | H_OUT | H_PROT | H_UNPROT

#ifdef _T_HIST
#define INTERVALS_ARRAY_SIZE     96
#define INTERVALS_ARRAY_HALFSIZE 48
#endif

struct LineItem
{
        struct LineItem* Next;

        char*    FileName;
        char*    pBinkPlusChar; // (used for Bink/+) pointer to character in FileName where 'I' or 'O' placed (in .IHS or .OHS file extension) 

        unsigned int Mailer;	// Mailer type

#if defined(_T_HIST) || defined(_LNKSTAT)

        unsigned int LinesIn;
        unsigned int LinesOut;

        int TimeShift;

	// Total Traffic
        uint64_t TotBytesRcv;
        uint64_t TotBytesSnt;

	// Total Duration
        unsigned int TotSesTime;
        unsigned int TotSesInTime;
        unsigned int TotSesOutTime;
        unsigned int TotTransferTime;

	// Total numbers of sessions
        unsigned int TotSessions;
        unsigned int TotSesIn;
        unsigned int TotSesInOk;
        unsigned int TotSesOut;
        unsigned int TotSesOutOk;
        unsigned int TotSesOk;
        unsigned int TotSesTransferShort;	// Total number of sessions shorter than 1 second with traffic
        unsigned int TotSesEmpty;		// Total number of sessions without traffic

	// Total numbers of The Brake extended sessions
        unsigned int TotExternal;
        unsigned int TotBBS;
        unsigned int TotAnswer;
        unsigned int TotDial;
        unsigned int TotTerminal;

	// boolean parameters
        uint8_t  bAdvancedCPS;
        uint8_t  bSwapInOut;
        uint8_t  bBinkdAborted;

  #ifdef _T_HIST

        uint64_t TotBytesProtRcv;
        uint64_t TotBytesProtSnt;

        unsigned int TotProtSesTime;
        unsigned int TotProtSesInTime;
        unsigned int TotProtSesOutTime;

        unsigned int TotProtSes;
        unsigned int TotProtSesIn;
        unsigned int TotProtSesOut;
        unsigned int TotProtSesOk;

//  #ifdef _T_HIST
        uint8_t  HistogramMask;

        unsigned int CutShift;

        char*    LineName;
        unsigned int LineNameUtf8Len;

        unsigned int BusyArray[INTERVALS_ARRAY_SIZE];
        unsigned int InArray[INTERVALS_ARRAY_SIZE];
        unsigned int OutArray[INTERVALS_ARRAY_SIZE];
        unsigned int ProtectArray[INTERVALS_ARRAY_SIZE];
        unsigned int UnProtectArray[INTERVALS_ARRAY_SIZE];
        unsigned int InProtArray[INTERVALS_ARRAY_SIZE];
        unsigned int OutProtArray[INTERVALS_ARRAY_SIZE];
        unsigned int InUnProtArray[INTERVALS_ARRAY_SIZE];
        unsigned int OutUnProtArray[INTERVALS_ARRAY_SIZE];
  #endif
#endif
};

extern struct LineItem* pLineItemFirst;
extern struct LineItem* pLineItemAux;
extern struct LineItem* pLineItem;

#ifdef _T_HIST

struct TotalInfo
{
	// Total Traffic
        uint64_t TotBytesRcv;
        uint64_t TotBytesSnt;

	// Total Duration
        unsigned int TotSesTime;
        unsigned int TotSesInTime;
        unsigned int TotSesOutTime;
//	unsigned int TotTransferTime;

	// Total numbers of sessions
        unsigned int TotSessions;
        unsigned int TotSesIn;
        unsigned int TotSesOut;
//	unsigned int TotSesOk;
//	unsigned int TotSesInOk;
//	unsigned int TotSesOutOk;

//	unsigned int TotSesTransferShort;	// Total number of sessions shorter than 1 second with traffic 
//	unsigned int TotSesEmpty;		// Total number of sessions without traffic

        uint64_t TotBytesProtRcv;
        uint64_t TotBytesProtSnt;

        unsigned int TotProtSesTime;
        unsigned int TotProtSesInTime;
        unsigned int TotProtSesOutTime;

        unsigned int TotProtSes;
        unsigned int TotProtSesIn;
        unsigned int TotProtSesOut;
//	unsigned int TotProtSesOk;
};

#endif

// =========================================================================================== 

static inline void DeleteLineItem(struct LineItem* p)
{
	MyFree((void**) &p->FileName);
#ifdef _T_HIST
	MyFree((void**) &p->LineName);
#endif
	MyFree((void**) &p);
}

int AddLogFileNameToListItem(const char*);
void CreateNewListItem();
void FreeLineItemList();

// =========================================================================================== 

#endif