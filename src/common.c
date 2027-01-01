/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "memory.h"
#include "datetime.h"
#include "config.h"
#include "common.h"

// =========================================================================================== 

char strbuff[BUFF_LEN];

const char* const g_CantOpen       = "Can't open %s\n";
const char* const g_ReadError      = "Binary log %s is empty or file read error; we skip it\n";
const char* const g_UnknownOption  = "Unknown command line option or invalid its value: %s\nUse -h, --help, -help or -? to help";
const char* const g_ConfigNotFound = "Config file %s not found.";
const char* const g_InvalidAddr    = "Invalid address '%s' in 'Addr' parameter or '-a' command line option; we skip it\n";

#if defined(_WIN32) || defined(_WIN64)
const char* const g_NullDevice = "nul";
#elif defined(__linux__)
const char* const g_NullDevice = "/dev/null";
#else
const char* const g_NullDevice = "";
#endif

#if defined(_T_HIST) || defined(_LNKSTAT)

time_t g_StartProgramTimestamp = 0;
struct tm g_StartProgramTM;

#endif

// =========================================================================================== 

void ConfigError(unsigned int LineNumber, const char* ErrorMessage)
{
	sprintf(strbuff, "Configuration file error in line %u: %s", LineNumber, ErrorMessage);
        ProgExit(strbuff, NULL, -1);
}

#define NUM_1_BILLION  1000000000
#define NUM_500_MILLION 500000000
#define NUM_100_MILLION 100000000
#define NUM_50_MILLION   50000000

#define NUM_1_MILLION     1000000
#define NUM_500_THOUSAND   500000
#define NUM_100_THOUSAND   100000
#define NUM_50_THOUSAND     50000

char* Int32toStr(unsigned int Number, bool bExactly, bool bAllowDot, char* str)
{
	unsigned int i, j;

	if(Key[KEY_DECIMALUNITS].value)
	{
            if(Number >= 999950)
            {
		if(bAllowDot && Number < 999950000)
		{
			i = Number / NUM_1_MILLION;						// число миллионов
			j = ((Number % NUM_1_MILLION) + NUM_50_THOUSAND) / NUM_100_THOUSAND;	// округление сотен тысяч
			if(j == 10)
			{
				j = 0;
				i++;
			}
			sprintf(str, "%3u.%1uM", i, j);
		}
		else
		{
			i = (Number + NUM_500_THOUSAND) / NUM_1_MILLION;	// округление миллионов
			sprintf(str, "%5uM", i);
		}
            }
            else if(bExactly || Number < 1000) sprintf(str, "%6u", Number);
		 else if(bAllowDot)
		 {
			i = Number / 1000;			// число тысяч
			j = ((Number % 1000) + 50) / 100;	// округление сотен
			if(j == 10)
			{
				j = 0;
				i++;
			}
			sprintf(str, "%3u.%1uK", i, j);
		}
		else
		{
			i = (Number + 500) / 1000;		 // округление тысяч
			if(i < 1000) sprintf(str, "  %3uK", i);
			else sprintf(str, "    1M");
		}
	}
	else
	{
            if(Number >= NUM_1_MILLION)
            {
		i = Number >> 20;					// Number / (1024*1024)		i - number of megabytes
//		j = (Number - (i << 20) )*10 / BYTES_IN_MEGABYTE;
//		j = ( (Number - (i << 20)) * 10 ) >> 20;		// (Number - i*1024*1024) * 10 / (1024*1024);
		j = ( (Number & 0x000FFFFF) * 10 ) >> 20;		// (Number - i*1024*1024) * 10 / (1024*1024);

                if(i >= 999 || (i >= 99 && !bAllowDot))
		{
			if(j >= 5) i++;
			sprintf(str, "%5uM", i);
		}
                else sprintf(str, "%3u.%1uM", i, j);
            }
            else
	    {
		if(bExactly) sprintf(str, "%6u", Number);
		else
		{
			i = Number >> 10;				// Number / 1024                i - number of kilobytes
//			j = (Number - (i << 10) )*10 / 1024;
//			j = ( (Number - (i << 10)) * 10 ) >> 10;	// (Number - i*1024) * 10 / 1024;
			j = ( (Number & 0x000003FF) * 10 ) >> 10;	// (Number - i*1024) * 10 / 1024;

			if(bAllowDot)
			{
				if(Number >= 1024) sprintf(str, "%3u.%1uK", i, j);
				else sprintf(str, "  %4u", Number);
			}
			else
			{
				if(i)
				{
					if(j >= 5) i++;
					sprintf(str, "  %3uK", i);
				}
				else sprintf(str,  "  %4u", Number);
			}
		}
	    }
	}

        return str;
}

char* Int64toStr(uint64_t Number64, bool bExactly, bool bAllowDot, char* str)
{
	if(Number64 < 0xFFFFFFFF) return Int32toStr((unsigned int)Number64, bExactly, bAllowDot, str); 	

	unsigned int i, j;

	if(Key[KEY_DECIMALUNITS].value)
	{
	    i = (unsigned int)(Number64 / NUM_1_MILLION);						// число миллионов
	    j = (unsigned int)(((Number64 % NUM_1_MILLION) + NUM_50_THOUSAND) / NUM_100_THOUSAND);	// округление сотен тысяч
	    if(j == 10)
	    {
		j = 0;
		i++;
	    }

	    if(bExactly && (i < NUM_100_THOUSAND)) sprintf(str, "%5uM", i);
	    else if(bAllowDot && Number64 < 999950000000)
		 {
	    		i = (unsigned int)(Number64 / NUM_1_BILLION);						// число миллиардов
	    		j = (unsigned int)(((Number64 % NUM_1_BILLION) + NUM_50_MILLION) / NUM_100_MILLION);	// округление сотен миллионов
			if(j == 10)
			{
				j = 0;
				i++;
			}
			sprintf(str, "%3u.%1uG", i, j);
		 }
		 else
		 {
			i = (unsigned int)((Number64 + NUM_500_MILLION) / NUM_1_BILLION);		 	// округление миллиардов
			sprintf(str, "%5uG", i);
		 }
	}
	else
	{
	    unsigned int NumInMegabytes = (unsigned int)(Number64 >> 20);			// Number64 / (1024*1024)
	    j = ( ((unsigned int)(Number64 & 0x000FFFFF)) * 10 ) >> 20;	// (Number64 - i*1024*1024) * 10 / (1024*1024);

	    if(bExactly && (NumInMegabytes < 99999))
	    {
		if(j >= 5) NumInMegabytes++;
		sprintf(str, "%5uM", NumInMegabytes);
	    }
	    else
	    {
		i = NumInMegabytes >> 10;			// NumInMegabytes / 1024	i - number of gigabytes
//		j = (NumInMegabytes - (i << 10) )*10 / 1024;
		j = ( (NumInMegabytes & 0x000003FF) * 10 ) >> 10;	// (NumInMegabytes - i*1024) * 10 / 1024;

		if(i >= 999 || (i >= 99 && !bAllowDot))
		{
			if(j >= 5) i++;
			sprintf(str, "%5uG", i);
		}
		else sprintf(str, "%3u.%1uG", i, j);
	    }
	}

        return str;
}

// =========================================================================================== 

#if defined(_T_HIST) || defined(_LNKSTAT)

void PrepareFileName(const char* namefmt, char* buff, time_t gmtDateTimeStamp)
{
        int CurrYear  = 1900 + g_StartProgramTM.tm_year;
        int CurrMonth = g_StartProgramTM.tm_mon + 1;
        int CurrDay   = g_StartProgramTM.tm_mday;

        int CurrYDay  = g_StartProgramTM.tm_yday + 1;
        int CurrWDay  = g_StartProgramTM.tm_wday;

	int CurrHour  = g_StartProgramTM.tm_hour;
	int CurrMin   = g_StartProgramTM.tm_min;
	int CurrSec   = g_StartProgramTM.tm_sec;

        while(*namefmt)
        {
		char c = *namefmt++;

		if(c == '%')
		{
		    switch(c = *namefmt++)
		    {
			case '%': *buff++ = '%'; break;
			case 'Y': buff += sprintf(buff, "%04d", CurrYear  );	break;
			case 'y': buff += sprintf(buff, "%02d", CurrYear % 100); break;
			case 'm': buff += sprintf(buff, "%02d", CurrMonth );	break;
			case 'd': buff += sprintf(buff, "%02d", CurrDay   );	break;
			case 'F': buff += sprintf(buff, "%04d-%02d-%02d", CurrYear, CurrMonth, CurrDay); break;
			case 'H': buff += sprintf(buff, "%02d", CurrHour  );	break;
			case 'M': buff += sprintf(buff, "%02d", CurrMin   );	break;
			case 'S': buff += sprintf(buff, "%02d", CurrSec   );	break;
			case 'j': buff += sprintf(buff, "%03d", CurrYDay  );	break;
			case 'w': buff += sprintf(buff, "%d",   CurrWDay  );	break;
			case 'u': buff += sprintf(buff, "%d",   CurrWDay ? CurrWDay : 7); break;

			case 'f':
				struct tm TM;
				safe_gmtime(&gmtDateTimeStamp, &TM);
				buff += sprintf(buff, "%04d-%02d-%02d", 1900 + TM.tm_year, TM.tm_mon + 1, TM.tm_mday);
				break;

			default:  fprintf(stderr, "Skip invalid time format '%%%c' in filename\n", c); break;
		    }
          	}
          	else *buff++ = c;
        }
        *buff = 0;
}

#endif
