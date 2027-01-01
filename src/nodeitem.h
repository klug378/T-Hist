/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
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
// low byte - mutable bits (may changes during processing)
#define N_NORMAL      0x0001	// group NodeItem:	bit is set at creation of 'Addr Normal' group;		does not changes during processing
                                // address NodeItem:	not used
#define N_FAILED      0x0002	// group NodeItem:	bit is set at creation of 'Addr Failed' group;		does not changes during processing
                                // 0:0/0.0 NodeItem:	bit is set at creation of NodeItem;			does not changes during processing
                                // other address NodeItem: not used
#define N_PROTECTED   0x0004	// group NodeItem:	bit is set at creation of 'Addr Protected' group;	does not changes during processing
				// address NodeItem:	bit is set during processing when matched session is password protected;	after setting is never reset
#define N_UNPROTECTED 0x0008	// group NodeItem:	bit is set at creation of 'Addr Unprotected' group;	does not changes during processing
                                // address NodeItem:	not used
#define N_LISTED      0x0010	// group NodeItem:	bit is set at creation of 'Addr Listed' group;		does not changes during processing
				// address NodeItem:	bit is set during processing when matched session has listed address;		after setting is never reset
#define N_UNLISTED    0x0020	// group NodeItem:	bit is set at creation of 'Addr Unlisted' group;	does not changes during processing
                                // address NodeItem:	not used
#define N_EXPANDED    0x0040	// group NodeItem:	bit is set during processing when group expans (not every used group expands);	after setting is never reset
				// address NodeItem:	not used
#define N_GROUP       0x0080	// group NodeItem:	bit is set at creation of any group;			does not changes during processing
                                // address NodeItem:	not used

#define N_USED        0x0100	// any NodeItem:	bit is set during processing when a session match the item; after setting is never reset

#define N_ADVCPS      0x0200	// any NodeItem:	bit is set during processing when matched session came from LineItem with 'AdvancedCPS Yes'; after setting is never reset

#define N_TEXTBAD     0x0400	// address NodeItem:	bit is set during processing when text information was get from the failed session;
				// 			bit is reset during processing when text information is replaced with one from a normal session
				// group NodeItem:	not used
#define N_SKIP        0x8000	// any NodeItem:	bit is set at creation of NodeItem used for exclusion;	does not changes during processing

// predefined groups
#define N_ALL_NORMAL_GROUP      (N_GROUP | N_NORMAL)
#define N_ALL_FAILED_GROUP      (N_GROUP | N_FAILED)
#define N_ALL_PROTECTED_GROUP   (N_GROUP | N_PROTECTED)
#define N_ALL_UNPROTECTED_GROUP (N_GROUP | N_UNPROTECTED)
#define N_ALL_LISTED_GROUP      (N_GROUP | N_LISTED)
#define N_ALL_UNLISTED_GROUP    (N_GROUP | N_UNLISTED)

#define N_PREDEFINED_GROUP_MASK (N_GROUP | N_NORMAL | N_FAILED | N_PROTECTED | N_UNPROTECTED | N_LISTED | N_UNLISTED)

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
        uint16_t TypeMask;		// see bit masks description above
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

#ifdef DEBUG
void InsertNodeItemInHead(struct NodeItem*);
void InsertNodeItemInTail(struct NodeItem*);
#endif

void InsertNodeItemAfterCurrent(struct NodeItem*, struct NodeItem*);

void InsertNodeItemList(struct NodeItem*);

struct NodeItem* ReadNodeItem(const char*, int);

#endif
