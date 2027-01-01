/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#define PROG_NAME "T-Hist"
//#define _T_HIST

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <unistd.h>
#include <fcntl.h>

#include "chars.h"
#include "memory.h"
#include "datetime.h"
#include "mailers.h"
#include "addr.h"
#include "binlogs.h"
#include "lineitem.h"
#include "nodeitem.h"
#include "config.h"
#include "common.h"

char*  ctlname = NULL;
char*  outname = NULL;
char*  linkstatname = NULL;
char*  sesstatname  = NULL;
char*  cutfilename  = NULL;

time_t TimeStamp = 0, StartStatisticsTimestamp = 0, StopStatisticsTimestamp = 0;

unsigned int FirstHourOfStatistics = 0, LastHourOfStatistics = 24;

struct { unsigned int hrs, min, sec; } TimeParameterStart = { 0, 0, 0 }, TimeParameterStop = { 23, 59, 59 };

#ifdef DEBUG
#include "debug.c"
#endif

#define STRING_LEN 256

#define H_STRINGS_NUM  10
#define H_STRINGS_STEP 10	// 100 / H_STRINGS_NUM

char* HistogramStringArray[H_STRINGS_NUM];

#define TEMPLATES 9

struct
{       const unsigned int Hours;
        const unsigned int Step;
        const unsigned int Divisor;
        const unsigned int Half;
        const char* const HoursGap;
        const char* const GraphTop;
        const char* const GraphLine;
        const char* const GraphMiddle;
        const char* const GraphBottom;
        const char* const HistogramBottom;
} Tpl[TEMPLATES] = {
{  1, 1,  37,  19, "                                              ", "├───┴───┴───┼───┴───┴───┼───┴───┴───┼───┴───┴───┤", "|           |           |           |           |", "├───────────┼───────────┼───────────┼───────────┤", "├───┬───┬───┼───┬───┬───┼───┬───┬───┼───┬───┬───┤", "┼───┬───┬───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐" },
{  2, 1,  75,  37,                         "                      ", "├─┴─┴─┴─┴─┴─┼─┴─┴─┴─┴─┴─┼─┴─┴─┴─┴─┴─┼─┴─┴─┴─┴─┴─┤", "|           |           |           |           |", "├───────────┼───────────┼───────────┼───────────┤", "├─┬─┬─┬─┬─┬─┼─┬─┬─┬─┬─┬─┼─┬─┬─┬─┬─┬─┼─┬─┬─┬─┬─┬─┤", "┼─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┐" },
{  3, 1, 112,  56,                                 "              ", "├───┴───┼───┴───┼───┴───┼───┴───┼───┴───┼───┴───┤", "|       |       |       |       |       |       |", "├───────┼───────┼───────┼───────┼───────┼───────┤", "├───┬───┼───┬───┼───┬───┼───┬───┼───┬───┼───┬───┤", "┼───┬───┬───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐" },
{  4, 1, 150,  75,                                     "          ", "├──┴──┴──┴──┼──┴──┴──┴──┼──┴──┴──┴──┼──┴──┴──┴──┤", "|           |           |           |           |", "├───────────┼───────────┼───────────┼───────────┤", "├──┬──┬──┬──┼──┬──┬──┬──┼──┬──┬──┬──┼──┬──┬──┬──┤", "┼──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┐" },
{  6, 1, 225, 112,                                         "      ", "├─┴─┴─┴─┼─┴─┴─┴─┼─┴─┴─┴─┼─┴─┴─┴─┼─┴─┴─┴─┼─┴─┴─┴─┤", "|       |       |       |       |       |       |", "├───────┼───────┼───────┼───────┼───────┼───────┤", "├─┬─┬─┬─┼─┬─┬─┬─┼─┬─┬─┬─┼─┬─┬─┬─┼─┬─┬─┬─┼─┬─┬─┬─┤", "┼─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┐" },
{  8, 1, 300, 150,                                           "    ", "├──┴──┼──┴──┼──┴──┼──┴──┼──┴──┼──┴──┼──┴──┼──┴──┤", "|     |     |     |     |     |     |     |     |", "├─────┼─────┼─────┼─────┼─────┼─────┼─────┼─────┤", "├──┬──┼──┬──┼──┬──┼──┬──┼──┬──┼──┬──┼──┬──┼──┬──┤", "┼──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┐" },
{ 12, 1, 450, 225,                                             "  ", "├─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┤", "|   |   |   |   |   |   |   |   |   |   |   |   |", "├───┼───┼───┼───┼───┼───┼───┼───┼───┼───┼───┼───┤", "├─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┤", "┼─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┐" },
{ 16, 1, 600, 300,                                              " ", "├──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┤", "|  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |  |", "├──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┤", "├──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┼──┤", "┼──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┐" },
{ 24, 2, 900, 450,                                             "  ", "├─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┼─┴─┤", "|   |   |   |   |   |   |   |   |   |   |   |   |", "├───┼───┼───┼───┼───┼───┼───┼───┼───┼───┼───┼───┤", "├─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┼─┬─┤", "┼─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┐" }
};

unsigned int TplNum;

#define ASCII_LeftBlock  'A'
#define ASCII_RightBlock 'B'
#define ASCII_FullBlock  'C'
#define ASCII_Delimeter  '|'

const char* const UTF8_Delimeter = "│";

const char* const Space46 = "                                              ";
const char* const Space15 = "               ";

#define BORDER_GAP 15

const char* const InvalidTime = "Invalid time %s\n";
const char* const InvalidHistory = "Invalid binary log %s\n";
const char* const LeftBan  = "│ ░░░▒▒▒▓▓▓███ ";
const char* const RightBan = " ███▓▓▓▒▒▒░░░ │\n";
const char* const UpBan   = "┌───────────────────────────────────────────────";
const char* const DownBan = "└───────────────────────────────────────────────";
const char* const Histogram = "Histogram";
const char* const Incoming  = "Incoming";
const char* const Outgoing  = "Outgoing";
const char* const Protected = "Protected";
const char* const UnProtected = "UnProtected";

const char* const Line13 = "─────────────";
const char* const Line12 = "────────────";

const char* const Help = 
"Usage:  t-hist [option]... [binary-log]...\n\n"
"By default, the configuration file is 't-hist.ctl' in the current directory.\n"
"You can use a different configuration file using the '-c' command-line option.\n\n"
"Options:\n"
"  -c[<config-file>|-]      -c<config-file>    Set configuration file name\n"
"                           -c, -c-            Do not use configuration file\n"
"  -o[<load-file>|-]        -o<load-file>      Set 'Output <load-file>'\n"
"                           -o, -o-            Do not create file with load graph and histogramms\n"
"  -l[<links-file>|-]       -l<links-file>     Set 'LinkStat <links-file>'\n"
"                           -l, -l-            Do not create link statistics file\n"
"  -e[<sessions-file>|-]    -e<sessions-file>  Set 'SessionStat <sessions-file>'\n"
"                           -e, -e-            Do not create session statistics file\n"
"  -d[<DD.MM.YYYY>]         -d<DD.MM.YYYY>     Set 'Date <DD.MM.YYYY>' (fields of the date can be\n"
"                                              negative for relative date setting)\n"
"                           -d                 Use today's date\n"
"  -t[<hh:mm:ss-HH:MM:SS>]  -t[<hh:mm:ss-HH:MM:SS>]  Set 'Time <hh:mm:ss-HH:MM:SS>'\n"
"                           -t                 Set 'Time 0:00:00-23:59:59'\n"
"  -a[<addr>]               -a<addr>           Add 'Addr <address>' to processing\n"
"                           -a                 Add 'Addr *:*/*.*' to processing\n"
"  -b[+|-|<mask>]           -b, -b+            Set 'BusyHist Yes'\n"
"                           -b-                Set 'BusyHist No'\n"
"                           -b<mask>           Set 'BusyHist <mask>'\n"
"  -g[+|-]                  -g, -g+            Set 'Group Yes'\n"
"                           -g-                Set 'Group No'\n"
"  -k[+|-]                  -k, -k+            Set 'KeepAll Yes'\n"
"                           -k-                Set 'KeepAll No'\n"
"  -m[+|-|g]                -m, -m+            Set 'MiddLine Yes'\n"
"                           -m-                Set 'MiddLine No'\n"
"                           -mg                Set 'MiddLine Group'\n"
"  -n[+|-]                  -n, -n+            Set 'NoDrawEmpty Yes'\n"
"                           -n-                Set 'NoDrawEmpty No'\n"
"  -p[+|-]                  -p, -p+            Set 'ProtectSummary Yes'\n"
"                           -p-                Set 'ProtectSummary No'\n"
"  -r[+|-]                  -r, -r+            Set 'DecimalUnits Yes'\n"
"                           -r-                Set 'DecimalUnits No'\n"
"  -s[s|t|c]                -s, -ss            Set 'ShowValue Ses'\n"
"                           -st                Set 'ShowValue Time'\n"
"                           -sc                Set 'ShowValue CPS'\n"
"  -w[+|-|<N>]              -w, -w+            Set 'WideScreen Yes'\n"
"                           -w-                Set 'WideScreen No'\n"
"                           -w<N>              Set 'WideScreen <N>'\n"
"  -z[<N>]                  -z                 Set 'TimeShift Auto'\n"
"                           -z<N>              Set 'TimeShift <N>' (can be negative)"
COMMON_HELP;

FILE*  fl = NULL;
FILE*  fs = NULL;

struct TotalInfo* pTotalInfo = NULL;

bool bSystemNamePresent = false, bGroupCommentPresent = false;
bool bProtectedPresent = false, bAllowCountProtected = true;
bool bListedPresent = false, bAllowCountListed = true;

unsigned int SessionStartOffset, SessionStopOffset;

unsigned int BusyPattern[97];

void ProgExit(const char* format, const char* string, int errlevel)
{
        if(format) fprintf(stderr, format, string);
	fputc('\n', stderr);

        if(fl) fclose(fl);
        if(fs) fclose(fs);
        FreeNodeItemList();
        FreeLineItemList();
	for(int i = 0; i < H_STRINGS_NUM; i++) MyFree((void**) &HistogramStringArray[i]);
        MyFree((void**) &pTotalInfo);
        MyFree((void**) &ctlname);
        MyFree((void**) &outname);
        MyFree((void**) &linkstatname);
        MyFree((void**) &sesstatname);
        MyFree((void**) &cutfilename);
        exit(errlevel);
}

unsigned int EvalSecondsOnInterval(unsigned int LowBound, unsigned int HighBound)
{
	unsigned int res = 0;
        if(SessionStartOffset < LowBound)
        {
		if(SessionStopOffset >= HighBound) res = Tpl[TplNum].Divisor;
                else if(SessionStopOffset > LowBound) res = SessionStopOffset - LowBound;
        }
        else if(SessionStartOffset < HighBound)
        	{
			if(SessionStopOffset >= HighBound) res = HighBound - SessionStartOffset;
                	else res = Record.SessionTime;
        	}
        return res;
}

char* sPrintPercent(char* buff, unsigned int a, unsigned int b)
{
	if(!a || !b)
	{
		sprintf(buff, "    0%%");
		return buff;
	}

	if(a >= b)
	{
		sprintf(buff, "  100%%");
		return buff;
	}

	unsigned int total_tenths = (a * 1000 + (b >> 1)) / b;
	unsigned int percent = total_tenths / 10;
	unsigned int tenths  = total_tenths % 10;

	if(percent || tenths) sprintf(buff, "%3u.%u%%", percent, tenths);
	else sprintf(buff, "< 0.1%%");

        return buff;
}

void PrintGraphLine(bool bTextInformationPresent)
{       
	unsigned int BytesRcvOffset = 30, BytesSntOffset = 40, ShowOffset = 50, LineOffset = BUFF_LEN_HALF;
        unsigned int k = 0;

	memset(strbuff, 0, BUFF_LEN);

        Int64toStr(pNodeItem->BytesRcv, false, true, strbuff + BytesRcvOffset);
	if(strbuff[BytesRcvOffset] != ' ') Int64toStr(pNodeItem->BytesRcv, false, false, strbuff + BytesRcvOffset);

        Int64toStr(pNodeItem->BytesSnt, false, true, strbuff + BytesSntOffset);
	if(strbuff[BytesSntOffset] != ' ') Int64toStr(pNodeItem->BytesSnt, false, false, strbuff + BytesSntOffset);

        switch(Key[KEY_SHOWVALUE].value)
        {
		case SHOW_SES:
	                k = pNodeItem->Sessions;
	                break;

	        case SHOW_TIME:
        	        k = pNodeItem->SessionTime / 60;
                	break;

	        case SHOW_CPS:
        	        k = (unsigned int)(pNodeItem->TransferTime > 1 ? (pNodeItem->BytesRcv + pNodeItem->BytesSnt) / pNodeItem->TransferTime : pNodeItem->BytesRcv + pNodeItem->BytesSnt);
                	break;
        }

        if(k>9999) Int32toStr(k, false, false, strbuff + ShowOffset);
        else sprintf(strbuff + ShowOffset, "  %4u", k);

        if(Key[KEY_SHOWVALUE].value == SHOW_CPS)
        {
                ShowOffset++;

                if(strbuff[BytesRcvOffset+1] == ' ') BytesRcvOffset++;
                else BytesSntOffset++;

                if(strbuff[ShowOffset] != ' ')
                {
			if(strbuff[22] == ' ') BytesRcvOffset++;
                        else BytesSntOffset++;
                }
                else ShowOffset++;
        }
        else
        {
                ShowOffset += 2;
                if(strbuff[ShowOffset] != ' ')
                {
			if(strbuff[BytesRcvOffset+1] == ' ') BytesRcvOffset++;
                        else BytesSntOffset++;
                }
                else ShowOffset++;
        }

	// convert ASCII pNodeItem->Graphic to UTF8 string
	const char* pstr = pNodeItem->Graphic;
	const char* s;
	char* pstr1 = strbuff + LineOffset;
	while(*pstr)
	{
		switch(*pstr++)
		{
			case ASCII_LeftBlock:	s = "▌"; break;
			case ASCII_RightBlock:	s = "▐"; break;
			case ASCII_FullBlock:	s = "█"; break;
			case ASCII_Delimeter:	s = UTF8_Delimeter; break;
			default:		s = " "; break;
		}
		strcpy(pstr1, s);
		pstr1 += strlen(s);
	}

	pstr = strbuff;
        if(sPrintAddr(&pNodeItem->Addr, pNodeItem->TypeMask, strbuff, 15) > 15) pstr = sSkipAddrZone(strbuff, 15);

        fprintf(fl, "%s%s%s%s%s", pstr, strbuff + LineOffset, strbuff + ShowOffset, strbuff + BytesRcvOffset, strbuff + BytesSntOffset);

	if(Key[KEY_WIDESCREEN].value && bTextInformationPresent)
	{
		fprintf(fl, " │");
		if(pNodeItem->SystemName && (Key[KEY_WIDESCREEN].value > 2))
			fprintf(fl, " %s", utf8_strncpy(strbuff, pNodeItem->SystemName, Key[KEY_WIDESCREEN].value - 2));
	}

	fputc('\n', fl);
}

void MakeHistogramStrings(unsigned int* IntervalsArray)
{
	unsigned int UpLevel, MidLevel, LowLevel;
        int i, j, k;

        for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
        {
		j = IntervalsArray[i];
                IntervalsArray[i] = (IntervalsArray[i]*100) / Tpl[TplNum].Divisor;
                if(!IntervalsArray[i] && j) IntervalsArray[i] = 1;
        }

        for(k=0, UpLevel=97, MidLevel=93, LowLevel=90;  k < H_STRINGS_NUM;  k++, UpLevel-=10, MidLevel-=10, LowLevel-=10)
        {
		if(MidLevel == 3) MidLevel = 5;

                memset(HistogramStringArray[k], 0, STRING_LEN);
                memset(strbuff, 0 ,BUFF_LEN);

                for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
                {
			j=(i+1)>>1;

                        if(i&1)
                        {
				if(IntervalsArray[i] >= UpLevel) HistogramStringArray[k][j] = 0x07;
                                else if(IntervalsArray[i] >= MidLevel) HistogramStringArray[k][j] = 0x03;
                                     else if(IntervalsArray[i] > LowLevel) HistogramStringArray[k][j] = 0x01;
                        }
                        else
                        {
				if(IntervalsArray[i] >= UpLevel) HistogramStringArray[k][j] |= 0x38;
                                else if(IntervalsArray[i] >= MidLevel) HistogramStringArray[k][j] |= 0x18;
                                     else if(IntervalsArray[i] > LowLevel) HistogramStringArray[k][j] |= 0x08;
                        }
                }

                for(i = 0; i <= INTERVALS_ARRAY_HALFSIZE; i++)		// INTERVALS_ARRAY_HALFSIZE == INTERVALS_ARRAY_SIZE/2
                {
			uint8_t c = HistogramStringArray[k][i];
			const char* s = " ";

                        if(k < H_STRINGS_NUM-1)
                        {
				if(c==0x03 || c==0x07 || c==0x0F) s="▌";
                                else if(c==0x0B || c==0x19 || c==0x1B) s="▄";
                                     else if(c==0x1F || c==0x3B || c==0x3F) s="█";
                                          else if(c==0x18 || c==0x38 || c==0x39) s="▐";
//                                               else s=" ";
                        }
                        else
                        {
/*				if(c==0x01 || c==0x03 || c==0x07 || c==0x0F) s="▌";
                                else if(c==0x09 || c==0x0B || c==0x19 || c==0x1B) s="▄";
                                     else if(c==0x1F || c==0x3B || c==0x3F) s="█";
                                          else if(c==0x08 || c==0x18 || c==0x38 || c==0x39) s="▐";
//                                               else s=" ";
*/
//				if(i==0 && c==0x08) c=0x18;

				if(i || c!=0x08)
				{
					if(c==0x01 || c==0x08 || c==0x09) s="_";
					else if(c==0x03 || c==0x07 || c==0x0F) s="▌";
	                                     else if(c==0x0B || c==0x19 || c==0x1B) s="▄";
						  else if(c==0x1F || c==0x3B || c==0x3F) s="█";
						       else if(c==0x18 || c==0x38 || c==0x39) s="▐";
				}
                        }
			strcpy(strbuff + strlen(strbuff), s);
                }

		if(*strbuff == ' ')
		{
			strcpy(HistogramStringArray[k], UTF8_Delimeter);
			strcpy(HistogramStringArray[k] + strlen(UTF8_Delimeter), strbuff + 1);
		}
		else strcpy(HistogramStringArray[k], strbuff);
        }
}

uint8_t GetHistogramMask(char *maskstr)
{
	uint8_t res=0;

        for(char* pstr = maskstr; isNotBreakChar(*pstr); pstr++)
	    switch(*pstr)
	    {
		case 't' :
		case 'T' : res |= H_TOTAL;   break;

                case 'i' :
		case 'I' : res |= H_IN;      break;

                case 'o' :
		case 'O' : res |= H_OUT;     break;

                case 'p' :
		case 'P' : res |= H_PROT;    break;

                case 'u' :
		case 'U' : res |= H_UNPROT;  break;

		case '$' : res |= H_NOEMPTY; break;

//		default  : fprintf(stderr, "Skipping invalid character '%c' in BusyHist mask\n", *pstr); break;
		default  : ProgExit("Invalid 'BusyHist' mask: %s", maskstr, -1);
	    }
        return res;
}

void PrepareGraphic(struct NodeItem* h)
{
	h->Graphic = (char*)MyMalloc(STRING_LEN);
        strcpy(h->Graphic, Tpl[TplNum].GraphLine);
}

int ReadTimeParameter(char* str)
{
	FirstHourOfStatistics = 0;
        TimeParameterStart.hrs = TimeParameterStart.min = TimeParameterStart.sec = 0;

	if(!SkipSpaces(str, &str))
	{
		LastHourOfStatistics = 24;
		TimeParameterStop.hrs = 23;
		TimeParameterStop.min = TimeParameterStop.sec = 59;
		return 0;
	}

        while(isdigit(*str)) FirstHourOfStatistics = FirstHourOfStatistics*10 + (*str++ - '0');
        if(FirstHourOfStatistics > 23) return 1;

        TimeParameterStart.hrs = FirstHourOfStatistics;

        SkipSpaces(str, &str);

        if(*str == ':')
        {
                str++;
                SkipSpaces(str, &str);
                while(isdigit(*str)) TimeParameterStart.min = TimeParameterStart.min*10 + (*str++ - '0');
                if(TimeParameterStart.min > 59) return 1;
                SkipSpaces(str, &str);
        }

        if(*str == ':')
        {
                str++;
                SkipSpaces(str, &str);
                while(isdigit(*str)) TimeParameterStart.sec = TimeParameterStart.sec*10 + (*str++ - '0');
                if(TimeParameterStart.sec > 59) return 1;
                SkipSpaces(str, &str);
        }

        if(*str++ != '-') return 1;

        LastHourOfStatistics = 0;
        TimeParameterStop.hrs = TimeParameterStop.min = TimeParameterStop.sec = 0;

        SkipSpaces(str, &str);
        while(isdigit(*str)) LastHourOfStatistics = LastHourOfStatistics*10 + (*str++ - '0');
        if(LastHourOfStatistics > 24) return 1;

        TimeParameterStop.hrs = LastHourOfStatistics;

        SkipSpaces(str, &str);

        if(*str == ':')
        {
                str++;
                SkipSpaces(str, &str);
                while(isdigit(*str)) TimeParameterStop.min = TimeParameterStop.min*10 + (*str++ - '0');
                if(TimeParameterStop.min > 59) return 1;
                SkipSpaces(str, &str);
        }

        if(*str == ':')
        {
                str++;
                SkipSpaces(str, &str);
                while(isdigit(*str)) TimeParameterStop.sec = TimeParameterStop.sec*10 + (*str++ - '0');
                if(TimeParameterStop.sec > 59) return 1;
                SkipSpaces(str, &str);
        }

        if(isNotBreakChar(*str)) return 1;

        if(TimeParameterStop.min || TimeParameterStop.sec)
        {
                if(LastHourOfStatistics == 24) return 1;
                LastHourOfStatistics++;
        }
        else	// HH:00:00
	{
		if(!LastHourOfStatistics) LastHourOfStatistics = 24;

		if(LastHourOfStatistics == 24)
		{
			TimeParameterStop.hrs = 23;
			TimeParameterStop.min = TimeParameterStop.sec = 59;
		}
	}

        return 0;
}

unsigned int StepHour(unsigned int hour)
{
	if((hour += Tpl[TplNum].Step) > 23) hour-=24;
        return hour;
}

unsigned int PrintTime()
{
	unsigned int i, j;
        fprintf(fl, "              %2u", FirstHourOfStatistics);
        j = StepHour(FirstHourOfStatistics);
        for(i = Tpl[TplNum].Step; i < Tpl[TplNum].Hours; i += Tpl[TplNum].Step)
        {
		fprintf(fl, "%s%2u", Tpl[TplNum].HoursGap, j);
                j = StepHour(j);
        }
        if(!j) j = 24;
        return j;
}

void PrintBottomOfHistogram(unsigned int a, unsigned int b, char* strbuff)
{
	fprintf(fl, "             0%%%s  %% of time\n", Tpl[TplNum].HistogramBottom);
        unsigned int j = PrintTime();
        fprintf(fl, "%s%2u  online:%s\n\n", Tpl[TplNum].HoursGap, j, sPrintPercent(strbuff, a, b));
}

char PrintHeaderFmt[] = "%s%2u\n%s%sSes  Rcvd  Sent";

void PrintHeader(unsigned int TextInformationType)  // 0 - none; 1 - FTN-system info; 2 - Group info
{
	unsigned int j = PrintTime();
        fprintf(fl, PrintHeaderFmt, Tpl[TplNum].HoursGap, j, Space15, Tpl[TplNum].GraphTop);
	if((Key[KEY_WIDESCREEN].value > 2) && TextInformationType)
		fprintf(fl, "   %s", utf8_strncpy(strbuff, (TextInformationType == 1 ? "FTN-system info" : "Group info"), Key[KEY_WIDESCREEN].value - 2));

	fputc('\n', fl);
}

void PrintTail()
{
        fprintf(fl, "%s\n", Tpl[TplNum].GraphBottom);
        unsigned int j = PrintTime();
        fprintf(fl, "%s%2u\n\n", Tpl[TplNum].HoursGap, j);
}

void PrintHistogramName(unsigned int Counter, const char* Name)
{       
	unsigned int i = 10 + strlen(Name);

        if(pLineItem->LineNameUtf8Len) i += pLineItem->LineNameUtf8Len + 3;
        else if(Counter) i += 9;

        if(i < 79) for(i = (80-i)/2; i; i--) fputc(' ', fl);

        if(pLineItem->LineNameUtf8Len) fprintf(fl, "%s - %s %s\n", pLineItem->LineName, Name, Histogram);
        else if(Counter) fprintf(fl, "Line %u - %s %s\n", Counter, Name, Histogram);
             else fprintf(fl, "%s %s\n", Name, Histogram);
}

char FirstDateAndTimeStr[80]  = {0};
char SecondDateAndTimeStr[80] = {0};

void PrintStatisticsDateAndTime(FILE* fl)
{
	struct tm TM;

	if( !FirstDateAndTimeStr[0] )
	{
        	int i, j, k;
		const char* const TimeFmt = ", %d %B %Y, %A\n";

        	if(FirstHourOfStatistics < LastHourOfStatistics)
        	{
			safe_gmtime(&StartStatisticsTimestamp, &TM);

                	i =  sprintf(strbuff, "From %u:%02u:%02u to %u:%02u:%02u",
					TimeParameterStart.hrs, TimeParameterStart.min, TimeParameterStart.sec,
					TimeParameterStop.hrs, TimeParameterStop.min, TimeParameterStop.sec);

			i += strftime(strbuff + i, BUFF_LEN - i, TimeFmt, &TM);

			k = (i < 80 ? (81 - i) >> 1 : 0);
			for(j = 0; j < k; j++) FirstDateAndTimeStr[j] = ' ';

			strncpy(FirstDateAndTimeStr + j, strbuff, 79 - j);
        	}
		else
		{
			safe_gmtime(&StartStatisticsTimestamp, &TM);

                	i =  sprintf(strbuff, "From: %2u:%02u:%02u", TimeParameterStart.hrs, TimeParameterStart.min, TimeParameterStart.sec);
			i += strftime(strbuff + i, BUFF_LEN_HALF - i, TimeFmt, &TM);

			safe_gmtime(&StopStatisticsTimestamp, &TM);

                	j =  sprintf(strbuff + BUFF_LEN_HALF, "To  : %2u:%02u:%02u", TimeParameterStop.hrs, TimeParameterStop.min, TimeParameterStop.sec);
			j += strftime(strbuff + BUFF_LEN_HALF + j, BUFF_LEN_HALF - j, TimeFmt, &TM);

			if(j > i) i = j;
			k = (i < 80 ? (81 - i) >> 1 : 0);

			for(j = 0; j < k; j++)  FirstDateAndTimeStr[j] = SecondDateAndTimeStr[j] = ' ';

			strncpy(FirstDateAndTimeStr + j, strbuff, 79 - j);
			strncpy(SecondDateAndTimeStr + j, strbuff + BUFF_LEN_HALF, 79 - j);
        	}
	}

       	if(FirstHourOfStatistics < LastHourOfStatistics) fputs(FirstDateAndTimeStr, fl);
	else { fputs(FirstDateAndTimeStr, fl); fputs(SecondDateAndTimeStr, fl); }

	fputc('\n', fl);
}

void PrintLinkTableLine(bool bTextInformationPresent)
{
	if(pNodeItem->SesIn)
	{
		if(pNodeItem->SesIn < 1000) fprintf(fs, "%3u│%s ║", pNodeItem->SesIn,
							sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 8));
		else if(pNodeItem->SesIn < 10000)
			{
				if(pNodeItem->SesInTime < 36000) fprintf(fs, "%u%s ║", pNodeItem->SesIn,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 8));
				else fprintf(fs, "%u%s║", pNodeItem->SesIn, sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 9));
			}
			else if(pNodeItem->SesInTime < 36000) fprintf(fs, "%u%s║", pNodeItem->SesIn, sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 8));
				else fprintf(fs, "%u%s", pNodeItem->SesIn, sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 9));
	}
	else fprintf(fs, "  -│ -:--:-- ║");

	if(pNodeItem->SesOut)
	{
		if(pNodeItem->SesOut < 1000) fprintf(fs, "%3u│%s ║", pNodeItem->SesOut,
							sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 8));
		else if(pNodeItem->SesOut < 10000)
			{
				if(pNodeItem->SesOutTime < 36000) fprintf(fs, "%u%s ║", pNodeItem->SesOut,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 8));
				else fprintf(fs, "%u%s║", pNodeItem->SesOut, sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 9));
			}
			else if(pNodeItem->SesOutTime < 36000) fprintf(fs, "%u%s║", pNodeItem->SesOut, sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 8));
				else fprintf(fs, "%u%s", pNodeItem->SesOut, sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 9));
	}
	else fprintf(fs, "  -│ -:--:-- ║");

	fprintf(fs, "%s ║%s║%s║%s║",
			sPrintTimePeriod(strbuff, pNodeItem->SessionTime, 8),
			Int64toStr(pNodeItem->BytesRcv, false, true, strbuff + 20),
			Int64toStr(pNodeItem->BytesSnt, false, true, strbuff + 40),
			Int64toStr(pNodeItem->TransferTime > 1 ? (pNodeItem->BytesRcv + pNodeItem->BytesSnt) / pNodeItem->TransferTime
								: pNodeItem->BytesRcv + pNodeItem->BytesSnt, false, true, strbuff + 60));

	if(Key[KEY_WIDESCREEN].value && bTextInformationPresent && pNodeItem->SystemName)
		fprintf(fs, " %s", utf8_strncpy(strbuff, pNodeItem->SystemName, Key[KEY_WIDESCREEN].value));

	fputc('\n', fs);
}

void PrintTotalStatistic(FILE* fl)
{
	fprintf(fl, "┌──────────────────────────┬───────────────────────┬──────────────────────────┐\n"
		    "│ Total Received :  %s │ Total Ses In  :%6u │ Time In      :%s │\n",
			Int64toStr(pTotalInfo->TotBytesRcv, false, true, strbuff),
			pTotalInfo->TotSesIn,
			sPrintTimePeriod(strbuff + 20, pTotalInfo->TotSesInTime, 10));

	fprintf(fl, "│ Total Sent     :  %s │ Total Ses Out :%6u │ Time Out     :%s │\n",
                        Int64toStr(pTotalInfo->TotBytesSnt, false, true, strbuff),
			pTotalInfo->TotSesOut,
			sPrintTimePeriod(strbuff + 20, pTotalInfo->TotSesOutTime, 10));

	fprintf(fl, "│ Total Traffic  :  %s │ Total Sessions:%6u │ Time Online  :%s │\n",
                        Int64toStr(pTotalInfo->TotBytesSnt + pTotalInfo->TotBytesRcv, false, true, strbuff),
			pTotalInfo->TotSessions,
			sPrintTimePeriod(strbuff + 20, pTotalInfo->TotSesTime, 10));

	if(bAllowCountProtected && Key[KEY_PROTECTSUMMARY].value)
	{
		fprintf(fl, "├──────────────────────────┼───────────────────────┼──────────────────────────┤\n"
			    "│ Protected Rcvd :  %s │ Prot Ses In   :%6u │ Protected In :%s │\n",
	                        Int64toStr(pTotalInfo->TotBytesProtRcv, false, true, strbuff),
				pTotalInfo->TotProtSesIn,
				sPrintTimePeriod(strbuff + 20, pTotalInfo->TotProtSesInTime, 10));

		fprintf(fl, "│ Protected Sent :  %s │ Prot Ses Out  :%6u │ Protected Out:%s │\n",
	                        Int64toStr(pTotalInfo->TotBytesProtSnt, false, true, strbuff),
				pTotalInfo->TotProtSesOut,
				sPrintTimePeriod(strbuff + 20, pTotalInfo->TotProtSesOutTime, 10));

		fprintf(fl, "│ Protected Total:  %s │ Prot Ses Total:%6u │ Protected Tot:%s │\n",
	                        Int64toStr(pTotalInfo->TotBytesProtRcv + pTotalInfo->TotBytesProtSnt, false, true, strbuff),
				pTotalInfo->TotProtSes,
				sPrintTimePeriod(strbuff + 20, pTotalInfo->TotProtSesTime, 10));

		fprintf(fl, "├──────────────────────────┼───────────────────────┼──────────────────────────┤\n"
			    "│ UnProt Received:  %s │ UnProt Ses In :%6u │ UnProt In    :%s │\n",
				Int64toStr(pTotalInfo->TotBytesRcv - pTotalInfo->TotBytesProtRcv, false, true, strbuff),
				pTotalInfo->TotSesIn - pTotalInfo->TotProtSesIn,
				sPrintTimePeriod(strbuff + 20, pTotalInfo->TotSesInTime - pTotalInfo->TotProtSesInTime, 10));

		fprintf(fl, "│ UnProt Sent    :  %s │ UnProt Ses Out:%6u │ UnProt Out   :%s │\n",
	                        Int64toStr(pTotalInfo->TotBytesSnt - pTotalInfo->TotBytesProtSnt, false, true, strbuff),
				pTotalInfo->TotSesOut - pTotalInfo->TotProtSesOut,
				sPrintTimePeriod(strbuff + 20, pTotalInfo->TotSesOutTime - pTotalInfo->TotProtSesOutTime, 10));

		fprintf(fl, "│ UnProt Total   :  %s │ UnProt Ses Tot:%6u │ UnProt Total :%s │\n",
	                        Int64toStr(pTotalInfo->TotBytesRcv + pTotalInfo->TotBytesSnt - pTotalInfo->TotBytesProtRcv - pTotalInfo->TotBytesProtSnt, false, true, strbuff),
	                        pTotalInfo->TotSessions - pTotalInfo->TotProtSes,
				sPrintTimePeriod(strbuff + 20, pTotalInfo->TotSesTime - pTotalInfo->TotProtSesTime, 10));
	}

        fputs("└──────────────────────────┴───────────────────────┴──────────────────────────┘\n", fl);

	if(Key[KEY_DECIMALUNITS].value) fputs(" K is kB (1000 bytes), M is MB (1,000,000 bytes), G is GB (1,000,000,000 bytes)\n\n", fl);
	else fputs("  K is KiB (1024 bytes), M is MiB (1048576 bytes), G is GiB (1073741824 bytes)\n\n", fl);
}

void PrintLinkHeader(bool group, bool prot, bool list)
{
                fprintf(fs,
"╔══════════════════╦═══════════════════════════╦═════════╦═════════════╦══════╗\n"
"║                  ║      Sessions / Time      ║  Time   ║   Traffic   ║  CPS ║\n"
"║     %s      ╠═════════════╦═════════════╣ online  ╠══════╦══════╣ bytes║\n"
"║%s            %s║   Incoming  ║   Outgoing  ║ In+Out  ║ Rcvd ║ Sent ║ /sec ║\n"
"╠%s════════════════%s╬═══╤═════════╬═══╤═════════╬═════════╬══════╬══════╬══════╣\n",
			group ? " Group " : "Address",
			prot  ? "pwd" : "   ",      list  ? "lst" : "   ",
			prot  ? UTF8_Delimeter : "═", list  ? UTF8_Delimeter : "═");
}

const char* const LinkBottom =
"╚══════════════════╩═══╧═════════╩═══╧═════════╩═════════╩══════╩══════╩══════╝";


int main(int argc,char** argv)
{
        char *pstr, *pstr1;
	unsigned int i, j;
	int k;
 	struct tm TM;

	bool bNoOneFileProcessedYet = true, bNoPreviousHistory = false, bBinkPlusFirstFile = false;
        unsigned int ParseSection = 0, CutRecordsCounter = 0, CurrentMailer;
	time_t CutTimestamp = 0;

	time(&g_StartProgramTimestamp);
	safe_localtime(&g_StartProgramTimestamp, &g_StartProgramTM);

        fprintf(stderr, FULL_PROG_NAME "\nHistory utility" COMMON_HEADER);

        ctlname = (char*)MyMalloc(_MAX_PATH);
        outname = (char*)MyMalloc(_MAX_PATH);
        linkstatname = (char*)MyMalloc(_MAX_PATH);
        sesstatname = (char*)MyMalloc(_MAX_PATH);
        strcpy(ctlname,"t-hist.ctl");
        strcpy(outname,"t-hist.out");
        strcpy(linkstatname,"t-hist.lnk");
        strcpy(sesstatname,"t-hist.ses");

// ==== Command line options processing ======================================================================================

        for(--argc; argc; argc--)
        {       
		pstr = *++argv;
                if(*pstr == '-')
		{
			pstr++;
			char FirstChar = *(pstr + 1), SecondChar = *(pstr + 2);

                	switch(*pstr++)
                	{	// *pstr == FirstChar
			case 'a':
				pNodeItem = ReadNodeItem(pstr, Key[KEY_WIDESCREEN].value);
				if(pNodeItem) InsertNodeItemList(pNodeItem);
				else fprintf(stderr, g_InvalidAddr, AddrStringWithoutComment(pstr));
				break;

			case 'b':					// BusyHist
				Key[KEY_BUSYHIST].parse = 0;		// KEY_BUSYHIST == KEY_HISTOGRAMMASK

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_HISTOGRAMMASK].value = H_ALL;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_HISTOGRAMMASK].value = H_ALL;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
                        		Key[KEY_HISTOGRAMMASK].value = 0;
					break;

				default:
					Key[KEY_HISTOGRAMMASK].value = GetHistogramMask(pstr);
				}

                        	break;

			case 'c':					// config file name
				switch(FirstChar)
				{
				case '\0':
					strcpy(ctlname, g_NullDevice);
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					strcpy(ctlname, g_NullDevice);
					break;

				default:
					strcpy(ctlname, pstr);
				}

                        	break;

                  	case 'd': 					// Date
				Key[KEY_DATE].parse = 0;
				TimeStamp = GetDateTimestamp(pstr);
                        	break;

                  	case 'e':					// SessionStat
				Key[KEY_SESSIONSTAT].parse = 0;

                                if(!FirstChar)
				{
					strcpy(sesstatname, g_NullDevice);
					break;
				}

				if(FirstChar == '-')
				{
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					strcpy(sesstatname, g_NullDevice);
					break;
				}

	                        if(FirstChar == '+')
                        	{
					Key[KEY_SESSIONSTAT].value = 1;
	                                pstr++;
	                        }

                        	for(pstr1 = sesstatname, i = _MAX_PATH; isNotBreakChar(*pstr) && i; *pstr1++ = *pstr++, i--);
                        	*pstr1 = 0;

                        	break;

                  	case 'g':					// Group
				Key[KEY_GROUP].parse = 0;

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_GROUP].value = 1;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_GROUP].value = 1;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_GROUP].value = 0;
					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
	                        break;

			case 'k':                     			// KeepAll
				Key[KEY_KEEPALL].parse = 0;

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_KEEPALL].value = 1;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_KEEPALL].value = 1;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_KEEPALL].value = 0;
					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
                        	break;

			case 'l':					// LinkStat
				Key[KEY_LINKSTAT].parse = 0;

                                if(!FirstChar)
				{
					strcpy(linkstatname, g_NullDevice);
					break;
				}

				if(FirstChar == '-')
				{
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					strcpy(linkstatname, g_NullDevice);
					break;
				}

                        	if(FirstChar == '+')
                        	{       
					Key[KEY_LINKSTAT].value = 1;
                               		pstr++;
                        	}

                        	for(pstr1 = linkstatname, i = _MAX_PATH; isNotBreakChar(*pstr) && i; *pstr1++ = *pstr++, i--);
                        	*pstr1 = 0;

                        	break;

			case 'm':					// MiddLine
				Key[KEY_MIDDLINE].parse = 0; 

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_MIDDLINE].value = 1;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_MIDDLINE].value = 1;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_MIDDLINE].value = 0;
					break;

				case 'g':
				case 'G':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_MIDDLINE].value = 2;
					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
                        	break;

                  	case 'n':					// NoDrawEmpty
				Key[KEY_NODRAWEMPTY].parse = 0; 

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_NODRAWEMPTY].value = 1;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_NODRAWEMPTY].value = 1;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_NODRAWEMPTY].value = 0;
					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
                        	break;

                  	case 'o':					// Output
                        	Key[KEY_OUTPUT].parse = 0;

                                if(!FirstChar)
				{
					strcpy(outname, g_NullDevice);
					break;
				}

				if(FirstChar == '-')
				{
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					strcpy(outname, g_NullDevice);
					break;
				}

                        	if(FirstChar == '+')
                        	{       
					Key[KEY_OUTPUT].value = 1;
                                	pstr++;
                        	}

                        	for(pstr1 = outname, i = _MAX_PATH; isNotBreakChar(*pstr) && i; *pstr1++ = *pstr++, i--);
                        	*pstr1 = 0;

                        	break;

                  	case 'p':					// ProtectSummary
				Key[KEY_PROTECTSUMMARY].parse = 0; 

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_PROTECTSUMMARY].value = 1;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_PROTECTSUMMARY].value = 1;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_PROTECTSUMMARY].value = 0;
					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
                        	break;

                  	case 'r':					// Group
				Key[KEY_DECIMALUNITS].parse = 0;

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_DECIMALUNITS].value = 1;
					break;

				case '+':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_DECIMALUNITS].value = 1;
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_DECIMALUNITS].value = 0;
					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
	                        break;

			case 's':					// ShowValue
				Key[KEY_SHOWVALUE].parse = 0;

				if(FirstChar)
				{
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);

					switch(FirstChar)
					{
					case 'c':
					case 'C':
						Key[KEY_SHOWVALUE].value = SHOW_CPS;
						break;

					case 's':
					case 'S':
						Key[KEY_SHOWVALUE].value = SHOW_SES;
						break;

					case 't':
					case 'T':
						Key[KEY_SHOWVALUE].value = SHOW_TIME;
						break;

					default:
						ProgExit(g_UnknownOption, pstr-2, -1);
					}
				}
				else Key[KEY_SHOWVALUE].value = SHOW_SES;
                        	break;

                  	case 't':					// Time
                        	Key[KEY_TIME].parse = 0;
                        	if(ReadTimeParameter(pstr)) ProgExit(InvalidTime, pstr, -1);
                        	break;

	                case 'w':					// WideScreen
        	                Key[KEY_WIDESCREEN].parse = 0;

				switch(FirstChar)
				{
				case '-': 
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_WIDESCREEN].value = 0;
					break;

				case '+' :
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					Key[KEY_WIDESCREEN].value = WIDESCREEN_MAX;
					break;

				case '\0':
					Key[KEY_WIDESCREEN].value = WIDESCREEN_MAX;
					break;

				case '0' ... '9':

					k = atoi(pstr);

					if(k < 80 || k > WIDESCREEN_MAX + 80 )
					{
						if(k < 80) k = 80;
						else k = WIDESCREEN_MAX + 80;

						fprintf(stderr, "Right margin changed to %d\n", k);
					}

					Key[KEY_WIDESCREEN].value = k - 80;

					break;

				default:
					ProgExit(g_UnknownOption, pstr-2, -1);
				}
	                        break;

			case 'z':
				Key[KEY_TIMESHIFT].parse = 0;

				switch(FirstChar)
				{
				case '\0':
					Key[KEY_TIMESHIFT].value = INT_MIN;
					break;

				case '-': 
				case '+' :
					if(!isdigit(SecondChar)) ProgExit(g_UnknownOption, pstr-2, -1);
					k = atoi(pstr);
					if(k > 23 || k < -23) ProgExit(g_UnknownOption, pstr-2, -1);
                                       	Key[KEY_TIMESHIFT].value = k;
					break;

				case '0' ... '9':
					k = atoi(pstr);
					if(k > 23 || k < -23) ProgExit(g_UnknownOption, pstr-2, -1);
                                       	Key[KEY_TIMESHIFT].value = k;
					break;

				default:
                        		if(strcasecmp(pstr, "AUTO")) ProgExit(g_UnknownOption, pstr-2, -1);
					else Key[KEY_TIMESHIFT].value = INT_MIN;
				}

				break;

			case '?':
				if(FirstChar) ProgExit(g_UnknownOption, pstr-2, -1);
	                        ProgExit(Help, NULL, 0);
                        	break;

			case 'h':
				if(FirstChar)
				{
					if(strcasecmp(pstr - 1, "help")) ProgExit(g_UnknownOption, pstr-2, -1);
					ProgExit(Help, NULL, 0);
				}
				else ProgExit(Help, NULL, 0);
	                        break;

	                case '-':
	                        if(strcasecmp(pstr, "help")) ProgExit(g_UnknownOption, pstr-2, -1);
				ProgExit(Help, NULL, 0);
	                        break;

	                default:
        	                ProgExit(g_UnknownOption, pstr-2, -1);
			}
		}
		else
		{
                        CreateNewListItem();
                        if(!AddLogFileNameToListItem(pstr)
			    || (isMailerBinkd(pLineItem->Mailer) && !pLineItem->LinesIn && !pLineItem->LinesOut)
			  ) ProgExit("Invalid binary log name: %s", pstr, -1);
			bNoOneFileProcessedYet = false;
		}
        }

// ==== Config file processing ======================================================================================

        if((fl = fopen(ctlname, "rt")))
	{
            for(j = 1; fgets(strbuff, BUFF_LEN, fl); j++) if(SkipSpaces(strbuff, &pstr))
            {       
                for(i = 0; i < KEYS; i++) if(!strncasecmp(pstr, Key[i].str, Key[i].len)) break;

                if(i == KEYS || (!SkipSpaces(pstr + Key[i].len, &pstr) && Key[i].nonempty) )
#ifdef __linux__
                        ConfigError(j, "invalid parameter or its value, or config file not in unix format (use dos2unix to convert it)");
#else
                        ConfigError(j, "invalid parameter or its value");
#endif
                if(!Key[i].parse) continue;

                if(Key[i].permission)
                {
			if(!ParseSection) ConfigError(j, "no section defined");

                        if(!(Key[i].permission & ParseSection)) ConfigError(j, ParseSection == PARSE_COMMON_KEY ?
										"parameter not allowed in [COMMON] section" :
                                				                "parameter not allowed in [LINE] section");
                }

                switch(i)
		{
                case KEY_HISTORY:

                        if(!bNoPreviousHistory) ConfigError(j, "parameter 'History' already defined in current [LINE] section");
                        if(!AddLogFileNameToListItem(pstr)
			    || (isMailerBinkd(pLineItem->Mailer) && !pLineItem->LinesIn && !pLineItem->LinesOut)
			  ) ConfigError(j, "invalid 'History' value");
			bNoOneFileProcessedYet = false;
                        bNoPreviousHistory = false;
                        break;

                case KEY_OUTPUT:

			if(*pstr == '+')
                        {
				Key[KEY_OUTPUT].value = 1;
				pstr++;
			}

			for(pstr1 = outname, k = _MAX_PATH; isNotBreakChar(*pstr) && k ;*pstr1++ = *pstr++, k--);
			*pstr1 = 0;

                        break;

                case KEY_TIMESHIFT:

			k = INT_MIN;

                        if( isNotTerminateChar(*pstr) && (strncasecmp(pstr, "AUTO", 4) || isNotBreakChar(pstr[4])) ) 
			{
				if( isdigit(*pstr) || ((*pstr == '-' || *pstr == '+') && isdigit(pstr[1])) ) k = atoi(pstr);

				if(k > 23 || k < -23) ProgExit("Invalid 'TimeShift' value: %s", pstr, -1);
			}

                        if(ParseSection == PARSE_LINE_KEY) pLineItem->TimeShift = k;
                        else Key[KEY_TIMESHIFT].value = k;

                        break;

                case KEY_DATE:

                        TimeStamp = GetDateTimestamp(pstr);
                        break;

                case KEY_MIDDLINE:

			if(isYesOrEmpty(pstr)) Key[KEY_MIDDLINE].value = 1;
			else if(!strncasecmp(pstr, "GROUP", 5)) Key[KEY_MIDDLINE].value = 2;

                        break;

                case KEY_KEEPALL:

                        Key[KEY_KEEPALL].value = isYesOrEmpty(pstr);
                        break;

                case KEY_GROUP:

                        Key[KEY_GROUP].value = isYesOrEmpty(pstr);
                        break;

                case KEY_NODRAWEMPTY:
                case KEY_NODRAWZERO:

                        Key[KEY_NODRAWEMPTY].value = isYesOrEmpty(pstr);
                        break;

                case KEY_ADDR:

			pNodeItem = ReadNodeItem(pstr, Key[KEY_WIDESCREEN].value);
			if(pNodeItem) InsertNodeItemList(pNodeItem);
			else fprintf(stderr, g_InvalidAddr, AddrStringWithoutComment(pstr));
                        break;

                case KEY_BUSYHIST:			// KEY_HISTOGRAMMASK == KEY_BUSYHIST

			k = 0;

			if(!isNo(pstr))
			{
				if(isYesOrEmpty(pstr)) k = H_ALL;
                                else k = GetHistogramMask(pstr);
			}

			if(ParseSection == PARSE_LINE_KEY) pLineItem->HistogramMask = k;
			else Key[KEY_HISTOGRAMMASK].value = k;

                        break;

                case KEY_SUPPORTNEWFORMAT:

			fprintf(stderr, "Configuration file: deprecated parameter 'SupportNewFormat' in line %u.\nIt will be ignored. All formats are supported by default.\n\n", j);
                        break;

                case KEY_SHOWVALUE:

			if(!strncasecmp(pstr, "TIME", 4)) Key[KEY_SHOWVALUE].value = SHOW_TIME;
			else if(!strncasecmp(pstr, "CPS", 3)) Key[KEY_SHOWVALUE].value = SHOW_CPS;

                        break;

                case KEY_COMMON:

                        ParseSection = PARSE_COMMON_KEY;
                        if(bNoPreviousHistory) ConfigError(j, "no binary log defined in previous [LINE] section");
                        break;

                case KEY_LINE:

                        ParseSection = PARSE_LINE_KEY;
                        if(bNoPreviousHistory) ConfigError(j, "no binary log defined in previous [LINE] section");
                        CreateNewListItem();
                        bNoPreviousHistory = true;
                        break;

                case KEY_PROTECTSUMMARY:

                        Key[KEY_PROTECTSUMMARY].value = isYesOrEmpty(pstr);
                        break;

                case KEY_NAME:

                        if(*pstr++ == '"')
                        {
				for(pstr1 = pstr; *pstr1 && *pstr1 != '"'; pstr1++);
				*pstr1 = 0;
				pLineItem->LineNameUtf8Len = utf8_strlen(pstr);
				strcpy(pLineItem->LineName = (char*)MyMalloc(strlen(pstr) + 1), pstr);
                        }
                        break;

                case KEY_CUTHISTORY:			// KEY_CUTSHIFT == KEY_CUTHISTORY

                        if(ParseSection == PARSE_LINE_KEY) pLineItem->CutShift = atoi(pstr);
                        else Key[KEY_CUTSHIFT].value = atoi(pstr);                  	
                        break;

                case KEY_TIME:

                        if(ReadTimeParameter(pstr)) ProgExit(InvalidTime, pstr, -1);
                        break;

                case KEY_LINKSTAT:

			if(*pstr == '+')
                        {
				Key[KEY_LINKSTAT].value = 1;
                        	pstr++;
			}

			for(pstr1 = linkstatname, k = _MAX_PATH; isNotBreakChar(*pstr) && k; *pstr1++ = *pstr++, k--);
			*pstr1 = 0;

                        break;

                case KEY_SESSIONSTAT:

			if(*pstr == '+')
                        {
				Key[KEY_SESSIONSTAT].value = 1;
				pstr++;
			}

			for(pstr1 = sesstatname, k = _MAX_PATH; isNotBreakChar(*pstr) && k; *pstr1++ = *pstr++, k--);
			*pstr1 = 0;

                        break;

                case KEY_BRAKESESSTAT:

			fprintf(stderr, "Configuration file: deprecated parameter 'BrakeSesStat' in line %u.\nIt will be ignored. The Brake! extended sessions are not supported.\n\n", j);
                        break;

                case KEY_ADVANCEDCPS:

                        if(ParseSection == PARSE_LINE_KEY) pLineItem->bAdvancedCPS = !isNo(pstr);
                        else Key[KEY_ADVANCEDCPS].value = !isNo(pstr);
                        break;

                case KEY_SWAPINOUT:

                        if(ParseSection == PARSE_LINE_KEY) pLineItem->bSwapInOut = isYesOrEmpty(pstr);
                        else Key[KEY_SWAPINOUT].value = isYesOrEmpty(pstr);
                        break;

                case KEY_BINKDABORTED:

                        if(ParseSection == PARSE_LINE_KEY) pLineItem->bBinkdAborted = !strncasecmp(pstr, "OUT", 3);
                        else Key[KEY_BINKDABORTED].value = !strncasecmp(pstr, "OUT", 3);
                        break;

                case KEY_WIDESCREEN:

			if(isYesOrEmpty(pstr)) Key[KEY_WIDESCREEN].value = WIDESCREEN_MAX;
			else if(isNo(pstr)) Key[KEY_WIDESCREEN].value = 0;
			     else
			     {
				k = atoi(pstr);

				if(k < 80 || k > WIDESCREEN_MAX + 80 )
				{
					if(k < 80) k = 80;
					else k = WIDESCREEN_MAX + 80;

					fprintf(stderr, "Right margin changed to %d\n", k);
				}
				Key[KEY_WIDESCREEN].value = k - 80;
			     }
			break;

		case  KEY_DECIMALUNITS:

                        Key[KEY_DECIMALUNITS].value = isYesOrEmpty(pstr);
                        break;

                default:
			break;
                }

		Key[i].parse |= ParseSection;	// section in which the key was parsed
            }

            fclose(fl);
	    fl = NULL;

	    if(bNoOneFileProcessedYet) ProgExit("No binary log defined.", NULL, -1);
	    if(bNoPreviousHistory) ProgExit("No binary log defined in last [LINE] section.", NULL, -1);

	}
	else
	{
	    fprintf(stderr, g_ConfigNotFound, ctlname);
	    if(bNoOneFileProcessedYet) ProgExit(NULL, NULL, -1);
	    fputs(" Default parameter values and command line options will be used.\n\n", stderr);
	}

	MyFree((void**) &ctlname);

	for(pNodeItem = pNodeItemFirst; pNodeItem && (pNodeItem->TypeMask & N_SKIP); pNodeItem = pNodeItem->Next);	// find non-skip address
	if(!pNodeItem) InsertNodeItemList(ReadNodeItem(NULL, 0));	// insert 'Addr *:*/*.*' if no one non-skip address defined

        for(pLineItem = pLineItemFirst; pLineItem; pLineItem = pLineItem->Next)
        {
                if(pLineItem->TimeShift   == INT_MAX)   pLineItem->TimeShift   = Key[KEY_TIMESHIFT    ].value;
                if(pLineItem->CutShift    == UINT_MAX)  pLineItem->CutShift    = Key[KEY_CUTSHIFT     ].value;

		if(pLineItem->HistogramMask == 0xFF)  pLineItem->HistogramMask = Key[KEY_HISTOGRAMMASK].value;
                if(pLineItem->bAdvancedCPS  == 0xFF)  pLineItem->bAdvancedCPS  = Key[KEY_ADVANCEDCPS  ].value;
                if(pLineItem->bSwapInOut    == 0xFF)  pLineItem->bSwapInOut    = Key[KEY_SWAPINOUT    ].value;
                if(pLineItem->bBinkdAborted == 0xFF)  pLineItem->bBinkdAborted = Key[KEY_BINKDABORTED ].value;
        }

        if(Key[KEY_SHOWVALUE].value == SHOW_TIME)
        {
		PrintHeaderFmt[10] = 'M';
                PrintHeaderFmt[11] = 'i';
                PrintHeaderFmt[12] = 'n';
                PrintHeaderFmt[13] = 's';
        }
        if(Key[KEY_SHOWVALUE].value == SHOW_CPS)
        {
                PrintHeaderFmt[10] = ' ';
                PrintHeaderFmt[11] = 'C';
                PrintHeaderFmt[12] = 'P';
                PrintHeaderFmt[13] = 'S';
        }

	unsigned int HoursOfStatistics;

        if(FirstHourOfStatistics < LastHourOfStatistics) HoursOfStatistics = LastHourOfStatistics - FirstHourOfStatistics;
        else HoursOfStatistics = 24 + LastHourOfStatistics - FirstHourOfStatistics;

        for(TplNum = 0; TplNum < TEMPLATES-1; TplNum++) if(HoursOfStatistics <= Tpl[TplNum].Hours) break;

        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next) PrepareGraphic(pNodeItem);

        for(i = 0, j = 0; i < INTERVALS_ARRAY_SIZE; i++, j += Tpl[TplNum].Divisor) BusyPattern[i] = j;
        BusyPattern[i] = j;

	if(!TimeStamp) TimeStamp = GetDateTimestamp(NULL);

	// TimeStamp contains timestamp of statistics date (at 0:00:00): 'Date' from config or timestamp of beginning of current date
        StartStatisticsTimestamp = TimeStamp + ((TimeParameterStart.hrs*60 + TimeParameterStart.min))*60 + TimeParameterStart.sec;
        StopStatisticsTimestamp = TimeStamp + ((TimeParameterStop.hrs*60 + TimeParameterStop.min))*60 + TimeParameterStop.sec;

        if(FirstHourOfStatistics >= LastHourOfStatistics) StartStatisticsTimestamp -= 86400;

#ifdef DEBUG
	PrintParameters();
	PrintNodeItemList();
#endif

// ==== Binary logs processing ======================================================================================

	unsigned int LinesCounter = 0;

	bNoOneFileProcessedYet = true;

        for(pLineItem = pLineItemFirst; pLineItem; pLineItem = pLineItem->Next)
        {
            int fileOutHandle = -1;
#ifdef _WIN32
            int fileInHandle = open(pLineItem->FileName, O_RDONLY | O_BINARY);
#else
            int fileInHandle = open(pLineItem->FileName, O_RDONLY);
#endif
            if(fileInHandle == -1)
	    {
		fprintf(stderr, g_CantOpen, pLineItem->FileName);
		continue;
	    }

	    unsigned int BinkPlusDirection = 0;

	    CurrentMailer = DetermineMailerType(fileInHandle, strbuff);

	    switch(CurrentMailer)
	    {
		case M_TMAILOLD:
			// nothing to do if T-Mail old (or Binkd)
			break;

		case M_TMAIL:
		case M_THIST1:
		case M_THIST2:
		case M_THIST3:

			if(pLineItem->Mailer & M_BINKDMASK) CurrentMailer |= M_BINKDMASK;
			pLineItem->Mailer = CurrentMailer;
			break;

		case M_THISTUNKNOWN:

                       	close(fileInHandle);
			fprintf(stderr, "File %s has unsupported version %u of T-Hist format; we skip this file\n", pLineItem->FileName, (uint8_t)strbuff[4]);
			continue;

		case M_BINKPLUS:

			if(!pLineItem->pBinkPlusChar)
			{
                       		close(fileInHandle);
				fprintf(stderr, "Maybe file %s has a Bink/+ format, but it has wrong file extension; we skip this file\n", pLineItem->FileName);
				continue;
			}

			BinkPlusDirection = ( *(pLineItem->pBinkPlusChar) == 'I' || *(pLineItem->pBinkPlusChar) == 'i' ? SES_IN : SES_OUT);
                        bBinkPlusFirstFile = true;
			pLineItem->Mailer = M_BINKPLUS;

			break;

		case M_FD:

			if(!pLineItem->pBinkPlusChar)
			{
                       		close(fileInHandle);
				fprintf(stderr, "Maybe file %s has a FrontDoor format, but it has wrong file extension; we skip this file\n", pLineItem->FileName);
				continue;
			}
/*
			The first record is not a valid history entry. It contains the date/time when the file was last packed
			or when it was created if it has never been packed.
*/
			if(read(fileInHandle, strbuff, sizeof(struct FDSessionInfo)) != sizeof(struct FDSessionInfo))
			{
				close(fileInHandle);
				fprintf(stderr, g_ReadError, pLineItem->FileName);
				continue;
			}

			BinkPlusDirection = (*(pLineItem->pBinkPlusChar) == 'I' || *(pLineItem->pBinkPlusChar) == 'i' ? SES_IN : SES_OUT);
			bBinkPlusFirstFile = true;
			pLineItem->Mailer = CurrentMailer;

			break;

		case M_BTXE:
		case M_BRAKE:
		case M_KITTEN:

			pLineItem->Mailer = CurrentMailer;
			break;

		case 0:
			close(fileInHandle);
			fprintf(stderr, g_ReadError, pLineItem->FileName);
			continue;

		case M_UNKNOWN:
		default:

                       	close(fileInHandle);
			fprintf(stderr, "File %s has an unknown format; we skip this file\n", pLineItem->FileName);
			continue;
	    }

	    CurrentMailer = pLineItem->Mailer;

	    if( !isMailerMarkProtectedSessions(CurrentMailer) ) bAllowCountProtected = false;
	    if( !isMailerMarkListedSessions(CurrentMailer)    ) bAllowCountListed    = false;

            if(pLineItem->CutShift && isMailerAllowLogTruncate(CurrentMailer))
            {
		if(!cutfilename) cutfilename = (char*)MyMalloc(_MAX_PATH);

		strcpy(cutfilename, pLineItem->FileName);
		sprintf(cutfilename + strlen(cutfilename), ".%u", (unsigned int)time(NULL));
#ifdef _WIN32
                fileOutHandle = open(cutfilename, O_CREAT | O_EXCL | O_WRONLY | O_BINARY, 0644);
#else
                fileOutHandle = open(cutfilename, O_CREAT | O_EXCL | O_WRONLY, 0644);
#endif
		if(fileOutHandle != -1)
		{
			fWriteSignature(fileOutHandle, CurrentMailer);

                	CutTimestamp = GetDateTimestamp(NULL) - 86400 * (pLineItem->CutShift - 1);
			CutRecordsCounter = 0;
		}
		else
		{
			fprintf(stderr, "Unable to create temporary file for truncation of %s\nTruncation will not be performed.\n", pLineItem->FileName);
			pLineItem->CutShift = 0;
		}
            }

            LinesCounter++;

	    if(bNoOneFileProcessedYet)
	    {
	        PrepareFileName(sesstatname, strbuff, StopStatisticsTimestamp);
	        MyFree((void**) &sesstatname);

	        if(!(fs = fopen(strbuff, (Key[KEY_SESSIONSTAT].value ? "at" : "wt")))) ProgExit(g_CantOpen, strbuff, -1);

		fprintf(fs,"\n               %s┐\n"
			     "               %sSession  Statistics%s"
	                     "               %s┘\n\n",
			UpBan, LeftBan, RightBan, DownBan);

	        PrintStatisticsDateAndTime(fs);

		bNoOneFileProcessedYet = false;
	    }

            i = 0;
            if(pLineItem->LineNameUtf8Len) i = pLineItem->LineNameUtf8Len;
            else if(pLineItemFirst->Next) i = 6;

            if(i > 0 && i < 79) for(i = (80 - i)/2; i; i--) fputc(' ', fs);

            if(pLineItem->LineNameUtf8Len) fprintf(fs, "%s\n\n", pLineItem->LineName);
            else if(pLineItemFirst->Next) fprintf(fs, "Line %u\n\n", LinesCounter);

	    if(isMailerMarkListedSessions(CurrentMailer))
	    {
		fprintf(fs,
"╔══════════╤═════╤═════╤═════════════════╤═════════╤═════════════════╤════════╗\n"
"║ Session  │ Dir │ PLA │     Address     │  Time   │     Traffic     │   CPS  ║\n"
"║  start   │     │     │                 │ Online  │  Rcvd     Sent  │ bytes/s║\n"
"╠══════════╪═════╪═════╪═════════════════╪═════════╪════════╤════════╪════════╣\n");
	    }
	    else
	    {
		fprintf(fs,
"╔════════════╤═════╤════════════════════╤══════════╤═════════════════╤════════╗\n"
"║  Session   │ Dir │      Address       │   Time   │     Traffic     │   CPS  ║\n"
"║   start    │     │%s             %s│  Online  │  Rcvd     Sent  │ bytes/s║\n"
"╠════════════╪═════╪%s══════════════════%s╪══════════╪════════╤════════╪════════╣\n",
		isMailerMarkProtectedSessions(CurrentMailer) ? "pwd" : "   ",
		isMailerMarkAbortedSessions(CurrentMailer)   ? "abrt" : "    ",
		isMailerMarkProtectedSessions(CurrentMailer) ? UTF8_Delimeter : "═",
		isMailerMarkAbortedSessions(CurrentMailer)   ? UTF8_Delimeter : "═");
	    }

Loop:

            while(fReadRecord(fileInHandle, &Record, CurrentMailer))
            {
		unsigned int bSessionShorterThan1sec = 0;

               	if(!Record.SessionTime)			// for sessions shorter than 1 sec
		{
			Record.SessionTime = 1;
			bSessionShorterThan1sec = 1;
		}

		TimeStamp = Record.SessionStart;

		if(pLineItem->TimeShift)
		{
			if(pLineItem->TimeShift == INT_MIN) TimeStamp += GetUTCoffset(TimeStamp);
			else TimeStamp += ((long)pLineItem->TimeShift) * 3600;
		}

                if((TimeStamp >= StartStatisticsTimestamp && TimeStamp < StopStatisticsTimestamp) ||
                   (TimeStamp <  StartStatisticsTimestamp && (time_t)(TimeStamp + Record.SessionTime) > StartStatisticsTimestamp))
                {
			if(TimeStamp >= StartStatisticsTimestamp)
                        {
				SessionStartOffset = TimeStamp - StartStatisticsTimestamp;
                        	SessionStopOffset = SessionStartOffset + Record.SessionTime;
			}
                        else
                        {
				SessionStartOffset = 0;
                        	SessionStopOffset = Record.SessionTime - (StartStatisticsTimestamp - TimeStamp);
			}

			// adjust session start and stop offsets if statistics start not from XX:00:00
			if(TimeParameterStart.min || TimeParameterStart.sec)
			{
				j = TimeParameterStart.min*60 + TimeParameterStart.sec;
                        	SessionStartOffset += j;
                        	SessionStopOffset += j;
			}

			uint16_t CurrentSessionType = Record.SessionType | BinkPlusDirection;

			if(pLineItem->bSwapInOut && !((CurrentSessionType & SES_IN) && (CurrentSessionType & SES_OUT))) CurrentSessionType ^= SES_OUT | SES_IN;

                        if((pLineItem->Mailer == M_TMAILOLD) && (CurrentSessionType & SES_IN) && (CurrentSessionType & SES_OUT))
                        {
				CurrentSessionType &= ~SES_OK;
				CurrentSessionType ^= (pLineItem->bBinkdAborted ? SES_IN : SES_OUT);
			}

                        if(isMailerBinkd(pLineItem->Mailer))
                        {
				if((CurrentSessionType & SES_IN) && (CurrentSessionType & SES_OUT))
				{
					CurrentSessionType &= ~SES_OK;
					CurrentSessionType ^= (pLineItem->LinesIn && !(pLineItem->LinesOut && pLineItem->bBinkdAborted) ? SES_OUT : SES_IN);
				}
                                else
                                {
					if(pLineItem->Mailer == M_BINKDOLD) CurrentSessionType |= SES_OK;

					if( !pLineItem->LinesIn && (CurrentSessionType & SES_IN) )
                                        {
						CurrentSessionType ^= SES_IN;
						CurrentSessionType |= SES_OUT;
					}

					if( !pLineItem->LinesOut && (CurrentSessionType & SES_OUT) )
					{
						CurrentSessionType ^= SES_OUT;
                                                CurrentSessionType |= SES_IN;
					}
				}
			}

			if(isAddrZero(&Record.Addr)) CurrentSessionType &= ~(SES_LISTED | SES_PROT | SES_OK);

			Record.SessionType = CurrentSessionType;

                        unsigned int bMatchedNotInGroup = 0, bMatched = 0;

                        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
			{
			    if((pNodeItem->TypeMask & N_TEXTBAD) && (CurrentSessionType & SES_OK) && Key[KEY_WIDESCREEN].value && !AddrCmp(&Record.Addr, &pNodeItem->Addr))
			    {
				pstr = Record.pText;
#ifdef DEBUG
				PrintRecordInfo("Change text", Record.SessionStart);
				fprintf(stderr, "%s\n\n", pstr);
#endif
				MyFree((void**) &pNodeItem->SystemName);
				pNodeItem->SystemName = (char*)MyMalloc(strlen(pstr) + 1);
				strcpy(pNodeItem->SystemName, pstr);
				pNodeItem->TypeMask &= ~N_TEXTBAD;
			    }

			    if(isAddrBelongsToGroupOrEqual(&Record.Addr, &pNodeItem->Addr))
                            {
				if(pNodeItem->TypeMask & N_GROUP)
				{
					uint16_t GroupBitMask = pNodeItem->TypeMask & N_PREDEFINED_GROUP_MASK;

                                	if(pNodeItem->TypeMask & N_SKIP)
					{
				    		if(GroupBitMask == N_GROUP) break;	// no-predefined group

				    		if(GroupBitMask == N_ALL_NORMAL_GROUP)
						{
							if(CurrentSessionType & SES_OK) break;
							else continue;
						}

				    		if(GroupBitMask == N_ALL_FAILED_GROUP)
						{
							if(!(CurrentSessionType & SES_OK)) break;
							else continue;
						}

						if(GroupBitMask == N_ALL_PROTECTED_GROUP)
						{
                                                	if( isMailerMarkProtectedSessions(CurrentMailer) && (CurrentSessionType & SES_PROT) ) break;
							else continue;
						}

						if(GroupBitMask == N_ALL_UNPROTECTED_GROUP)
						{
                                                	if( isMailerMarkProtectedSessions(CurrentMailer) && !(CurrentSessionType & SES_PROT) ) break;
							else continue;
						}

						if(GroupBitMask == N_ALL_LISTED_GROUP)
						{
                                                	if( isMailerMarkListedSessions(CurrentMailer) && (CurrentSessionType & SES_LISTED) ) break;
							else continue;
						}

						if(GroupBitMask == N_ALL_UNLISTED_GROUP)
						{
                                                	if( isMailerMarkListedSessions(CurrentMailer) && !(CurrentSessionType & SES_LISTED) ) break;
							else continue;
						}
					}
					else
					{
			        		if( (GroupBitMask == N_ALL_NORMAL_GROUP) && !(CurrentSessionType & SES_OK) ) continue;

						if( (GroupBitMask == N_ALL_FAILED_GROUP) &&  (CurrentSessionType & SES_OK) ) continue;

						if(GroupBitMask == N_ALL_PROTECTED_GROUP)
						{
                                                	if( !isMailerMarkProtectedSessions(CurrentMailer) || !(CurrentSessionType & SES_PROT) ) continue;
						}

						if(GroupBitMask == N_ALL_UNPROTECTED_GROUP)
						{
                                                	if( !isMailerMarkProtectedSessions(CurrentMailer) || (CurrentSessionType & SES_PROT) ) continue;
						}

						if(GroupBitMask == N_ALL_LISTED_GROUP)
						{
                                                	if( !isMailerMarkListedSessions(CurrentMailer) || !(CurrentSessionType & SES_LISTED) ) continue;
						}

						if(GroupBitMask == N_ALL_UNLISTED_GROUP)
						{
                                                	if( !isMailerMarkListedSessions(CurrentMailer) || (CurrentSessionType & SES_LISTED) ) continue;
						}
					}
				}
				else
				{
                                	if(pNodeItem->TypeMask & N_SKIP)
					{
				    		if( !(pNodeItem->TypeMask & N_FAILED) || !(CurrentSessionType & SES_OK) )  break;
					}
					else
					{
						if(  (pNodeItem->TypeMask & N_FAILED) && (CurrentSessionType & SES_OK) )  continue;
					}

                                	if(bMatchedNotInGroup) continue;
				}

                                pNodeItem->TypeMask |= N_USED;

                                if(pLineItem->bAdvancedCPS) pNodeItem->TypeMask |= N_ADVCPS;

                                if(!bMatched)		// first matching
                                {
					if( !Key[KEY_NODRAWEMPTY].value || Record.BytesRcv || Record.BytesSnt)
					    for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
                                            {       
						j = EvalSecondsOnInterval(BusyPattern[i], BusyPattern[i+1]);
                                                pLineItem->BusyArray[i] += j;

                                                if(CurrentSessionType & SES_IN) pLineItem->InArray[i] += j;
                                                if(CurrentSessionType & SES_OUT) pLineItem->OutArray[i] += j;

                                                if(CurrentSessionType & SES_PROT)
                                                {
                                                        pLineItem->ProtectArray[i] += j;
                                                        if(CurrentSessionType & SES_IN) pLineItem->InProtArray[i] += j;
                                                        if(CurrentSessionType & SES_OUT) pLineItem->OutProtArray[i] += j;
                                                }
                                                else
                                                {
                                                        pLineItem->UnProtectArray[i] += j;
                                                        if(CurrentSessionType & SES_IN) pLineItem->InUnProtArray[i] += j;
                                                        if(CurrentSessionType & SES_OUT) pLineItem->OutUnProtArray[i] += j;
                                                }
                                            }

                                        bMatched = 1;
                                }

                                pNodeItem->SessionTime += Record.SessionTime;
                                pNodeItem->Sessions++;

                                if(Record.BytesRcv || Record.BytesSnt)
				{
					pNodeItem->TransferTime += Record.SessionTime;
					if(bSessionShorterThan1sec) pNodeItem->SesTransferShort++;

                                	if(Record.BytesRcv) pNodeItem->BytesRcv += Record.BytesRcv;
                                	if(Record.BytesSnt) pNodeItem->BytesSnt += Record.BytesSnt;
				}
                                else pNodeItem->SesEmpty++;

                                if(CurrentSessionType & SES_IN)
                                {
                                        pNodeItem->SesInTime += Record.SessionTime;
                                        pNodeItem->SesIn++;
                                }

                                if(CurrentSessionType & SES_OUT)
                                {
                                        pNodeItem->SesOutTime += Record.SessionTime;
                                        pNodeItem->SesOut++;
                                }

                                if( !Key[KEY_NODRAWEMPTY].value || Record.BytesRcv || Record.BytesSnt )
                                {
                                	unsigned int dvs = Tpl[TplNum].Divisor;
	                                unsigned int hlf = Tpl[TplNum].Half;

	                                unsigned int StartIndex = SessionStartOffset / dvs;
	                                unsigned int StopIndex = SessionStopOffset / dvs;

	                                if(StartIndex != StopIndex)
	                                {
						unsigned int d0 = dvs*(StartIndex + 1) - SessionStartOffset;
        	                                unsigned int d1 = SessionStopOffset - dvs*StopIndex;
                	                        i = d0 < hlf;
                        	                j = d1 < hlf;
                                	        k = (d0+d1) < hlf;
	                                        if(i && !j) StartIndex++;
        	                                if(!i && j) StopIndex--;
                	                        if(i && j)
                        	                {
							if(StopIndex - StartIndex == 1 || !k)
                                	                {
								if(d0 < d1) StartIndex++;
                                        	                else StopIndex--;
	                                                }
        	                                        else
                	                                {
								StartIndex++;
                        	                                StopIndex--;
                                	                }
                                        	}
	                                }

	                                if(StopIndex > INTERVALS_ARRAY_SIZE-1) StopIndex = INTERVALS_ARRAY_SIZE - 1;

        	                        for(i = StartIndex; i <= StopIndex; i++)
                	                {
						j = (i + 1) >> 1;

                        	                if(pNodeItem->Graphic[j] != ASCII_FullBlock)
                                	        {
							if(i & 1)
                                        	        {
								if(pNodeItem->Graphic[j] == ASCII_RightBlock) pNodeItem->Graphic[j] = ASCII_FullBlock;
                                                	        else pNodeItem->Graphic[j] = ASCII_LeftBlock;
	                                                }
        	                                        else
                	                                {
								if(pNodeItem->Graphic[j] == ASCII_LeftBlock) pNodeItem->Graphic[j] = ASCII_FullBlock;
                        	                                else pNodeItem->Graphic[j] = ASCII_RightBlock;
                                	                }
	                                        }
        	                        }
                                }

				if(Key[KEY_WIDESCREEN].value && !isAddrZero(&Record.Addr))
				{
					if(*Record.pText)
					{
						if( !(pNodeItem->TypeMask & N_GROUP) && !(pNodeItem->SystemName) )
						{
							pstr = Record.pText;
							pNodeItem->SystemName = (char*)MyMalloc(strlen(pstr) + 1);
							strcpy(pNodeItem->SystemName, pstr);
							if( !(CurrentSessionType & SES_OK) ) pNodeItem->TypeMask |= N_TEXTBAD;
						}
					}
					else if( (CurrentSessionType & SES_OK) && (pNodeItem->SystemName) && !(pNodeItem->TypeMask & N_TEXTBAD) ) Record.pText = pNodeItem->SystemName;
				}

                                if(pNodeItem->TypeMask & N_GROUP)
                                {       
					if(bMatchedNotInGroup) continue;

					pNodeItem->TypeMask |= N_EXPANDED;

                                        while((pNodeItemAux = pNodeItem->Next) && !(pNodeItemAux->TypeMask & N_GROUP)
						&& (k = AddrCmp(&pNodeItemAux->Addr, &Record.Addr)) < 0
                                        ) pNodeItem = pNodeItemAux;

                                        if(!pNodeItemAux || (pNodeItemAux->TypeMask & N_GROUP) || k)
                                        {       
						pNodeItemAux = (struct NodeItem*)MyMalloc(sizeof(struct NodeItem));
                                                pNodeItemAux->Addr = Record.Addr;

                                                PrepareGraphic(pNodeItemAux);

                                                pNodeItemAux->Next = pNodeItem->Next;
                                                pNodeItem->Next = pNodeItemAux;

						if(pNodeItem->TypeMask & N_FAILED) pNodeItemAux->TypeMask |= N_FAILED;
                                        }
                                }
                                else
                                {
					pLineItem->TotSessions++;
					pLineItem->TotSesTime += Record.SessionTime;

                                        if(Record.BytesRcv || Record.BytesSnt)
					{
						pLineItem->TotTransferTime += Record.SessionTime;
						if(bSessionShorterThan1sec) pLineItem->TotSesTransferShort++;

						pLineItem->TotBytesRcv += Record.BytesRcv;
	                                        pLineItem->TotBytesSnt += Record.BytesSnt;
					}
					else pLineItem->TotSesEmpty++;

                                        if(CurrentSessionType & SES_IN)
                                        {
						pLineItem->TotSesIn++;
                                                pLineItem->TotSesInTime += Record.SessionTime;
                                                if(CurrentSessionType & SES_OK) pLineItem->TotSesInOk++;
                                        }

                                        if(CurrentSessionType & SES_OUT)
                                        {
						pLineItem->TotSesOut++;
                                                pLineItem->TotSesOutTime += Record.SessionTime;
                                                if(CurrentSessionType & SES_OK) pLineItem->TotSesOutOk++;
                                        }

                                        if(CurrentSessionType & SES_OK) pLineItem->TotSesOk++;

                                        if(CurrentSessionType & SES_PROT)
                                        {
						bProtectedPresent = true;
                                                pNodeItem->TypeMask |= N_PROTECTED;
                                                pLineItem->TotProtSes++;
                                                pLineItem->TotBytesProtRcv += Record.BytesRcv;
                                                pLineItem->TotBytesProtSnt += Record.BytesSnt;
                                                pLineItem->TotProtSesTime += Record.SessionTime;

                                                if(CurrentSessionType & SES_IN)
                                                {
							pLineItem->TotProtSesIn++;
                                                        pLineItem->TotProtSesInTime += Record.SessionTime;
                                                }

                                                if(CurrentSessionType & SES_OUT)
                                                {
							pLineItem->TotProtSesOut++;
                                                        pLineItem->TotProtSesOutTime += Record.SessionTime;
                                                }

                                                if(CurrentSessionType & SES_OK) pLineItem->TotProtSesOk++;
                                        }

                                        if(CurrentSessionType & SES_LISTED)
					{
						bListedPresent = true;
						pNodeItem->TypeMask |= N_LISTED;
					}

					bMatchedNotInGroup = 1;
                                }
                            }
			}

                        if(bMatched)
                        {
				safe_gmtime(&TimeStamp, &TM);

				const char* Direction = "   ";

	                        if(CurrentSessionType & SES_IN) Direction = "In ";
	                        else if(CurrentSessionType & SES_OUT) Direction = "Out";

	    			if(isMailerMarkListedSessions(CurrentMailer))
	    			{
					fprintf(fs, "║ %02d:%02d:%02d │ %s │ %c%c%c │",	TM.tm_hour, TM.tm_min, TM.tm_sec, Direction,
									CurrentSessionType & SES_PROT   ? 'P' : ' ',
									CurrentSessionType & SES_LISTED ? 'L' : ' ',
									!(CurrentSessionType & SES_OK)  ? 'A' : ' ');

					pstr = strbuff;
					if(sPrintAddr(&Record.Addr, 0, strbuff, 16) > 17) pstr = sSkipAddrZone(strbuff, 16);
					if(strlen(pstr) == 16) fputc(' ', fs);
					fputs(pstr, fs);

					sPrintTimePeriod(strbuff, Record.SessionTime, 8);
				}
				else
				{
					fprintf(fs, "║  %02d:%02d:%02d  │ %s │", TM.tm_hour, TM.tm_min, TM.tm_sec, Direction);

					switch(i = sPrintAddr(&Record.Addr, 0, strbuff, 16))
					{
					case 16:
					case 17:
					case 18:
						fputs( (CurrentSessionType & SES_PROT) && isMailerMarkProtectedSessions(CurrentMailer) ? "√" : " ", fs);
						while(i++ < 18) fputc(' ', fs);
						fputs(strbuff, fs);
						fputc( !(CurrentSessionType & SES_OK)  && isMailerMarkAbortedSessions(CurrentMailer)   ? 'A' : ' ', fs);
						break;

					case 19:
						if((CurrentSessionType & SES_OK) || !isMailerMarkAbortedSessions(CurrentMailer))
						{
							fputs( (CurrentSessionType & SES_PROT) && isMailerMarkProtectedSessions(CurrentMailer) ? "√" : " ", fs);
							fputs(strbuff, fs);
						}
						else if( !(CurrentSessionType & SES_PROT) || !isMailerMarkProtectedSessions(CurrentMailer) )
						     {
							fputs(strbuff, fs);
							fputc('A', fs);
						     }
						     else
						     {
							fputc('P', fs);
							if(strlen(pstr = sSkipAddrZone(strbuff, 16)) == 16) fputc(' ', fs);
							fputs(pstr, fs);
							fputc('A', fs);
						     }
						break;

					case 20:
						if(     ((CurrentSessionType & SES_OK)   || !isMailerMarkAbortedSessions(CurrentMailer))
						    && (!(CurrentSessionType & SES_PROT) || !isMailerMarkProtectedSessions(CurrentMailer))   ) fputs(strbuff, fs);
						else
						{
							fputs( (CurrentSessionType & SES_PROT) && isMailerMarkProtectedSessions(CurrentMailer) ? "√" : " ", fs);
							if(strlen(pstr = sSkipAddrZone(strbuff, 16)) == 16) fputc(' ', fs);
							fputs(pstr, fs);
							fputc( !(CurrentSessionType & SES_OK)  && isMailerMarkAbortedSessions(CurrentMailer)   ? 'A' : ' ', fs);
						}
						break;

					default:
						fputs( (CurrentSessionType & SES_PROT) && isMailerMarkProtectedSessions(CurrentMailer) ? "√" : " ", fs);
						if(strlen(pstr = sSkipAddrZone(strbuff, 16)) == 16) fputc(' ', fs);
						fputs(pstr, fs);
						fputc( !(CurrentSessionType & SES_OK)  && isMailerMarkAbortedSessions(CurrentMailer)   ? 'A' : ' ', fs);
						break;
					}

					sPrintTimePeriod(strbuff, Record.SessionTime, 9);
				}

				fprintf(fs, "│%s │ %s │ %s │ %s ║",
						strbuff,
        	                        	Int64toStr(Record.BytesRcv, true, true, strbuff + 20),
                	                	Int64toStr(Record.BytesSnt, true, true, strbuff + 40),
                        	        	Int64toStr((Record.SessionTime ? (Record.BytesRcv + Record.BytesSnt) / Record.SessionTime 
									: Record.BytesRcv + Record.BytesSnt ), false, true, strbuff + 60));

				if(Key[KEY_WIDESCREEN].value && *Record.pText) fprintf(fs, " %s", utf8_strncpy(strbuff, Record.pText, Key[KEY_WIDESCREEN].value));

				fputc('\n', fs);
                        }
                }

                if(pLineItem->CutShift && fileOutHandle != -1)
                {
                        if(TimeStamp >= CutTimestamp) fWriteRecord(fileOutHandle, &Record, CurrentMailer, CurrentMailer);
			else CutRecordsCounter++;
                }
            }

            close(fileInHandle); fileInHandle = -1;

            if(BinkPlusDirection && bBinkPlusFirstFile)
            {
		bBinkPlusFirstFile = false;

                switch( *(pLineItem->pBinkPlusChar) )
		{
		    case 'I': *(pLineItem->pBinkPlusChar) = 'O'; break;
		    case 'i': *(pLineItem->pBinkPlusChar) = 'o'; break;
		    case 'O': *(pLineItem->pBinkPlusChar) = 'I'; break;
		    case 'o': *(pLineItem->pBinkPlusChar) = 'i'; break;
		}

                BinkPlusDirection ^= (SES_OUT | SES_IN);

#ifdef _WIN32
       		fileInHandle = open(pLineItem->FileName, O_RDONLY | O_BINARY);
#else
       		fileInHandle = open(pLineItem->FileName, O_RDONLY);
#endif
                if(fileInHandle == -1) fprintf(stderr, "%s sessions log processed but %s sessions log (%s) not found; skip it\n",
							BinkPlusDirection & SES_IN ? "Outgoing" : "Incoming", 
							BinkPlusDirection & SES_IN ? "incoming" : "outgoing",
							pLineItem->FileName);
                else
		{
                        if(CurrentMailer == M_FD)
			{
				/* The first record is not a valid history entry. It contains the date/time when the file was last packed
				or when it was created if it has never been packed. */
				if(read(fileInHandle, strbuff, sizeof(struct FDSessionInfo)) != sizeof(struct FDSessionInfo))
				{
					close(fileInHandle);
					fprintf(stderr, g_ReadError, pLineItem->FileName);
					continue;
				}
			}

			goto Loop;
		}
            }

            if(pLineItem->CutShift && (fileOutHandle != -1) && isMailerAllowLogTruncate(CurrentMailer))
            {
		close(fileOutHandle);

		if(CutRecordsCounter)
		{
			if(rename(cutfilename, pLineItem->FileName))
			{
				sprintf(strbuff, "Unable to truncate %s", pLineItem->FileName);
				perror(strbuff);
//				remove(cutfilename);
			}
                }
		else remove(cutfilename);
            }

            if(pLineItem->bAdvancedCPS)
            {
		if(pLineItem->TotSesTransferShort) pLineItem->TotTransferTime -= (pLineItem->TotSesTransferShort >> 1);		// -0.5s * TotSesTransferShort
		else if(pLineItem->TotSesEmpty &&
			((pLineItem->TotTransferTime + (pLineItem->TotSesTime * pLineItem->TotSesEmpty) / pLineItem->TotSessions) > pLineItem->TotSesTime) )
		     {
                	j = ((pLineItem->TotSesTime - pLineItem->TotTransferTime) * pLineItem->TotSessions) / pLineItem->TotSesEmpty;
                	if(pLineItem->TotSesTime > j) pLineItem->TotTransferTime = pLineItem->TotSesTime - j;
		     }
            }

	    if(isMailerMarkListedSessions(CurrentMailer))
	    {
            	fputs("╟──────────┴─────┴─────┴─────────────────┼─────────┼────────┼────────┼────────╢\n"
		      "║  Total: ", fs);

		j = sprintf(strbuff, "%u", pLineItem->TotSesIn + pLineItem->TotSesOut);
		while(j < 8) strbuff[j++] = ' ';
		strbuff[j] = 0;
		fputs(strbuff, fs);
	  
		j = sprintf(strbuff, "In: %u", pLineItem->TotSesIn);
		while(j < 11) strbuff[j++] = ' ';
		strbuff[j] = 0;
		fputs(strbuff, fs);

		j = sprintf(strbuff, "Out: %u", pLineItem->TotSesOut);
		while(j < 12) strbuff[j++] = ' ';
		strbuff[j] = 0;
		fputs(strbuff, fs);

		fprintf(fs, "│%s │ %s │ %s │ %s ║\n"
"╚════════════════════════════════════════╧═════════╧════════╧════════╧════════╝\n"
"       P - Password protected      L - Listed      A - Aborted or Failed\n\n",
			sPrintTimePeriod(strbuff, pLineItem->TotSesTime, 8),
                        Int64toStr(pLineItem->TotBytesRcv, false, true, strbuff + 20),
                        Int64toStr(pLineItem->TotBytesSnt, false, true, strbuff + 40),
			Int64toStr(pLineItem->TotTransferTime > 1 ?
					(pLineItem->TotBytesRcv + pLineItem->TotBytesSnt) / pLineItem->TotTransferTime
					: pLineItem->TotBytesRcv + pLineItem->TotBytesSnt, false, true, strbuff + 60));
	    }
	    else
	    {
            	fputs("╟────────────┴─────┴────────────────────┼──────────┼────────┼────────┼────────╢\n"
		      "║  Total: ", fs);

		j = sprintf(strbuff, "%u", pLineItem->TotSesIn + pLineItem->TotSesOut);
		while(j < 7) strbuff[j++] = ' ';
		strbuff[j] = 0;
		fputs(strbuff, fs);
	  
		j = sprintf(strbuff, "In: %u", pLineItem->TotSesIn);
		while(j < 11) strbuff[j++] = ' ';
		strbuff[j] = 0;
		fputs(strbuff, fs);

		j = sprintf(strbuff, "Out: %u", pLineItem->TotSesOut);
		while(j < 12) strbuff[j++] = ' ';
		strbuff[j] = 0;
		fputs(strbuff, fs);

		fprintf(fs, "│%s │ %s │ %s │ %s ║\n"
"╚═══════════════════════════════════════╧══════════╧════════╧════════╧════════╝\n\n",
			sPrintTimePeriod(strbuff, pLineItem->TotSesTime, 9),
                        Int64toStr(pLineItem->TotBytesRcv, false, true, strbuff + 20),
                        Int64toStr(pLineItem->TotBytesSnt, false, true, strbuff + 40),
			Int64toStr(pLineItem->TotTransferTime > 1 ?
					(pLineItem->TotBytesRcv + pLineItem->TotBytesSnt) / pLineItem->TotTransferTime
					: pLineItem->TotBytesRcv + pLineItem->TotBytesSnt, false, true, strbuff + 60));
	    }
        }

	if(bNoOneFileProcessedYet) ProgExit("No one binary log processed. Statistics not created.\n", NULL, -1);

        MyFree((void**) &cutfilename);

	pTotalInfo = (struct TotalInfo*)MyMalloc(sizeof(struct TotalInfo));

        for(pLineItem = pLineItemFirst; pLineItem; pLineItem = pLineItem->Next)
        {
		pTotalInfo->TotBytesRcv       += pLineItem->TotBytesRcv;
                pTotalInfo->TotBytesSnt       += pLineItem->TotBytesSnt;
                pTotalInfo->TotSesTime        += pLineItem->TotSesTime;
                pTotalInfo->TotSesInTime      += pLineItem->TotSesInTime;
                pTotalInfo->TotSesOutTime     += pLineItem->TotSesOutTime;
                pTotalInfo->TotSessions       += pLineItem->TotSessions;
                pTotalInfo->TotSesIn          += pLineItem->TotSesIn;
                pTotalInfo->TotSesOut         += pLineItem->TotSesOut;
//              pTotalInfo->TotTransferTime += pLineItem->TotTransferTime;

                pTotalInfo->TotBytesProtRcv   += pLineItem->TotBytesProtRcv;
                pTotalInfo->TotBytesProtSnt   += pLineItem->TotBytesProtSnt;
                pTotalInfo->TotProtSesTime    += pLineItem->TotProtSesTime;
                pTotalInfo->TotProtSesInTime  += pLineItem->TotProtSesInTime;
                pTotalInfo->TotProtSesOutTime += pLineItem->TotProtSesOutTime;
                pTotalInfo->TotProtSes        += pLineItem->TotProtSes;
                pTotalInfo->TotProtSesIn      += pLineItem->TotProtSesIn;
                pTotalInfo->TotProtSesOut     += pLineItem->TotProtSesOut;
        }

	PrintTotalStatistic(fs);

        strftime(strbuff, BUFF_LEN, "%A, %d %B %Y, %X", &g_StartProgramTM);
        fprintf(fs, " · Session statistics created at %s\n · %s\n", strbuff, FULL_PROG_NAME MY_SIGN);

        fclose(fs); fs=NULL;

// ==== Statistics processing ================================================================================================================================

	for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
        {
		if(pNodeItem->TypeMask & N_GROUP)
		{
			uint16_t GroupBitMask = pNodeItem->TypeMask & N_PREDEFINED_GROUP_MASK;

			if( !bAllowCountProtected && ((GroupBitMask == N_ALL_PROTECTED_GROUP) || (GroupBitMask == N_ALL_UNPROTECTED_GROUP)) )
			{
				sPrintAddr(&pNodeItem->Addr, pNodeItem->TypeMask, strbuff, 0);
				fprintf(stderr, "At least one binary log does not have the ability to mark password protected sessions, therefore, the group '%s' is ignored\n", strbuff);
				pNodeItem->TypeMask |= N_SKIP;
			}

			if( !bAllowCountListed && ((GroupBitMask == N_ALL_LISTED_GROUP) || (GroupBitMask == N_ALL_UNLISTED_GROUP)) )
			{
				sPrintAddr(&pNodeItem->Addr, pNodeItem->TypeMask, strbuff, 0);
				fprintf(stderr, "At least one binary log does not have the ability to mark listed sessions, therefore, the group '%s' is ignored\n", strbuff);
				pNodeItem->TypeMask |= N_SKIP;
			}
		}
	}

#ifdef DEBUG
	  PrintNodeItemList();
#endif

	unsigned int Counter = 0, GroupCounter = 0;

        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
        {       
		if(pNodeItem->TypeMask & N_SKIP) continue;

		if(pNodeItem->TypeMask & N_ADVCPS)
            	{
			if(pNodeItem->SesTransferShort) pNodeItem->TransferTime -= (pNodeItem->SesTransferShort >> 1);
			else if(pNodeItem->SesEmpty &&
				((pNodeItem->TransferTime + (pNodeItem->SessionTime * pNodeItem->SesEmpty) / pNodeItem->Sessions) > pNodeItem->SessionTime))
			     {
		          	j = ((pNodeItem->SessionTime - pNodeItem->TransferTime) * pNodeItem->Sessions) / pNodeItem->SesEmpty;
                		if(pNodeItem->SessionTime > j) pNodeItem->TransferTime = pNodeItem->SessionTime - j;
			     }
		}

                if((pNodeItem->TypeMask & N_USED) || Key[KEY_KEEPALL].value)
                {      
			if(pNodeItem->TypeMask & N_GROUP)
			{
				GroupCounter++;
				if(pNodeItem->SystemName) bGroupCommentPresent = true;
			}
			else
			{
				Counter++;
				if(pNodeItem->SystemName) bSystemNamePresent = true;
			}
                }

		if(Key[KEY_WIDESCREEN].value && isAddrZero(&pNodeItem->Addr) && !pNodeItem->SystemName)
		{
			pstr = "FTN-address is unresolved due to handshake failure";
			pNodeItem->SystemName = (char*)MyMalloc(strlen(pstr) + 1);
			strcpy(pNodeItem->SystemName, pstr);
		}
        }

        if(Counter || (GroupCounter && Key[KEY_GROUP].value))
        {
                PrepareFileName(linkstatname, strbuff, StopStatisticsTimestamp);
                MyFree((void**) &linkstatname);

                if(!(fs = fopen(strbuff, (Key[KEY_LINKSTAT].value ? "at" : "wt")))) ProgExit(g_CantOpen, strbuff, -1);

                fprintf(fs, "\n               %s┐\n"
                              "               %s  Link Statistics  %s"
                              "               %s┘\n\n",
			UpBan, LeftBan, RightBan, DownBan);

                PrintStatisticsDateAndTime(fs);

                PrintLinkHeader(false, bProtectedPresent, bListedPresent);

                PrepareFileName(outname, strbuff, StopStatisticsTimestamp);
                MyFree((void**) &outname);

                if(!(fl = fopen(strbuff, (Key[KEY_OUTPUT].value ? "at" : "wt")))) ProgExit(g_CantOpen, strbuff, -1);

                if(LinesCounter > 1)
                {       
                        fprintf(fl, "\n       %s─────────────────%s┐\n"
                                      "       %sSummary sessions history for %u lines%s"
                                      "       %s─────────────────%s┘\n\n",
				UpBan, (LinesCounter > 9 ? "─" : "" ),
                                LeftBan, LinesCounter, RightBan,
                                DownBan, (LinesCounter > 9 ? "─" : "" ));
                }
                else fprintf(fl, "\n               %s┐\n"
                                   "               %s Sessions  History %s"
                                   "               %s┘\n\n",
                        UpBan, LeftBan, RightBan, DownBan);

                PrintStatisticsDateAndTime(fl);

                if(Counter)
                {
                        PrintHeader(bSystemNamePresent ? 1 : 0);

                        unsigned int bFirstGraphLinePrinted = 0;

                        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
                        {
				if( !(pNodeItem->TypeMask & N_SKIP) && ((pNodeItem->TypeMask & N_USED) || (Key[KEY_KEEPALL].value)) )
                                {
					if(pNodeItem->TypeMask & N_GROUP)
					{
						if( (Key[KEY_MIDDLINE].value == 2) && bFirstGraphLinePrinted && (pNodeItem->TypeMask & N_EXPANDED) )
					  	{
							fprintf(fl, "%s%s", Space15, Tpl[TplNum].GraphMiddle);
							if(Key[KEY_WIDESCREEN].value && bSystemNamePresent) fprintf(fl, "                │");
							fputc('\n', fl);
					  	}
					}
					else
                                  	{
						fputs("║", fs);

						switch(sPrintAddr(&pNodeItem->Addr, 0, strbuff, 15))
						{
						case 15:
							fputs(pNodeItem->TypeMask & N_PROTECTED ? "√ " : "  ", fs);
							fputs(strbuff, fs);
							fputs(pNodeItem->TypeMask & N_LISTED ? "√" : " ", fs);
							break;

						case 16:
							fputs(pNodeItem->TypeMask & N_PROTECTED ? "√" : " ", fs);
							if(pNodeItem->TypeMask & N_LISTED)
							{
								fputs(strbuff, fs);
								fputs("√", fs);
							}
							else
							{
								fputc(' ', fs);
								fputs(strbuff, fs);
                                                        }
							break;

						case 17:
							if( !(pNodeItem->TypeMask & N_LISTED) )
							{
								fputs(pNodeItem->TypeMask & N_PROTECTED ? "√" : " ", fs);
								fputs(strbuff, fs);
							}
							else if( !(pNodeItem->TypeMask & N_PROTECTED) )
							     {
								fputs(strbuff, fs);
								fputs("√", fs);
							     }
							     else
							     {
								fputs("√", fs);
								j = strlen(pstr = sSkipAddrZone(strbuff, 15));
								if(j == 15) fputc(' ', fs);
								fputs(pstr, fs);
								if(j < 17) fputs("√", fs);
							     }
							break;

						case 18:
							if( !(pNodeItem->TypeMask & N_PROTECTED) && !(pNodeItem->TypeMask & N_LISTED) ) fputs(strbuff, fs);
							else
							{
								fputs(pNodeItem->TypeMask & N_PROTECTED ? "√" : " ", fs);
								j = strlen(pstr = sSkipAddrZone(strbuff, 15));
								if(j == 15) fputc(' ', fs);
								fputs(pstr, fs);
								if(j < 17) fputs(pNodeItem->TypeMask & N_LISTED ? "√" : " ", fs);
							}
							break;

						default:
							fputs(pNodeItem->TypeMask & N_PROTECTED ? "√" : " ", fs);
							j = strlen(pstr = sSkipAddrZone(strbuff, 15));
							if(j == 15) fputc(' ', fs);
							fputs(pstr, fs);
							if(j < 17) fputs(pNodeItem->TypeMask & N_LISTED ? "√" : " ", fs);
							break;
						}

						fputs("║", fs);

						PrintLinkTableLine(bSystemNamePresent);

                                        	PrintGraphLine(bSystemNamePresent);

                                        	if(Key[KEY_MIDDLINE].value == 1)
                                        	{
                                                	fprintf(fl, Space15);
                                                	if(--Counter)
							{
								fprintf(fl, "%s", Tpl[TplNum].GraphMiddle);
								if(Key[KEY_WIDESCREEN].value && bSystemNamePresent) fprintf(fl, "                │");
								fputc('\n', fl);
							}
                                        	}

                                        	bFirstGraphLinePrinted = 1;
                                	}
                                }
                        }

                        if(Key[KEY_MIDDLINE].value != 1) fprintf(fl, Space15);

                        PrintTail();
                }

		fprintf(fs, "%s\n\n", LinkBottom);

                if(GroupCounter && Key[KEY_GROUP].value)
                {
                        fprintf(fs, "               %s┐\n"
                        	    "               %s Group  Statistics %s"
				    "               %s┘\n\n",
                        	UpBan, LeftBan, RightBan, DownBan);

                        PrintLinkHeader(true, false, false);

                        fprintf(fl, "                                 Groups History\n\n");

                        PrintHeader(bGroupCommentPresent ? 2 : 0);

                        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
                        {
				if( !(pNodeItem->TypeMask & N_SKIP) && (pNodeItem->TypeMask & N_GROUP)
				  && ( (pNodeItem->TypeMask & N_USED) || Key[KEY_KEEPALL].value )
				)
                                {
					fputs("║", fs);

					pstr = strbuff;
					if( (i = sPrintAddr(&pNodeItem->Addr, pNodeItem->TypeMask, strbuff, 16)) <= 18 ) while(i++ < 18) fputc(' ', fs);
					else
					{
						j = strlen(pstr = sSkipAddrZone(strbuff, 16));
						while(j++ < 18) fputc(' ', fs);
					}

					fputs(pstr, fs);

					fputs("║", fs);

					PrintLinkTableLine(bGroupCommentPresent);

                                        PrintGraphLine(bGroupCommentPresent);

                                        if(Key[KEY_MIDDLINE].value)
                                        {
                                                fprintf(fl, Space15);
                                                if(--GroupCounter)
						{
							fprintf(fl, "%s", Tpl[TplNum].GraphMiddle);
							if(Key[KEY_WIDESCREEN].value && bGroupCommentPresent) fprintf(fl, "                │");
							fputc('\n', fl);
						}
                                        }
                                }
                        }

                        if(!Key[KEY_MIDDLINE].value) fprintf(fl,Space15);

                        PrintTail();

			fprintf(fs, "%s\n\n", LinkBottom);
                }

                FreeNodeItemList();

                for(i = 0; i < H_STRINGS_NUM; i++) HistogramStringArray[i] = (char*)MyMalloc(STRING_LEN * sizeof(char));

                for(pLineItem = pLineItemFirst, Counter = 1; pLineItem; Counter++, pLineItem = pLineItem->Next)
                {
                    CurrentMailer = pLineItem->Mailer;

                    if(pLineItem->HistogramMask & H_TOTAL)
                    {
                        j = 1;
                        for(i = 0; i < INTERVALS_ARRAY_SIZE; i++) if(pLineItem->BusyArray[i]) { j = 0; break; }

                        if(j && (pLineItem->HistogramMask & H_NOEMPTY)) continue;

                        if(isMailerBinkd(CurrentMailer))
			    for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
                            {
			    	if(pLineItem->BusyArray[i]) 
				{
				    if(pLineItem->LinesIn && pLineItem->LinesOut)
					pLineItem->BusyArray[i] = (pLineItem->InArray[i] / pLineItem->LinesIn) + (pLineItem->OutArray[i] / pLineItem->LinesOut);
				    else if(pLineItem->LinesIn) pLineItem->BusyArray[i] = pLineItem->InArray[i] / pLineItem->LinesIn;
					 else if(pLineItem->LinesOut) pLineItem->BusyArray[i] = pLineItem->OutArray[i] / pLineItem->LinesOut;
					      else pLineItem->BusyArray[i] = 1;

				    if( !pLineItem->BusyArray[i] ) pLineItem->BusyArray[i] = 1;
				}
                            }

                        MakeHistogramStrings(pLineItem->BusyArray);

                        PrintHistogramName(LinesCounter == 1 ? 0 : Counter , "Busy");

                        fprintf(fl, "\n           100%%┬%s    Rcvd:  %s\n", Space46, Int64toStr(pLineItem->TotBytesRcv, false, true, strbuff + 100));
                        fprintf(fl, "%s%s  Sent:  %s\n", Space15,
								HistogramStringArray[0],
								Int64toStr(pLineItem->TotBytesSnt, false, true, strbuff + 100));
                        fprintf(fl, "   Sessions    %s  %s\n",
								HistogramStringArray[1],
								Line13);
                        fprintf(fl, "%s%s  Average\n", Space15, HistogramStringArray[2]);
                        fprintf(fl, " Total:%6u  %s  CPS:   %s\n", pLineItem->TotSessions,
								HistogramStringArray[3],
                                				Int64toStr((pLineItem->TotTransferTime > 1 ?
										(pLineItem->TotBytesRcv + pLineItem->TotBytesSnt) / pLineItem->TotTransferTime
										: pLineItem->TotBytesRcv + pLineItem->TotBytesSnt), false, true, strbuff + 100));
                        fprintf(fl, " %s  %s  %s\n", Line12,    HistogramStringArray[4],
								Line13);
                        fprintf(fl, " In:%9u  %s  Time Online:\n", pLineItem->TotSesIn,
								HistogramStringArray[5]);
                        fprintf(fl, " Out:%8u  %s%s\n", pLineItem->TotSesOut,
								HistogramStringArray[6],
								sPrintTimePeriod(strbuff, pLineItem->TotSesTime, BORDER_GAP));
                        fprintf(fl, " %s  %s  %s\n", Line12,	HistogramStringArray[7],
								Line13);

			j = pLineItem->TotSessions - pLineItem->TotSesOk;
			fprintf(fl, " Aborted:%4u", j);
			if(j <= 9999) fputs("  ", fl);
			else if(j <= 99999) fputc(' ', fl);

			fprintf(fl, "%s  In:%s\n",		HistogramStringArray[8],
								sPrintTimePeriod(strbuff, pLineItem->TotSesInTime, BORDER_GAP - 5));

                        if(isMailerMarkProtectedSessions(CurrentMailer) || pLineItem->TotProtSes)
			{
				j = pLineItem->TotProtSes;
				fprintf(fl, " Protect:%4u", j);
				if(j <= 9999) fputs("  ", fl);
				else if(j <= 99999) fputc(' ', fl);
			}
                        else fprintf(fl, "%s", Space15);

                        fprintf(fl, "%s  Out:%s\n",		HistogramStringArray[9],
								sPrintTimePeriod(strbuff, pLineItem->TotSesOutTime, BORDER_GAP - 6));
                        fprintf(fl, "             0%%%s  %s\n", Tpl[TplNum].HistogramBottom, Line13);

                        j = HoursOfStatistics * 3600;
                        if(isMailerBinkd(CurrentMailer)) j *= (pLineItem->LinesIn + pLineItem->LinesOut);

                        i = PrintTime();
                        fprintf(fl, "%s%2u  Usage: %s\n\n", Tpl[TplNum].HoursGap, i, sPrintPercent(strbuff, pLineItem->TotSesTime, j));
                    }
                }

                for(pLineItem = pLineItemFirst, Counter = 1; pLineItem; Counter++, pLineItem = pLineItem->Next)
                {
                    CurrentMailer = pLineItem->Mailer;

		    if(pLineItem->HistogramMask & H_IN)
                    {
                        j = 1;
                        for(i = 0; i < INTERVALS_ARRAY_SIZE; i++) if(pLineItem->InArray[i]) { j = 0; break; }

                        if(j && (pLineItem->HistogramMask & H_NOEMPTY)) continue;

                        if(isMailerBinkd(CurrentMailer))
                        {
				if( !pLineItem->LinesIn ) continue;

                                for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
				    if(pLineItem->InArray[i])
				    {
					pLineItem->InArray[i] /= pLineItem->LinesIn;
					if( !pLineItem->InArray[i] ) pLineItem->InArray[i] = 1;
				    }
                        }

                        MakeHistogramStrings(pLineItem->InArray);

                        PrintHistogramName(LinesCounter == 1 ? 0 : Counter , Incoming);

                        fprintf(fl, "\n           100%%┬%s      %s\n", Space46, Incoming);
                        fprintf(fl, "%s%s      Time\n", Space15,HistogramStringArray[0]);
                        fprintf(fl, "   %s    %s\n", Incoming,  HistogramStringArray[1]);
                        fprintf(fl, "   Sessions    %s  Total In:\n",
								HistogramStringArray[2]);
                        fprintf(fl, "%s%s%s\n", Space15,	HistogramStringArray[3],
								sPrintTimePeriod(strbuff, pLineItem->TotSesInTime, BORDER_GAP));
                        fprintf(fl, " Total:%6u  %s  %s\n", pLineItem->TotSesIn,
								HistogramStringArray[4], Line13);

                       	fprintf(fl, " %s  %s  %s:\n", Line12,	HistogramStringArray[5],
								Protected);

                        if(isMailerMarkProtectedSessions(CurrentMailer) || pLineItem->TotProtSes)
                        {
				j = pLineItem->TotProtSesIn;

				fprintf(fl, " Protect:%4u", j);
				if(j <= 9999) fputs("  ", fl);
				else if(j <= 99999) fputc(' ', fl);
                                fprintf(fl, "%s%s\n",		HistogramStringArray[6],
								sPrintTimePeriod(strbuff, pLineItem->TotProtSesInTime, BORDER_GAP));
                                fprintf(fl, " UnProt:%5u  %s  %s:\n", pLineItem->TotSesIn - j,
								HistogramStringArray[7],
								UnProtected);
                                fprintf(fl, " %s  %s%s\n", Line12,
								HistogramStringArray[8],
								sPrintTimePeriod(strbuff, pLineItem->TotSesInTime - pLineItem->TotProtSesInTime, BORDER_GAP));
                        }
                        else
                        {
                               	fprintf(fl, " Protect: N/A  %s            N/A\n",
								HistogramStringArray[6]);
                                fprintf(fl, " UnProt:  N/A  %s  %s:\n",
								HistogramStringArray[7],
								UnProtected);
                                fprintf(fl, " %s  %s            N/A\n", Line12,
								HistogramStringArray[8]);
                        }

			j = pLineItem->TotSesIn - pLineItem->TotSesInOk;
			fprintf(fl, " Aborted:%4u", j);
			if(j <= 9999) fputs("  ", fl);
			else if(j <= 99999) fputc(' ', fl);
                        fprintf(fl, "%s  %s\n",			HistogramStringArray[9],
								Line13);

                        PrintBottomOfHistogram(pLineItem->TotSesInTime, pLineItem->TotSesTime, strbuff);
                    }
                }

                for(pLineItem = pLineItemFirst, Counter = 1; pLineItem; Counter++, pLineItem = pLineItem->Next)
                {
                    CurrentMailer = pLineItem->Mailer;

		    if(pLineItem->HistogramMask & H_OUT)
                    {
                        j = 1;
                        for(i = 0;i < INTERVALS_ARRAY_SIZE; i++) if(pLineItem->OutArray[i]) { j = 0; break; }

                        if(j && (pLineItem->HistogramMask & H_NOEMPTY)) continue;

                        if(isMailerBinkd(CurrentMailer))
                        {
				if( !pLineItem->LinesOut ) continue;

                                for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
				    if(pLineItem->OutArray[i])
				    {
					pLineItem->OutArray[i] /= pLineItem->LinesOut;
					if( !pLineItem->OutArray[i] ) pLineItem->OutArray[i] = 1;
				    }
                        }

                        MakeHistogramStrings(pLineItem->OutArray);

                        PrintHistogramName(LinesCounter == 1 ? 0 : Counter , Outgoing);

                        fprintf(fl, "\n           100%%┬%s      %s\n", Space46, Outgoing);
                        fprintf(fl, "%s%s      Time\n", Space15,HistogramStringArray[0]);
                        fprintf(fl, "   %s    %s\n", Outgoing,	HistogramStringArray[1]);
                        fprintf(fl, "   Sessions    %s  Total Out:\n",
								HistogramStringArray[2]);
                        fprintf(fl, "%s%s%s\n", Space15,	HistogramStringArray[3],
								sPrintTimePeriod(strbuff, pLineItem->TotSesOutTime, BORDER_GAP));
                        fprintf(fl, " Total:%6u  %s  %s\n", pLineItem->TotSesOut,
								HistogramStringArray[4],
								Line13);

                       	fprintf(fl, " %s  %s  %s:\n", Line12,	HistogramStringArray[5],
								Protected);

                        if(isMailerMarkProtectedSessions(CurrentMailer) || pLineItem->TotProtSes)
                        {
				j = pLineItem->TotProtSesOut;
				fprintf(fl, " Protect:%4u", j);
				if(j <= 9999) fputs("  ", fl);
				else if(j <= 99999) fputc(' ', fl);
                                fprintf(fl, "%s%s\n",		HistogramStringArray[6],
								sPrintTimePeriod(strbuff, pLineItem->TotProtSesOutTime, BORDER_GAP));
                                fprintf(fl, " UnProt:%5u  %s  %s:\n", pLineItem->TotSesOut - j,
								HistogramStringArray[7],
								UnProtected);
                                fprintf(fl, " %s  %s%s\n", Line12,
								HistogramStringArray[8],
								sPrintTimePeriod(strbuff, pLineItem->TotSesOutTime - pLineItem->TotProtSesOutTime, BORDER_GAP));
                        }
                        else
                        {
       	                        fprintf(fl, " Protect: N/A  %s            N/A\n",
								HistogramStringArray[6]);
                                fprintf(fl, " UnProt:  N/A  %s  %s:\n",
								HistogramStringArray[7],
								UnProtected);
                                fprintf(fl, " %s  %s            N/A\n", Line12,
								HistogramStringArray[8]);
                        }

			j = pLineItem->TotSesOut - pLineItem->TotSesOutOk;
			fprintf(fl, " Aborted:%4u", j);
			if(j <= 9999) fputs("  ", fl);
			else if(j <= 99999) fputc(' ', fl);
                        fprintf(fl, "%s  %s\n",			HistogramStringArray[9],
								Line13);

                        PrintBottomOfHistogram(pLineItem->TotSesOutTime, pLineItem->TotSesTime, strbuff);
                    }
                }

                for(pLineItem = pLineItemFirst, Counter = 1; pLineItem; Counter++, pLineItem = pLineItem->Next)
		{
                    CurrentMailer = pLineItem->Mailer;

                    if(isMailerMarkProtectedSessions(CurrentMailer) || pLineItem->TotProtSes)
                    {
		    	if(pLineItem->HistogramMask & H_PROT)
                    	{
                            j = 1;
                            for(i = 0; i < INTERVALS_ARRAY_SIZE; i++) if(pLineItem -> ProtectArray[i]) { j = 0; break; }

                            if(j && (pLineItem->HistogramMask & H_NOEMPTY)) continue;

                            if(isMailerBinkd(CurrentMailer))
				for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
				{
				    if(pLineItem->ProtectArray[i])
				    {
					if(pLineItem->LinesIn && pLineItem->LinesOut)
                                	    pLineItem->ProtectArray[i] = (pLineItem->InProtArray[i] / pLineItem->LinesIn) + (pLineItem->OutProtArray[i] / pLineItem->LinesOut);
                                	else if(pLineItem->LinesIn) pLineItem->ProtectArray[i] = pLineItem->InProtArray[i] / pLineItem->LinesIn;
					     else if(pLineItem->LinesOut) pLineItem->ProtectArray[i] = pLineItem->OutProtArray[i] / pLineItem->LinesOut;
						  else pLineItem->ProtectArray[i] = 1;

					if( !pLineItem->ProtectArray[i] ) pLineItem->ProtectArray[i] = 1;
				    }
				}

                            MakeHistogramStrings(pLineItem->ProtectArray);

			    PrintHistogramName(LinesCounter == 1 ? 0 : Counter , Protected);

                            fprintf(fl, "\n           100%%┬%s      %s\n", Space46, Protected);
                            fprintf(fl, "%s%s     Traffic\n", Space15,
								HistogramStringArray[0]);
                            fprintf(fl, "   %s   %s  Rcvd:  %s\n", Protected,
								HistogramStringArray[1],
								Int64toStr(pLineItem->TotBytesProtRcv, false, true, strbuff + 100));
                            fprintf(fl, "   Sessions    %s  Sent:  %s\n",
								HistogramStringArray[2],
								Int64toStr(pLineItem->TotBytesProtSnt, false, true, strbuff + 100));
                            fprintf(fl, "%s%s  %s\n", Space15,	HistogramStringArray[3],
								Line13);
                            fprintf(fl, " Total:%6u  %s    %s\n", pLineItem->TotProtSes,
								HistogramStringArray[4],
								Protected);
                            fprintf(fl, " %s  %s      Time\n", Line12,
								HistogramStringArray[5]);
                            fprintf(fl, " In:%9u  %s  Tot:%s\n", pLineItem->TotProtSesIn,
								HistogramStringArray[6],
								sPrintTimePeriod(strbuff, pLineItem->TotProtSesTime, BORDER_GAP - 6));
                            fprintf(fl, " Out:%8u  %s  In:%s\n", pLineItem->TotProtSesOut,
								HistogramStringArray[7],
								sPrintTimePeriod(strbuff, pLineItem->TotProtSesInTime, BORDER_GAP - 5));
                            fprintf(fl, " %s  %s  Out:%s\n", Line12,
								HistogramStringArray[8],
								sPrintTimePeriod(strbuff, pLineItem->TotProtSesOutTime, BORDER_GAP - 6));

			    j = pLineItem->TotProtSes - pLineItem->TotProtSesOk;
			    fprintf(fl, " Aborted:%4u", j);
			    if(j <= 9999) fputs("  ", fl);
			    else if(j <= 99999) fputc(' ', fl);
                            fprintf(fl, "%s  %s\n",		HistogramStringArray[9],
								Line13);

                            PrintBottomOfHistogram(pLineItem->TotProtSesTime, pLineItem->TotSesTime, strbuff);
			}
                    }
		}

                for(pLineItem = pLineItemFirst, Counter = 1; pLineItem; Counter++, pLineItem = pLineItem->Next)
		{
                    CurrentMailer = pLineItem->Mailer;

                    if(isMailerMarkProtectedSessions(CurrentMailer) || pLineItem->TotProtSes)
                    {
			if(pLineItem->HistogramMask & H_UNPROT)
			{
                            j = 1;
                            for(i = 0; i < INTERVALS_ARRAY_SIZE; i++) if(pLineItem->UnProtectArray[i]) { j = 0; break; }

                            if(j && (pLineItem->HistogramMask & H_NOEMPTY)) continue;

                            if(isMailerBinkd(CurrentMailer))
				for(i = 0; i < INTERVALS_ARRAY_SIZE; i++)
                            	{
				    if(pLineItem->UnProtectArray[i])
				    {
					if(pLineItem->LinesIn && pLineItem->LinesOut)
                                	    pLineItem->UnProtectArray[i] = (pLineItem->InUnProtArray[i] / pLineItem->LinesIn) + (pLineItem->OutUnProtArray[i] / pLineItem->LinesOut);
					else if(pLineItem->LinesIn) pLineItem->UnProtectArray[i] = pLineItem->InUnProtArray[i] / pLineItem->LinesIn;
					     else if(pLineItem->LinesOut) pLineItem->UnProtectArray[i] = pLineItem->OutUnProtArray[i] / pLineItem->LinesOut;
						  else pLineItem->UnProtectArray[i] = 1;

					if( !pLineItem->UnProtectArray[i] ) pLineItem->UnProtectArray[i] = 1;
				    }
				}

                            MakeHistogramStrings(pLineItem->UnProtectArray);

                            PrintHistogramName(LinesCounter == 1 ? 0 : Counter, UnProtected);

                            fprintf(fl, "\n           100%%┬%s     %s\n", Space46, UnProtected);
                            fprintf(fl, "%s%s     Traffic\n", Space15,
								HistogramStringArray[0]);
                            fprintf(fl, "  %s  %s  Rcvd:  %s\n", UnProtected,
								HistogramStringArray[1],
								Int64toStr(pLineItem->TotBytesRcv - pLineItem->TotBytesProtRcv, false, true, strbuff + 100));
                            fprintf(fl, "   Sessions    %s  Sent:  %s\n",
								HistogramStringArray[2],
								Int64toStr(pLineItem->TotBytesSnt - pLineItem->TotBytesProtSnt, false, true, strbuff + 100));
                            fprintf(fl, "%s%s  %s\n", Space15,  HistogramStringArray[3], Line13);
                            fprintf(fl, " Total: %5u  %s   %s\n", pLineItem->TotSessions - pLineItem->TotProtSes,
								HistogramStringArray[4],
								UnProtected);
                            fprintf(fl, " %s  %s      Time\n", Line12,
								HistogramStringArray[5]);
                            fprintf(fl, " In:%9u  %s  Tot:%s\n", pLineItem->TotSesIn  - pLineItem->TotProtSesIn,
								HistogramStringArray[6],
								sPrintTimePeriod(strbuff, pLineItem->TotSesTime - pLineItem->TotProtSesTime, BORDER_GAP - 6));
                            fprintf(fl, " Out:%8u  %s  In:%s\n", pLineItem->TotSesOut - pLineItem->TotProtSesOut,
								HistogramStringArray[7],
								sPrintTimePeriod(strbuff, pLineItem->TotSesInTime - pLineItem->TotProtSesInTime, BORDER_GAP - 5));
                            fprintf(fl, " %s  %s  Out:%s\n", Line12,
								HistogramStringArray[8],
								sPrintTimePeriod(strbuff, pLineItem->TotSesOutTime - pLineItem->TotProtSesOutTime, BORDER_GAP - 6));

			    j = pLineItem->TotSessions - pLineItem->TotProtSes - (pLineItem->TotSesOk - pLineItem->TotProtSesOk);
			    fprintf(fl, " Aborted:%4u", j);
			    if(j <= 9999) fputs("  ", fl);
			    else if(j <= 99999) fputc(' ', fl);
                            fprintf(fl, "%s  %s\n",		HistogramStringArray[9],
								Line13);

                            PrintBottomOfHistogram(pLineItem->TotSesTime - pLineItem->TotProtSesTime, pLineItem->TotSesTime, strbuff);
			}
                    }
		}

		PrintTotalStatistic(fl);
		PrintTotalStatistic(fs);

                strftime(strbuff, BUFF_LEN, "%A, %d %B %Y, %X", &g_StartProgramTM);

                fprintf(fl, " · Sessions history created at %s\n · %s\n", strbuff, FULL_PROG_NAME MY_SIGN);
                fprintf(fs, " · Link statistics created at %s\n · %s\n", strbuff, FULL_PROG_NAME MY_SIGN);

                ProgExit(NULL, NULL, 0);
        }
        else ProgExit("No sessions found with the specified addresses in the specified time interval.\nLinks/Groups history and statistics were not created.\n",NULL,-1);
}
