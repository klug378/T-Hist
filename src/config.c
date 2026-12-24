/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>

#include "lineitem.h"
#include "config.h"

struct _Key Key[KEYS] =
{
{ "HISTORY",            7,      true,	PARSE_LINE_KEY,				PARSE_ALLOW, 	0 },
{ "OUTPUT",             6,      true,	PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "TIMESHIFT",          9,      false,	PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	0 },
{ "DATE",               4,      false,	PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "MIDDLINE",           8,      false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "KEEPALL",            7,      false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "GROUP",              5,      false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	1 },
{ "NODRAWEMPTY",        11,     false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "ADDR",               4,      false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "BUSYHIST",           8,      false,  PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	H_ALL },
{ "SUPPORTNEWFORMAT",   16,     false,  PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	1 },
{ "SHOWVALUE",          9,      true,	PARSE_COMMON_KEY,			PARSE_ALLOW, 	SHOW_SES },
{ "[COMMON]",           8,      false,  0,          				PARSE_ALLOW, 	0 },
{ "[LINE]",             6,      false,  0,          				PARSE_ALLOW, 	0 },
{ "PROTECTSUMMARY",     14,     false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "NAME",               4,      false,  PARSE_LINE_KEY,				PARSE_ALLOW, 	0 },
{ "CUTHISTORY",         10,     true,	PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	0 },
{ "TIME",               4,      false,	PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "LINKSTAT",           8,      true,	PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "SESSIONSTAT",        11,     true,	PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "BRAKESESSTAT",       12,     false,  PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	0 },
{ "ADVANCEDCPS",        11,     false,  PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	1 },
{ "SWAPINOUT",          9,      false,  PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	0 },
{ "BINKDABORTED",       12,     true,	PARSE_LINE_KEY | PARSE_COMMON_KEY,	PARSE_ALLOW, 	0 },
{ "WIDESCREEN",         10,     false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	WIDESCREEN_MAX },
{ "DECIMALUNITS",       12,     false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 },
{ "NODRAWZERO",         10,     false,  PARSE_COMMON_KEY,			PARSE_ALLOW, 	0 }
};
/*
#define KEY_HISTORY		0
#define KEY_OUTPUT		1
#define KEY_TIMESHIFT		2
#define KEY_DATE		3
#define KEY_MIDDLINE		4
#define KEY_KEEPALL		5
#define KEY_GROUP		6
#define KEY_NODRAWEMPTY		7
#define KEY_ADDR		8
#define KEY_BUSYHIST		9
#define KEY_SUPPORTNEWFORMAT	10
#define KEY_SHOWVALUE		11
#define KEY_COMMON		12
#define KEY_LINE                13
#define KEY_PROTECTSUMMARY	14
#define KEY_NAME		15
#define KEY_CUTHISTORY		16
#define KEY_TIME		17
#define KEY_LINKSTAT		18
#define KEY_SESSIONSTAT		19
#define KEY_BRAKESESSTAT	20
#define KEY_ADVANCEDCPS		21
#define KEY_SWAPINOUT		22
#define KEY_BINKDABORTED	23
#define KEY_WIDESCREEN		24
#define KEY_DECIMALUNITS	25
#define KEY_NODRAWZERO		26

#define KEY_HISTOGRAMMASK	KEY_BUSYHIST
#define KEY_CUTSHIFT		KEY_CUTHISTORY
*/
