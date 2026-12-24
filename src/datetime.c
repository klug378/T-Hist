/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#include "memory.h"
#include "datetime.h"

// =========================================================================================== 

int safe_gmtime(const time_t* time_p, struct tm* result)
{
	if(time_p == NULL || result == NULL) return 0;

#if defined(_WIN32) || defined(_WIN64)
	// В Windows функция gmtime_s принимает аргументы в порядке (результат, время)
	// и возвращает код ошибки errno_t (0 в случае успеха)
	if (gmtime_s(result, time_p) != 0) return 0;
#else
	// В POSIX/Linux функция gmtime_r принимает аргументы в порядке (время, результат)
	// и возвращает указатель на структуру result или NULL при ошибке
	if (gmtime_r(time_p, result) == NULL)  return 0;
#endif
	return 1;
}

#if defined(_T_HIST) || defined(_LNKSTAT)

int safe_localtime(const time_t* time_p, struct tm* result)
{
	if (time_p == NULL || result == NULL) return 0;
#if defined(_WIN32) || defined(_WIN64)
	// В Windows localtime_s принимает аргументы в порядке (результат, время)
	// и возвращает код ошибки errno_t (0 в случае успеха)
	if (localtime_s(result, time_p) != 0) return 0;
#else
	// В POSIX/Linux localtime_r принимает аргументы в порядке (время, результат)
	// и возвращает указатель на структуру result или NULL при ошибке
	if (localtime_r(time_p, result) == NULL) return 0;
#endif
	return 1;
}

long GetUTCoffset(time_t t)
{
/*	struct tm utc_tm;
	safe_gmtime(&t, &utc_tm);
	return timestamp - mktime(&utc_tm);
*/
	if(!t) time(&t);
	struct tm TM;
	safe_localtime(&t, &TM);
#ifdef _WIN32
	/* _mkgmtime reads the local wall-clock fields as if they were UTC;
	the difference to t is the full offset, DST included. */
	return (long)(_mkgmtime(&TM) - t);
#else
	return TM.tm_gmtoff;   /* glibc, musl, BSD, macOS */
#endif
}

struct tm* DecYear(struct tm* date)
{
        if(date->tm_year) date->tm_year--;
        return date;
}

struct tm* DecMonth(struct tm* date)
{
        if(date->tm_mon) date->tm_mon--;
        else
        {
                DecYear(date);
                date->tm_mon=11;
        }
        return date;
}

bool is_leap_year(int year) { return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0); }

int LastDayOfMonth(struct tm* date)
{
        if(date->tm_mon == 1)
        {	
		if(is_leap_year(date->tm_year + 1900)) return 29;
		else return 28;
        }
        else if(date->tm_mon == 3 || date->tm_mon == 5 || date->tm_mon == 8 || date->tm_mon == 10) return 30;
             else return 31;
}

struct tm* DecDay(struct tm* date)
{
        if(date->tm_mday > 1) date->tm_mday--;
        else
        {
                DecMonth(date);
                date->tm_mday = LastDayOfMonth(date);
        }
        return date;
}


time_t CurrentDayStartTimestamp = 0;

#ifdef _LNKSTAT
time_t GetDateTimestamp(const char* pstr, int bStopDate)
#else
time_t GetDateTimestamp(const char* pstr)
#endif
{
	struct tm TM;

	if(CurrentDayStartTimestamp) safe_gmtime(&CurrentDayStartTimestamp, &TM);
	else
	{
		time_t t;
	        time(&t);
	        safe_localtime(&t, &TM);
	        TM.tm_min  = 0;
	        TM.tm_sec  = 0;
	        TM.tm_hour = 0;
#ifdef _WIN32
		CurrentDayStartTimestamp = _mkgmtime(&TM);
#else
		CurrentDayStartTimestamp = timegm(&TM);
#endif
	}

        if(pstr && *pstr)
        {
#ifdef _LNKSTAT
		if(bStopDate) { TM.tm_hour = 23; TM.tm_min = TM.tm_sec = 59; }
#endif
                int day = 0, month = 0, year = 0;

                const char* pstr1 = pstr;

                if(*pstr != '.') day = atoi(pstr);

                while(*pstr && *pstr != '.') pstr++;

                if(*pstr)
                {
                        if(*++pstr && *pstr != '.') month = atoi(pstr);

                        while(*pstr && *pstr != '.') pstr++;

                        if(*pstr && *++pstr) year = atoi(pstr);
                }

                if(year <= 0) for(; year; year++) DecYear(&TM);
                else if(year < 1900) ProgExit("Invalid Date (year): %s", pstr1, -1);
                     else TM.tm_year = year - 1900;

                if(month <= 0) for(; month; month++) DecMonth(&TM);
                else if(month > 12) ProgExit("Invalid Date (month): %s", pstr1, -1);
                     else TM.tm_mon = month - 1;

                if(day <= 0) for(; day; day++) DecDay(&TM);
                else
                {
                        TM.tm_mday = day;
                        day = LastDayOfMonth(&TM);

                        if(TM.tm_mday > day)
                        {
                                TM.tm_mday = day;
#ifdef _LNKSTAT
				if(bStopDate) fputs("Stop date", stderr);
				else fputs("Start date", stderr);
#else
                                fputs("Date", stderr);
#endif
                                fprintf(stderr, " adjusted to %s\n", asctime(&TM));
                        }
                }
#ifdef _WIN32
		return _mkgmtime(&TM);
#else
		return timegm(&TM);
#endif
        }
	else return CurrentDayStartTimestamp;
}

char* sPrintTimePeriod(char* buf, unsigned int period, int len)
{
	unsigned int days, hrs, mins, secs;
	int printed_chars, index;
	char tempbuf[16];

	if(period < 86400)
	{
		hrs  =  period / 3600;
        	mins = (period % 3600) / 60;
        	secs =  period % 60;

		printed_chars = sprintf(tempbuf, "%u:%02u:%02u", hrs, mins, secs);
	}
	else
	{
		days =  period / 86400;
        	hrs  = (period % 86400) / 3600;
                mins = (period % 3600 ) / 60;
        	secs =  period % 60;
		if(secs > 29 && ++mins > 59) { mins = 0; if(++hrs > 59) { hrs = 0; ++days; } }

		printed_chars = sprintf(tempbuf, "%ud%02uh%02um", days, hrs, mins);
	}

	for(index = 0; index < (len - printed_chars); index++) buf[index] = ' ';
	strcpy(buf + index, tempbuf);
	return buf;
}

#endif