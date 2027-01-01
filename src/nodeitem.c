/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <string.h>

#include "chars.h"
#include "memory.h"
#include "addr.h"
#include "nodeitem.h"

// =========================================================================================== 

struct NodeItem* pNodeItemFirst = NULL;
struct NodeItem* pNodeItemAux   = NULL;
struct NodeItem* pNodeItem      = NULL;

// =========================================================================================== 

void FreeNodeItemList()
{       
	pNodeItem = pNodeItemFirst;
        while(pNodeItem)
        {       
		pNodeItemAux = pNodeItem->Next;
		DeleteNodeItem(pNodeItem);
                pNodeItem = pNodeItemAux;
        }
        pNodeItemFirst = NULL;
}

#ifdef DEBUG
void InsertNodeItemInHead(struct NodeItem* pNewNodeItem)
{
	if(pNewNodeItem == NULL) return;

	pNewNodeItem->Next = pNodeItemFirst;
	pNodeItemFirst = pNewNodeItem;
}

void InsertNodeItemInTail(struct NodeItem* pNewNodeItem)
{
	if(pNewNodeItem == NULL) return;

	if(pNodeItemFirst)
	{
		pNodeItem = pNodeItemFirst;
		pNodeItemAux = NULL;

		while(pNodeItem)
		{
			pNodeItemAux = pNodeItem;
			pNodeItem = pNodeItem->Next;
		}

		pNodeItemAux->Next = pNewNodeItem;
	}
	else pNodeItemFirst = pNewNodeItem;
}
#endif

void InsertNodeItemAfterCurrent(struct NodeItem* pNew, struct NodeItem* pCurrent)
{
	if(pCurrent)
	{
		pNew->Next = pCurrent->Next;
		pCurrent->Next = pNew;
	}
	else
	{	// insert in head
		pNew->Next = pNodeItemFirst;
		pNodeItemFirst = pNew;
	}
}

int NodeCmp(const struct NodeItem* pN1, const struct NodeItem* pN2)
{
	int res = AddrCmp(&pN1->Addr, &pN2->Addr);

	if(res) return res;								// addresses are not equal

	if( !(pN1->TypeMask & N_GROUP) && !(pN2->TypeMask & N_GROUP) ) return 0;	// addresses are equal and these are plain addresses

	// addresses are equal, but these are group addresses, therefore need to compare group masks
	uint16_t GroupMask1 = pN1->TypeMask & N_PREDEFINED_GROUP_MASK;
	uint16_t GroupMask2 = pN2->TypeMask & N_PREDEFINED_GROUP_MASK;

	if(GroupMask1 < GroupMask2) return -1;
	if(GroupMask1 > GroupMask2) return 1;

	return 0;
}

int isNodeBelongsToNodeGroupOrEqual(const struct NodeItem* pPlainNode, const struct NodeItem* pGroupNode)	// 1 if PlainNode == GroupNode strictly or PlainNode belong to GroupNode
{
	if( !isAddrBelongsToGroupOrEqual(&pPlainNode->Addr, &pGroupNode->Addr) ) return 0;

	if( (pPlainNode->TypeMask & N_PREDEFINED_GROUP_MASK) == (pGroupNode->TypeMask & N_PREDEFINED_GROUP_MASK) ) return 1;

	if( (pPlainNode->TypeMask & N_FAILED) && (pGroupNode->TypeMask & N_FAILED) ) return 1;

	return 0;
}

void InsertNodeItemList(struct NodeItem* pNewNodeItem)
{
	if(pNewNodeItem == NULL) return;

	int res = -1;

	pNodeItem = pNodeItemFirst;
	pNodeItemAux = NULL;

	if(pNewNodeItem->TypeMask & N_SKIP)
	{
		// go through the "skip section" and stop if list is ended, or if section is ended, or if strictly matched address is found
		while(pNodeItem && (pNodeItem->TypeMask & N_SKIP) && ( (res = NodeCmp(pNodeItem, pNewNodeItem)) < 0 ))
		{
			pNodeItemAux = pNodeItem;
			pNodeItem = pNodeItem->Next;
		}

		if(pNodeItem && !res)
		{                                                       // strictly matched address already present in "skip section"
			DeleteNodeItem(pNewNodeItem);                   // don't add new item to list, delete it and exit
			return;
		}

		InsertNodeItemAfterCurrent(pNewNodeItem, pNodeItemAux);

		// check if addresses in "not skip section" are equal or belongs to address inserted just now in "skip section"

		pNodeItem = pNewNodeItem->Next;
		pNodeItemAux = pNewNodeItem;

		while(pNodeItem) 					// go through the rest of the list
		{
			if(isNodeBelongsToNodeGroupOrEqual(pNodeItem, pNewNodeItem))
			{						// found address equal or belongs to address inserted just now in "skip section"
				pNodeItemAux->Next = pNodeItem->Next;   // remove founded item from list
				DeleteNodeItem(pNodeItem);		// delete it
				pNodeItem = pNodeItemAux->Next;		// go to next item
			}
			else
			{
				pNodeItemAux = pNodeItem;
				pNodeItem = pNodeItem->Next;
			}
		}
	}
	else
	{
		while(pNodeItem && (pNodeItem->TypeMask & N_SKIP) )	// go through the "skip section"
		{
			if(isNodeBelongsToNodeGroupOrEqual(pNewNodeItem, pNodeItem))
			{						// found address in "skip section" that is equal to or is the group to which the new address belongs
				DeleteNodeItem(pNewNodeItem);		// don't add new item to list, delete it and exit
				return;
			}
			else
			{
				pNodeItemAux = pNodeItem;
				pNodeItem = pNodeItem->Next;
			}
		}

		// go through the "not skip section" and stop if list is ended, or strictly matched address is found
		while(pNodeItem)
		{
			res = NodeCmp(pNodeItem, pNewNodeItem);

			if(res > 0) break;

 			if(!res)
			{
				DeleteNodeItem(pNewNodeItem);		// strict match found, this is duplicate address, delete new item
				return;
			}

			pNodeItemAux = pNodeItem;
			pNodeItem = pNodeItem->Next;
		}

		InsertNodeItemAfterCurrent(pNewNodeItem, pNodeItemAux);
	}
}

struct NodeItem* ReadNodeItem(const char* pstr, int bReadComment)
{
	struct NodeItem* pNewNodeItem;
	int i;

	if( !pstr || !*pstr )	// if NULL or empty string
	{
		pNewNodeItem = (struct NodeItem*)MyMalloc(sizeof(struct NodeItem));
		memcpy(&pNewNodeItem->Addr, &PredefinedAddr[PREDEFINED_ADDR_WILDCARD_INDEX].Addr_u64, sizeof(struct _addr));
		pNewNodeItem->TypeMask = N_GROUP;
		return pNewNodeItem;
	}

	uint16_t SkipMask = 0;

	if(*pstr == '!')
	{
		SkipMask = N_SKIP;
		pstr++;
   	}

	for(i = 0; i < PREDEFINED_ADDRESS_NUM; i++) if(!strncasecmp(pstr, PredefinedAddr[i].Name, PredefinedAddr[i].Len)) break;	// Check for predefined addresses

	if(i < PREDEFINED_ADDRESS_NUM)
	{       
		pstr += PredefinedAddr[i].Len;					// go to 1st char after address
		if(isNotInString(*pstr, "\t\n ;\"")) return NULL;		// invalid 'Addr' beginnig like the predefined address
		pNewNodeItem = (struct NodeItem*)MyMalloc(sizeof(struct NodeItem));
		memcpy(&pNewNodeItem->Addr, &PredefinedAddr[i].Addr_u64, sizeof(struct _addr));
		pNewNodeItem->TypeMask = PredefinedAddr[i].TypeMask;
	}
	else
	{
		struct _addr Addr;
		if(ParseAddr(pstr, &Addr)) return NULL;

		pNewNodeItem = (struct NodeItem*)MyMalloc(sizeof(struct NodeItem));

	    	if(Addr.Zone == A_WILDCARD || Addr.Net == A_WILDCARD || Addr.Node == A_WILDCARD || Addr.Point == A_WILDCARD) pNewNodeItem->TypeMask |= N_GROUP;

		memcpy(&pNewNodeItem->Addr, &Addr, sizeof(struct _addr));

		while(isNotInString(*pstr, "\n\t ;\"")) pstr++;			// go to 1st char after address
	}

	pNewNodeItem->TypeMask |= SkipMask;

	if(bReadComment)
	{
		while(isInString(*pstr, " \t")) pstr++;				// skip spaces after address

		if(*pstr++ == '"')
		{                                				// comment is present
			for(i = 0; isNotInString(pstr[i], "\"\n"); i++);	// find end of comment

			if(i)
			{
				pNewNodeItem->SystemName = (char*)MyMalloc(i + 1);
				strncpy(pNewNodeItem->SystemName, pstr, i);
			}
		}
	}

	return pNewNodeItem;
}
