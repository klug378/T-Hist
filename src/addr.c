/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "chars.h"
#include "addr.h"
#include "nodeitem.h"

#if defined(_T_HIST) || defined(_LNKSTAT)

const struct _PredefinedAddr PredefinedAddr[PREDEFINED_ADDRESS_NUM] =
{
{ 12, "All sessions"	, PREDEFINED_ADDR_WILDCARD_ALL, N_GROUP  },
{  7, "*:*/*.*"		, PREDEFINED_ADDR_WILDCARD_ALL, N_GROUP  },
{  7, "#:#/#.#"     	, PREDEFINED_ADDR_WILDCARD_ALL, N_GROUP  },
{  3, "All"		, PREDEFINED_ADDR_WILDCARD_ALL, N_GROUP  },
{ 15, "Failed sessions"	, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_FAILED_GROUP	},
{  6, "Failed"		, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_FAILED_GROUP	},
{ 15, "Normal sessions"	, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_NORMAL_GROUP	},
{  6, "Normal"		, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_NORMAL_GROUP	},
{ 10, "Successful"	, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_NORMAL_GROUP	},
{  9, "Protected"	, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_PROTECTED_GROUP	},
{ 11, "Unprotected"	, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_UNPROTECTED_GROUP	},
{  6, "Listed"		, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_LISTED_GROUP	},
{  8, "Unlisted"	, PREDEFINED_ADDR_WILDCARD_ALL, N_ALL_UNLISTED_GROUP	},
{ 10, "Unresolved"	, PREDEFINED_ADDR_ZERO        , N_FAILED },
{ 10, "Unresolved"	, PREDEFINED_ADDR_ZERO        , 0	 },
{  9, "Undefined"	, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  7, "Unknown"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  4, "None"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  7, "0:0/0.0"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  6, "0:0/0."		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  5, "0:0/0"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  4, "0:0/"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  3, "0:0"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  2, "0:"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  5, "0/0.0"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  4, "0/0."		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  3, "0/0"		, PREDEFINED_ADDR_ZERO        , N_FAILED },
{  2, "0/"		, PREDEFINED_ADDR_ZERO        , N_FAILED }
};

#endif

#define MAX_ADDR_LEN 24			// 23 == strlen("32767:32767/32767.32767") and optional char '!'

// =========================================================================================== 

// return pointer to next char after printed
char* sPrintAddrField(char* str, int16_t n)
{
	if(n == A_WILDCARD) *str++ = '*'; 
	else str += sprintf(str, "%d", n & 0x7fff);
        return str;
}

int sPrintAddr(const struct _addr* pAddr, uint16_t TypeMask, char* buffer, int length)
{

	memset(buffer, ' ', MAX_ADDR_LEN);
	buffer[MAX_ADDR_LEN] = 0;

	char* p = buffer;
	if(TypeMask & N_SKIP) *p++ = '!';

#if defined(_T_HIST) || defined(_LNKSTAT)

	int i;

	for(i = 0; i < PREDEFINED_ADDRESS_NUM; i++)
		if( !memcmp(pAddr, &PredefinedAddr[i].Addr_u64, sizeof(struct _addr))
		  && ((TypeMask & N_PREDEFINED_GROUP_MASK) == PredefinedAddr[i].TypeMask) ) break;

	if(i < PREDEFINED_ADDRESS_NUM)
	{
		memcpy(p, PredefinedAddr[i].Name, PredefinedAddr[i].Len);
		if(length < 1 || length > MAX_ADDR_LEN) length = PredefinedAddr[i].Len + (p - buffer);
		buffer[length] = 0;
		return length;
	}
#endif

	if(length < 1 || length > MAX_ADDR_LEN) length = MAX_ADDR_LEN;

	p = sPrintAddrField(p, pAddr->Zone);

	*p++ = ':';
	p = sPrintAddrField(p, pAddr->Net);

	*p++ = '/';
	p = sPrintAddrField(p, pAddr->Node);

	if(pAddr->Point || (TypeMask & N_GROUP))
	{
               	*p++ = '.';
               	p = sPrintAddrField(p, pAddr->Point);
	}

	while(p - buffer < length) *p++ = ' ';
        *p = 0;

        return p - buffer;
}

char* sSkipAddrZone(char* buffer, int length)
{
	char* p = buffer;
	while(*p && (*p++ != ':'));

	int i = strlen(p);
	while(i < length) p[i++] = ' ';
	p[i] = 0;

	return p;
}


#if defined(_T_HIST) || defined(_LNKSTAT)

int AddrCmp(const struct _addr* pA1, const struct _addr* pA2)
{
	if(!memcmp(pA1, pA2, sizeof(struct _addr))) return 0;

	if(isAddrZero(pA1)) return  1;
	if(isAddrZero(pA2)) return -1;

	unsigned int n1 = (unsigned int)pA1->Zone;
	unsigned int n2 = (unsigned int)pA2->Zone;

	if(n1 < n2) return -1;
	if(n1 > n2) return 1;

//	n1 = (unsigned int)pA1->Net;
//	n2 = (unsigned int)pA2->Net;

//	if(n1 < n2) return -1;
//	if(n1 > n2) return 1;

	char buffer[60];

	if(pA1->Net != pA2->Net)
	{
		if(pA1->Net == A_WILDCARD) return 1;
		if(pA2->Net == A_WILDCARD) return -1;

		sprintf(buffer, "%d", pA1->Net);
		sprintf(buffer + 30, "%d", pA2->Net);
		return strcmp(buffer, buffer + 30);
	}

	n1 = (unsigned int)pA1->Node;
	n2 = (unsigned int)pA2->Node;

	if(n1 < n2) return -1;
	if(n1 > n2) return 1;

	n1 = (unsigned int)pA1->Point;
	n2 = (unsigned int)pA2->Point;

	if(n1 < n2) return -1;
	if(n1 > n2) return 1;

	return 0;
}

int isAddrBelongsToGroupOrEqual(const struct _addr* PlainAddr, const struct _addr* ExtendedAddr)	// 1 if PlainAddr == ExtendedAddr strictly or PlainAddr belong to ExtendedAddr
{
	if((PlainAddr->Zone  != ExtendedAddr->Zone ) && (ExtendedAddr->Zone  != A_WILDCARD)) return 0;
	if((PlainAddr->Net   != ExtendedAddr->Net  ) && (ExtendedAddr->Net   != A_WILDCARD)) return 0;
	if((PlainAddr->Node  != ExtendedAddr->Node ) && (ExtendedAddr->Node  != A_WILDCARD)) return 0;
	if((PlainAddr->Point != ExtendedAddr->Point) && (ExtendedAddr->Point != A_WILDCARD)) return 0;
	return 1;
}

// pstr contains only digits, '#', '*' or empty
// 0 - success, non-zero - invalid field
int ParseAddrField(const char* pstr, int16_t* pField)
{
	if( !pstr || !*pstr
	  || ( (*pstr == '*' || *pstr == '#') && !*(pstr + 1) )	// '*' or '#' must be a single char
	)
	{
		*pField = A_WILDCARD;
		return 0;
	}

	if(strpbrk(pstr + 1, "#*")) return 1;			// '#' and '*' must not be among digits

	*pField = atoi(pstr);
	return 0;
}

// 0 - success, non-zero - invalid address
int ParseAddr(const char* str, struct _addr* pAddr)
{
	int16_t Zone  = A_WILDCARD;
	int16_t Net   = A_WILDCARD;
	int16_t Node  = A_WILDCARD;
	int16_t Point = A_WILDCARD;

	if(str && isNotAddrBreakChar(*str))
	{
	    int i = 0;
	    while(isInString(str[i], "0123456789#*:/.")) i++;

	    if(i > MAX_ADDR_LEN || isNotAddrBreakChar(str[i])) return 1;

	    char buffer[MAX_ADDR_LEN + 1];
	    strncpy(buffer, str, i);
	    buffer[i] = 0;

	    char* colon = strchr(buffer, ':');
	    char* slash = strchr(buffer, '/');
	    char* dot   = strchr(buffer, '.');

	    if(colon)
	    {
		if(strchr(colon + 1, ':')) return 1;	// error: second ':'
		*colon = 0;
	    }

	    if(slash)
	    {
		if(strchr(slash + 1, '/')) return 1;	// error: second '/'
		if(colon && slash < colon) return 1;	// error: '/' before ':'
		*slash = 0;
	    }

	    if(dot)
	    {
		if(strchr(dot + 1, '.')) return 1;	// error: second '.'
		if(colon && dot < colon) return 1;	// error: '.' before ':'
		if(slash && dot < slash) return 1;	// error: '.' before '/'
		*dot   = 0;
	    }

	    if(colon)
	    {
		 if(ParseAddrField(buffer, &Zone))		   return 1;	// parse before ':'; return if invalid Zone
		 if(ParseAddrField(colon + 1, &Net))		   return 1;	// parse after  ':'; return if invalid Net

		 if(slash)
		 {
			if(ParseAddrField(slash + 1, &Node))	   return 1;	// parse after  '/'; return if invalid Node
			if(dot && ParseAddrField(dot + 1, &Point)) return 1;	// parse after  '.'; return if invalid Point
		 }
		 else	if(dot && ParseAddrField(dot + 1, &Point)) return 1;	// parse after  '.'; return if invalid Point
	    }
	    else if(slash)
		 {
			if(ParseAddrField(buffer, &Net))	   return 1;	// parse before '/'; return if invalid Net
			if(ParseAddrField(slash + 1, &Node))	   return 1;	// parse after  '/'; return if invalid Node
			if(dot && ParseAddrField(dot + 1, &Point)) return 1;	// parse after  '.'; return if invalid Point
		 }
		 else	if(dot)
			{
			       if(ParseAddrField(buffer, &Node))   return 1;	// parse before '.'; return if invalid Node
			       if(ParseAddrField(dot + 1, &Point)) return 1;	// parse after  '.'; return if invalid Point
			}
		  	else   if(ParseAddrField(buffer, &Node))   return 1;	// item without ':', '/' and '.' is Node; return if invalid Node
	}

	pAddr->Zone  = Zone;
	pAddr->Net   = Net;
	pAddr->Node  = Node;
	pAddr->Point = Point;

	return 0;
}

char* AddrStringWithoutComment(char* str)
{
	char* p = str;
	while(isNotAddrBreakChar(*p)) p++;
	*p = 0;
	return str;
}

#endif