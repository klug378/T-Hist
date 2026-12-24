/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef CHARS_H
#define CHARS_H

#ifndef _STRING_H
#include <string.h>
#endif

static inline int isInString(   char c, const char* str) { return  c && (strchr(str, c) != NULL); }
static inline int isNotInString(char c, const char* str) { return  c && (strchr(str, c) == NULL); }

static inline int isNotBreakChar(    char c) { return isNotInString(c, "\n\t ;#,"); }
static inline int isNotAddrBreakChar(char c) { return isNotInString(c, "\n\t ;\""); }
static inline int isNotTerminateChar(char c) { return isNotInString(c, "\n;#");     }
static inline int is7bitPrintedChar( char c) { return (c & 0xE0) && !(c & 0x80);    }

static inline int isNo(        const char* str) { return ( strncasecmp(str,"NO",2)  ? 0 : 1 );          }
static inline int isYes(       const char* str) { return ( strncasecmp(str,"YES",3) ? 0 : 1 );          }
static inline int isYesOrEmpty(const char* str) { return ( isNotTerminateChar(*str) ? isYes(str) : 1 ); }

int SkipSpaces(char*, char**);

#if defined(_T_HIST) || defined(_LNKSTAT) || defined(_DMPHIST)

char* utf8_strncpy(char*, const char*, size_t);

#ifdef _T_HIST
size_t utf8_strlen(const char*);
#endif

#endif

#endif