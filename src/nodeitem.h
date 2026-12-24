/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef NODEITEM_H
#define NODEITEM_H

#ifndef _STDINT_H
#include <stdint.h>
#endif

#ifndef ADDR_H
#include "addr.h"
#endif

#ifndef MEMORY_H
#include "memory.h"
#endif

// =========================================================================================== 

// bit masks for NodeItem::TypeMask
#define N_USED     0x0001
#define N_PROTECT  0x0002
#define N_LISTED   0x0004
#define N_ADVCPS   0x0008
#define N_TEXTBAD  0x0010

#define N_FAILED   0x0080
#define N_GROUP    0x0100
#define N_EXPANDED 0x0200

#define N_SKIP     0x8000

struct NodeItem
{
        struct NodeItem* Next;

        struct _addr Addr;
        uint64_t BytesRcv;		// traffic received
        uint64_t BytesSnt;		// traffic sent
        unsigned int SessionTime;	// duration of all sessions
        unsigned int TransferTime;	// duration of sessions with traffic
        unsigned int SesInTime;		// duration of incoming sessions
        unsigned int SesOutTime;	// duration of outgoing sessions
        unsigned int Sessions;		// number of all session
        unsigned int SesIn;		// number of incoming sessions
        unsigned int SesOut;		// number of outgoing sessions
        unsigned int SesEmpty;		// number of sessions without traffic
        unsigned int SesTransferShort;	// number of sessions with traffic shorter than 1 second
        uint16_t TypeMask;      // b0 - used, b1 - pwd protected, b2 - listed, b3 - use advanced CPS,
				// b4 - text information was added from aborted session record,
				// b5 -, b6 - , b7 - only for failed sessions
				// b8 - group, b9 - expanded group, b15 - skip
        char* SystemName;       	// text information about address (from binary log or from 'Addr' comment)
  #ifdef _T_HIST
        char* Graphic;		// string for busy graphic 
  #endif
};

extern struct NodeItem* pNodeItemFirst;
extern struct NodeItem* pNodeItemAux;
extern struct NodeItem* pNodeItem;

// =========================================================================================== 

static inline void DeleteNodeItem(struct NodeItem* p)
{
#ifdef _T_HIST
                MyFree((void**) &p->Graphic);
#endif
                MyFree((void**) &p->SystemName);
                MyFree((void**) &p);
}	

void FreeNodeItemList();

void InsertNodeItemAfterCurrent(struct NodeItem*, struct NodeItem*);

void InsertNodeItemList(struct NodeItem*);

struct NodeItem* ReadNodeItem(const char*, int);

#endif
