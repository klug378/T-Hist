/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#include "chars.h"
#include "memory.h"
#include "mailers.h"
#include "lineitem.h"

// =========================================================================================== 

struct LineItem* pLineItemFirst = NULL;
struct LineItem* pLineItemAux   = NULL;
struct LineItem* pLineItem      = NULL;

// =========================================================================================== 

void CreateNewListItem()
{
	pLineItemAux = (struct LineItem*) MyMalloc(sizeof(struct LineItem));

        if(pLineItemFirst) pLineItem = (pLineItem->Next = pLineItemAux);
        else pLineItem = pLineItemFirst = pLineItemAux;

        pLineItem->Next          = NULL;
#if defined(_T_HIST) || defined(_LNKSTAT)
        pLineItem->TimeShift     = INT_MAX;
        pLineItem->bAdvancedCPS  = 0xFF;
        pLineItem->bSwapInOut    = 0xFF;
        pLineItem->bBinkdAborted = 0xFF;
  #ifdef _T_HIST
        pLineItem->HistogramMask = 0xFF;
        pLineItem->CutShift      = UINT_MAX;
  #endif
#endif
}

// return non-zero if Ok, 0 if error
int AddLogFileNameToListItem(const char* FileName)
{
        const char* p = FileName;
	int len = 0;

        while(isNotBreakChar(*p) && (len < _MAX_PATH)) { p++; len++; }
        if(!len) return 0;

	pLineItem->Mailer = M_TMAILOLD;

#if defined(_T_HIST) || defined(_LNKSTAT)

	int in = 1, out = 1;

	if(*p++ == ',')
	{
		pLineItem->Mailer = M_BINKDOLD;

		if(isNotInString(*p, "\n\t ;#"))
		{
                	if(isdigit(*p))
			{
				in = 0;
				while(isdigit(*p)) in = in*10 + (*p++ - '0');
			}

			if(isNotBreakChar(*p)) return 0;

			if(*p++ == ',')
			{
                		if(isdigit(*p))
				{
					out = 0;
					while(isdigit(*p)) out = out*10 + (*p++ - '0');
				}

				if(isNotBreakChar(*p)) return 0;
			}
		}

	}

	pLineItem->LinesIn  = in;
	pLineItem->LinesOut = out;

#else
	if(*p == ',') pLineItem->Mailer = M_BINKDOLD;
#endif

	strncpy(pLineItem->FileName = (char*)MyMalloc(len + 1), FileName, len);
//	pLineItem->FileName[len] = 0;	// no need due to MyMalloc()

	// check if filename ends with .IHS or .OHS
	if(len > 4)
	{
		p = &pLineItem->FileName[len - 4];
		if( !(strcasecmp(p, ".IHS") && strcasecmp(p, ".OHS")) ) pLineItem->pBinkPlusChar = &pLineItem->FileName[len - 3];
	}

	return len;
}

void FreeLineItemList()
{       
	pLineItem = pLineItemFirst;
        while(pLineItem)
        {       
		pLineItemAux = pLineItem->Next;
		DeleteLineItem(pLineItem);
                pLineItem = pLineItemAux;
        }
        pLineItemFirst = NULL;
}

