/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#include "mailers.h"

#if defined(_T_HIST) || defined(_DMPHIST)

int isMailerMarkListedSessions(uint8_t Mailer)
{
	uint8_t n = (Mailer & M_BINKDINVERTMASK);	// reset Binkd bit
	return (n == M_THIST3) || (n == M_THIST2) || (n == M_THIST1);
}

#ifdef _T_HIST

int isMailerMarkProtectedSessions(uint8_t Mailer)
{
	uint8_t n = (Mailer & M_BINKDINVERTMASK);	// reset Binkd bit
	return (n == M_THIST3) || (n == M_THIST2) || (n == M_THIST1) || (n == M_TMAIL) || (n == M_KITTEN) || (n == M_BTXE) || (n == M_BINKPLUS);
}

int isMailerMarkAbortedSessions(uint8_t Mailer)
{
	uint8_t n = (Mailer & M_BINKDINVERTMASK);	// reset Binkd bit
	return (Mailer == M_BINKDOLD) || (n == M_THIST3) || (n == M_THIST2) || (n == M_THIST1) || (n == M_TMAIL) || (n == M_KITTEN) || (n == M_BTXE) || (n == M_FD);
}

int isMailerAllowLogTruncate(uint8_t Mailer)
{
	uint8_t n = (Mailer & M_BINKDINVERTMASK);	// reset Binkd bit
	return (n == M_THIST3) || (n == M_THIST2) || (n == M_THIST1) || (n == M_TMAIL) || (n == M_TMAILOLD) || (n == M_KITTEN);
}

#endif
#endif