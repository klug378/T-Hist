/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef CONFIG_H
#define CONFIG_H

#ifndef _STDBOOL_H
#include <stdbool.h>
#endif

// =========================================================================================== 

// ShowValue
#define SHOW_SES  0
#define SHOW_TIME 1
#define SHOW_CPS  2

#define PARSE_COMMON_KEY 0x01
#define PARSE_LINE_KEY   0x02
#define PARSE_ALLOW	 0x80

#define WIDESCREEN_MAX	240

#define KEYS 27

struct _Key
{
        const char* const str;
        const unsigned int len;
        const bool nonempty;
        const unsigned int permission;
	unsigned int parse;	// 0 - disable parsing; PARSE_ALLOW - allow parsing; PARSE_COMMON_KEY - parsed in [COMMON]; PARSE_LINE_KEY - parsed in [LINE]
	int  value;
};

extern struct _Key Key[];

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

#endif