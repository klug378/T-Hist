/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef MAILERS_H
#define MAILERS_H

#ifndef _STDINT_H
#include <stdint.h>
#endif

// =========================================================================================== 

// Mailer values
// bit 7 off - not Binkd
#define M_TMAIL      1
#define M_TMAILOLD   2
#define M_THIST1     3
#define M_BRAKE      4
#define M_BINKPLUS   5
#define M_KITTEN     6
#define M_BTXE       7
#define M_FD         8
#define M_THIST2     9
#define M_THIST3    10

#define M_THISTUNKNOWN 11

#define M_UNKNOWN 0x7F

//#define M_THIST     M_THIST1

// bit 7 on - Binkd-like mailers (multiple incoming/outgoing connections)
#define M_BINKDMASK  	  0x80			// mask for binkd-like mailer types
#define M_BINKDINVERTMASK 0x7F			// inverted mask for binkd-like mailer types

#define M_BINKDTMAIL  (M_BINKDMASK | M_TMAIL)	// 0x81 Binkd with T-Mail new log format
#define M_BINKDOLD    (M_BINKDMASK | M_TMAILOLD)// 0x82 original Binkd log format (T-Mail old log format)
#define M_BINKDTHIST1 (M_BINKDMASK | M_THIST1)	// 0x83 Binkd with T-Hist binary log format (ver.1)
#define M_BINKDTHIST2 (M_BINKDMASK | M_THIST2)	// 0x89 Binkd with T-Hist binary log format (ver.2)
#define M_BINKDTHIST3 (M_BINKDMASK | M_THIST3)	// 0x8A Binkd with T-Hist binary log format (ver.3)

#define M_BINKDTHIST  (M_BINKDMASK | M_THIST1)	// Binkd with T-Hist binary log format (ver.1)

// =========================================================================================== 

int isMailerMarkProtectedSessions(uint8_t);
int isMailerMarkAbortedSessions(uint8_t);
int isMailerMarkListedSessions(uint8_t);
int isMailerAllowLogTruncate(uint8_t);

#if defined(_T_HIST) || defined(_LNKSTAT)
static inline int isMailerBinkd(uint8_t Mailer) { return Mailer & M_BINKDMASK; }
#endif

#endif
