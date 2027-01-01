/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#define PROG_NAME "LinkStat"
//#define _LNKSTAT

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <fcntl.h>
#include <unistd.h>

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

// =============================== UTF8 ============================================

const char* const LeftBanUTF  = "│ ░░░▒▒▒▓▓▓███  ";
const char* const RightBanUTF = "  ███▓▓▓▒▒▒░░░ │\n";
const char* const UpBanUTF    = "┌───────────────────────────────────────────────┐";
const char* const DownBanUTF  = "└───────────────────────────────────────────────┘";

const char* const LinkHeaderUTF =
"╔════════════════╦═════════════════════════════╦═════════╦═════════════╦══════╗\n"
"║                ║       Sessions / Time       ║  Time   ║   Traffic   ║  CPS ║\n"
     "║    %s     ╠══════════════╦══════════════╣ online  ╠══════╦══════╣ bytes║\n"
"║                ║   Incoming   ║   Outgoing   ║ In+Out  ║ Rcvd ║ Sent ║ /sec ║\n"
"╠════════════════╬════╤═════════╬════╤═════════╬═════════╬══════╬══════╬══════╣\n";

const char* const LinkTailUTF =
"╚════════════════╩════╧═════════╩════╧═════════╩═════════╩══════╩══════╩══════╝\n";

const char* const TotalHeaderUTF =
"┌──────────────────────────┬───────────────────────┬──────────────────────────┐\n";

const char* const TotalTailUTF =
"└──────────────────────────┴───────────────────────┴──────────────────────────┘\n";

const char* const Delimeter1UTF = "│";
const char* const Delimeter2UTF = "║";
const char* const DotUTF        = "·";

// =============================== ASCII ===========================================

const char* const LeftBanASCII  = "| ############  ";
const char* const RightBanASCII = "  ############ |\n";
const char* const UpBanASCII    = "+-----------------------------------------------+";
const char* const DownBanASCII  = UpBanASCII;

const char* const LinkHeaderASCII =
"+=============================================================================+\n"
"|                |       Sessions / Time       |  Time   |   Traffic   |  CPS |\n"
     "|    %s     |=============================| online  |=============| bytes|\n"
"|                |   Incoming   |   Outgoing   | In+Out  | Rcvd | Sent | /sec |\n"
"|================+==============+==============+=========+======+======+======|\n";

const char* const LinkTailASCII =
"+=============================================================================+\n";

const char* const TotalHeaderASCII =
"+-----------------------------------------------------------------------------+\n";
const char* const TotalTailASCII = TotalHeaderASCII;

const char* const Delimeter1ASCII = "|";
const char* const Delimeter2ASCII = Delimeter1ASCII;
const char* const DotASCII        = "*";

// ================================================================================

const char* LeftBan     = LeftBanUTF;
const char* RightBan    = RightBanUTF;
const char* UpBan       = UpBanUTF;
const char* DownBan     = DownBanUTF;
const char* LinkHeader  = LinkHeaderUTF;
const char* LinkTail    = LinkTailUTF;
const char* TotalHeader = TotalHeaderUTF;
const char* TotalTail   = TotalTailUTF;
const char* Dot         = DotUTF;
const char* Delimeter1  = Delimeter1UTF;
const char* Delimeter2  = Delimeter2UTF;

bool bASCII7bit = false;

// ================================================================================

const char* const Help =
"Usage:  lnkstat [option]... [binary-log]...\n\n"
"By default, the configuration file is 't-hist.ctl' in the current directory.\n"
"You can use a different configuration file using the '-c' command-line option.\n\n"
"Options:\n"
"  -c[<config-file>|-]    -c<config-file>  Set configuration file name\n"
"                         -c, -c-          Do not use configuration file\n"
"  -o[<output-file>]      -o<output-file>  Write statistics to file <output-file>\n"
"                         -o               Write statistics to stdout (default)\n"
"  -b[<DD.MM.YYYY>]       -b<DD.MM.YYYY>   Start statistics from the first session after beginning the date\n"
"                                          (fields of the date can be negative for relative date setting)\n"
"                         -b               Start statistics from the beginning of today's date\n"
"                                          If option is not specified the statistics will start\n"
"                                          from the oldest session in binary-logs\n"
"  -e[<DD.MM.YYYY>]       -e<DD.MM.YYYY>   Stop statistics at the last session before the end of the date\n"
"                                          (fields of the date can be negative for relative date setting)\n"
"                         -e               Stop statistics at the end of today's date\n"
"                                          If option is not specified the statistics will start\n"
"                                          from the oldest session in binary-logs\n"
"  -d[<N>]                -d<N>            Create statistics for <N> days only since the beginning date\n"
"                         -d               Create statistics for all days since the beginning date (default)\n"
"  -a[<addr>]             -a<addr>         Add 'Addr <address>' to processing\n"
"                         -a               Add 'Addr *:*/*.*' to processing\n"
"  -g[+|-]                -g, -g+          Set 'Group Yes'\n"
"                         -g-              Set 'Group No'\n"
"  -k[+|-]                -k, -k+          Set 'KeepAll Yes'\n"
"                         -k-              Set 'KeepAll No'\n"
"  -r[+|-]                -r, -r+          Set 'DecimalUnits Yes'\n"
"                         -r-              Set 'DecimalUnits No'\n"
"  -w[+|-|<N>]            -w, -w+          Set 'WideScreen Yes'\n"
"                         -w-              Set 'WideScreen No'\n"
"                         -w<N>            Set 'WideScreen <N>'\n"
"  -z[<N>]                -z               Set 'TimeShift Auto'\n"
"                         -z<N>            Set 'TimeShift <N>' (<N> can be negative)\n"
"  -u[+|-]                -u, -u+          UTF8 output (default)\n"
"                         -u-              ASCII 7-bit output"
COMMON_HELP;

// ================================================================================

time_t FirstTimestampInStatistics = 0x7FFFFFFF, LastTimestampInStatistics = 0;

FILE* fl = NULL;
char* ctlname = NULL;
char* linkstatname = NULL;

const char* const NoSessionsFound = "No sessions found with the specified addresses.";

bool bSystemNamePresent = false, bGroupCommentPresent = false;

void ProgExit(const char* format, const char* string, int errlevel)
{
        if(format) fprintf(stderr, format, string);
	fputc('\n', stderr);

        if(fl && fl!=stdout) fclose(fl);
        FreeNodeItemList();
        FreeLineItemList();
        MyFree((void**) &ctlname);
        MyFree((void**) &linkstatname);
        exit(errlevel);
}

const char* const TimeFmt = "%H:%M:%S, %d %B %Y, %A\n";

void PrintStatisticsDateAndTime()
{
	struct tm TM;

	safe_gmtime(&FirstTimestampInStatistics, &TM);
	int i = strftime(strbuff, BUFF_LEN_HALF, TimeFmt, &TM) + 6;			// +6: "From: "

	safe_gmtime(&LastTimestampInStatistics, &TM);
	int j = strftime(strbuff + BUFF_LEN_HALF, BUFF_LEN_HALF, TimeFmt, &TM) + 6;	// +6: "To  : "

	if(j > i) i = j;
	int k = (i < 80 ? (81 - i) >> 1 : 0);

	for(j = k; j > 0; j--) fputc(' ', fl);
        fprintf(fl, "From: %s", strbuff);

	for(j = k; j > 0; j--) fputc(' ', fl);
        fprintf(fl, "To  : %s\n", strbuff + BUFF_LEN_HALF);
}

#ifdef DEBUG
void PrintRecordInfo(const char* str, time_t t)
{
	struct tm TM;
	safe_gmtime(&t, &TM);

	fprintf(stderr,"%s %s: %d:%d/%d.%d %s",
                        str,
                        pLineItem->FileName,
                        (int)Record.Addr.Zone,
                        (int)Record.Addr.Net,
                        (int)Record.Addr.Node,
                        (int)Record.Addr.Point,
                        asctime(&TM));

	if(*Record.pText) fprintf(stderr, "%s\n", Record.pText);
}
#endif

void PrintLinkTableLine(bool bTextInformationPresent)
{
	fputs(Delimeter2, fl);

	int i = sPrintAddr(&pNodeItem->Addr, pNodeItem->TypeMask, strbuff, 15);

	if(i == 15) { fputc(' ', fl); fputs(strbuff, fl); }
	else if(i == 16) fputs(strbuff, fl); 
	     else
	     {
		char* pstr = sSkipAddrZone(strbuff, 15);
		if(strlen(pstr) == 15) fputc(' ', fl);
		else pstr[16] = 0;
		fputs(pstr, fl);
	     }

	fputs(Delimeter2, fl);

	if(pNodeItem->SesIn)
	{
		if(pNodeItem->SesIn < 10000)
		{
			if(pNodeItem->SesInTime < 864000) fprintf(fl, "%4u%s%s %s",
									pNodeItem->SesIn,
									Delimeter1,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 8),
									Delimeter2);
			else fprintf(fl, "%4u%s%s%s",
									pNodeItem->SesIn,
									Delimeter1,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 9),
									Delimeter2);
		}
		else if(pNodeItem->SesIn < 100000)
			{
				if(pNodeItem->SesInTime < 36000) fprintf(fl, "%u%s %s",
									pNodeItem->SesIn,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 8),
									Delimeter2);
				else fprintf(fl, "%u%s%s",
									pNodeItem->SesIn,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 9),
									Delimeter2);
			}
			else if(pNodeItem->SesInTime < 36000) fprintf(fl, "%u%s%s",
									pNodeItem->SesIn,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 8),
									Delimeter2);
				else fprintf(fl, "%u%s",
									pNodeItem->SesIn,
									sPrintTimePeriod(strbuff, pNodeItem->SesInTime, 9));
	}
        else fprintf(fl, "   -%s -:--:-- %s", Delimeter1, Delimeter2);

	if(pNodeItem->SesOut)
	{
		if(pNodeItem->SesOut < 10000)
		{
				if(pNodeItem->SesOutTime < 864000) fprintf(fl, "%4u%s%s %s",
									pNodeItem->SesOut,
									Delimeter1,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 8),
									Delimeter2);
				else fprintf(fl, "%4u%s%s%s",
									pNodeItem->SesOut,
									Delimeter1,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 9),
									Delimeter2);
		}
		else if(pNodeItem->SesOut < 100000)
			{
				if(pNodeItem->SesOutTime < 36000) fprintf(fl, "%u%s %s",
									pNodeItem->SesOut,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 8),
									Delimeter2);
				else fprintf(fl, "%u%s%s",
									pNodeItem->SesOut,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 9),
									Delimeter2);
			}
			else if(pNodeItem->SesOutTime < 36000) fprintf(fl, "%u%s%s",
									pNodeItem->SesOut,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 8),
									Delimeter2);
				else fprintf(fl, "%u%s",
									pNodeItem->SesOut,
									sPrintTimePeriod(strbuff, pNodeItem->SesOutTime, 9));
	}
	else fprintf(fl, "   -%s -:--:-- %s", Delimeter1, Delimeter2);

	if(pNodeItem->SessionTime < 864000) fprintf(fl, "%s %s",        sPrintTimePeriod(strbuff, pNodeItem->SessionTime, 8),
									Delimeter2);
	else if(pNodeItem->SessionTime < 8640000) fprintf(fl, "%s%s",   sPrintTimePeriod(strbuff, pNodeItem->SessionTime, 9),
									Delimeter2);
						else fprintf(fl, "%s",  sPrintTimePeriod(strbuff, pNodeItem->SessionTime, 10));

	fprintf(fl, "%s%s%s%s",	Int64toStr(pNodeItem->BytesRcv, false, true, strbuff+20), Delimeter2,
				Int64toStr(pNodeItem->BytesSnt, false, true, strbuff+30), Delimeter2);

	fprintf(fl,"%s%s",	Int64toStr(pNodeItem->TransferTime > 1 ? (pNodeItem->BytesRcv + pNodeItem->BytesSnt) / pNodeItem->TransferTime
									: pNodeItem->BytesRcv + pNodeItem->BytesSnt, false, true, strbuff),
									Delimeter2);

	if(Key[KEY_WIDESCREEN].value && bTextInformationPresent && pNodeItem->SystemName)
	{
		if(bASCII7bit)
		{
			i = 0;
			while((i < Key[KEY_WIDESCREEN].value) && is7bitPrintedChar(pNodeItem->SystemName[i])) i++;
			pNodeItem->SystemName[i] = 0;
			fprintf(fl, " %s", pNodeItem->SystemName);
		}
		else fprintf(fl, " %s", utf8_strncpy(strbuff, pNodeItem->SystemName, Key[KEY_WIDESCREEN].value));
	}
					
	fputc('\n', fl);
}

int main(int argc, char** argv)
{
        char *pstr, *pstr1, *pdays, *pend;
        unsigned int i, j;
	int k;
	struct tm TM;

        unsigned int ParseSection = 0;
        int Days = 0;

	bool bAllowCountProtected = true, bAllowCountListed = true;
	bool bNoOneFileProcessedYet = true, bNoPreviousHistory = false; 
        bool bBinkPlusFirstFile = false;

	time(&g_StartProgramTimestamp);
	safe_localtime(&g_StartProgramTimestamp, &g_StartProgramTM);

        fprintf(stderr, FULL_PROG_NAME "\nLink statistics utility" COMMON_HEADER);

        linkstatname = (char*)MyMalloc(_MAX_PATH);
        ctlname = (char*)MyMalloc(_MAX_PATH);
        strcpy(ctlname, "t-hist.ctl");

        time_t Time, StartTimestamp = 0, StopTimestamp = 0x7FFFFFFF;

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

                  	case 'b':				// Begin date
                        	StartTimestamp = GetDateTimestamp(pstr, 0);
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

                  	case 'd':				// Days for statistics
                        	Days = atoi(pstr);
                        	pdays = *argv;
                        	if(Days < 0) ProgExit("Invalid number of days: %s\n", pdays, -1);
	                        break;

                  	case 'e':				// End date
                        	StopTimestamp = GetDateTimestamp(pstr, 1);
                        	pend = *argv;
                        	break;

                  	case 'g':				// Group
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

			case 'k':                     // KeepAll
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

                  	case 'o':                     		// LinkStat
                                if(!FirstChar)
				{
					*linkstatname = 0;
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

                  	case 'u':				// UTF8/ASCII
                        	if( FirstChar == '-' && !SecondChar )
				{
					LeftBan     = LeftBanASCII;
					RightBan    = RightBanASCII;
					UpBan       = UpBanASCII;
					DownBan     = DownBanASCII;
					LinkHeader  = LinkHeaderASCII;
					LinkTail    = LinkTailASCII;
					TotalHeader = TotalHeaderASCII;
					TotalTail   = TotalTailASCII;
					Delimeter1  = Delimeter1ASCII;
					Delimeter2  = Delimeter2ASCII;
					Dot         = DotASCII;

					bASCII7bit = true;
                        		break;
				}

                        	if( !FirstChar || (FirstChar == '+' && !SecondChar) )
				{
					LeftBan     = LeftBanUTF;
					RightBan    = RightBanUTF;
					UpBan       = UpBanUTF;
					DownBan     = DownBanUTF;
					LinkHeader  = LinkHeaderUTF;
					LinkTail    = LinkTailUTF;
					TotalHeader = TotalHeaderUTF;
					TotalTail   = TotalTailUTF;
					Delimeter1  = Delimeter1UTF;
					Delimeter2  = Delimeter2UTF;
					Dot         = DotUTF;

					bASCII7bit = false;
	                        	break;
				}

                        	ProgExit(g_UnknownOption, pstr-2, -1);
				break;

	                  case 'w':                     		// WideScreen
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
			  ) ProgExit("Invalid binary log name: %s\n", pstr, -1);
			bNoOneFileProcessedYet = false;
		}
        }

        if(StartTimestamp >= StopTimestamp)
        {
		safe_gmtime(&StartTimestamp, &TM);
                fprintf(stderr, "Invalid date interval\nBegin: %s", asctime(&TM));

		safe_gmtime(&StopTimestamp, &TM);
                ProgExit("End:   %s\n", asctime(&TM), -1);
        }

// ==== Config file processing ======================================================================================

        if((fl = fopen(ctlname, "rt")))
	{
            for(j = 1; fgets(strbuff, BUFF_LEN, fl); j++) if(SkipSpaces(strbuff, &pstr))
            {       
                for(i = 0; i<KEYS; i++) if(!strncasecmp(pstr, Key[i].str, Key[i].len)) break;

                if(i == KEYS || (!SkipSpaces(pstr + Key[i].len, &pstr) && Key[i].nonempty) )
		{
			if(*pstr != '#' || i != KEY_ADDR)	// allow '#' in 'Addr'; for other parameters '#' is comment
#ifdef __linux__
	                        ConfigError(j, "invalid parameter or its value, or config file not in unix format (use dos2unix to convert it)");
#else
	                        ConfigError(j, "invalid parameter or its value");
#endif
		}

                if(!Key[i].parse) continue;

                if(Key[i].permission)
                {
			if(!ParseSection) ConfigError(j, "no section defined");
                        if(!(Key[i].permission & ParseSection))
                                ConfigError(j, ParseSection == PARSE_COMMON_KEY ? "keyword not allowed in [COMMON] section" : "keyword not allowed in [LINE] section");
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

                case KEY_TIMESHIFT:

			k = INT_MIN;

                        if( isNotTerminateChar(*pstr) && (strncasecmp(pstr, "AUTO", 4) || isNotBreakChar(pstr[4])) ) 
			{
				if( isdigit(*pstr) || ((*pstr == '-' || *pstr == '+') && isdigit(pstr[1])) ) k = atoi(pstr);

				if(k > 23 || k < -23) ProgExit("Invalid 'TimeShift' value: %s\n", pstr, -1);
			}

                        if(ParseSection == PARSE_LINE_KEY) pLineItem->TimeShift = k;
                        else Key[KEY_TIMESHIFT].value = k;

                        break;

                case KEY_KEEPALL:

                        Key[KEY_KEEPALL].value = isYesOrEmpty(pstr);
                        break;

                case KEY_GROUP:

                        Key[KEY_GROUP].value = isYesOrEmpty(pstr);
                        break;

                case KEY_ADDR:

			pNodeItem = ReadNodeItem(pstr, Key[KEY_WIDESCREEN].value);
			if(pNodeItem) InsertNodeItemList(pNodeItem);
			else fprintf(stderr, g_InvalidAddr, AddrStringWithoutComment(pstr));
                        break;

                case KEY_SUPPORTNEWFORMAT:

			fprintf(stderr, "Configuration file: deprecated parameter 'SupportNewFormat' in line %u.\nIt will be ignored. All formats are supported by default.\n\n", j);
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
            }

            fclose(fl);
	    fl = NULL;

	    if(bNoOneFileProcessedYet) ProgExit("No binary logs defined.\n", NULL, -1);
	    if(bNoPreviousHistory) ProgExit("No binary log defined in last [LINE] section.\n", NULL, -1);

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
                if(pLineItem->TimeShift   == INT_MAX)  pLineItem->TimeShift   = Key[KEY_TIMESHIFT    ].value;

                if(pLineItem->bAdvancedCPS  == 0xFF) pLineItem->bAdvancedCPS  = Key[KEY_ADVANCEDCPS ].value;
                if(pLineItem->bSwapInOut    == 0xFF) pLineItem->bSwapInOut    = Key[KEY_SWAPINOUT   ].value;
                if(pLineItem->bBinkdAborted == 0xFF) pLineItem->bBinkdAborted = Key[KEY_BINKDABORTED].value;
        }

        if(StopTimestamp == 0x7FFFFFFF)
        {
                if(Days) StopTimestamp = -Days*86400;
                else StopTimestamp = 0;
        }
        else if(Days) fprintf(stderr, "Ignore option '%s' due to option '%s' is set\n", pdays, pend);

//#ifdef DEBUG
//	PrintParameters();
//#endif

// ==== Binary logs processing ======================================================================================

	bNoOneFileProcessedYet = true;

        for(pLineItem = pLineItemFirst; pLineItem; pLineItem = pLineItem->Next)
        {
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

	  unsigned int CurrentMailer = DetermineMailerType(fileInHandle, strbuff);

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

	  bNoOneFileProcessedYet = false;

Loop:
          while(fReadRecord(fileInHandle, &Record, CurrentMailer))
          {
		Time = Record.SessionStart;
		if(Time < TIMESTAMP_1990) continue;

		unsigned int bSessionShorterThan1sec = 0;

               	if(!Record.SessionTime)			// for sessions shorter than 1 sec
		{
			Record.SessionTime = 1;
			bSessionShorterThan1sec = 1;
		}

		if(pLineItem->TimeShift)
		{
			if(pLineItem->TimeShift == INT_MIN) Time += GetUTCoffset(Time);
			else Time += ((long)pLineItem->TimeShift) * 3600;
		}

                if(Time >= StartTimestamp)
                {
                        if(Time < FirstTimestampInStatistics) FirstTimestampInStatistics = Time;

                        if(StopTimestamp > 0 && Time > StopTimestamp) continue;
                        if(StopTimestamp < 0 && (Time > ((StartTimestamp ? StartTimestamp : FirstTimestampInStatistics) - StopTimestamp)) ) continue;

                        if(Time > LastTimestampInStatistics) LastTimestampInStatistics = Time;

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

			unsigned int bMatchedNotInGroup = 0;

                        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
			{
			    if((pNodeItem->TypeMask & N_TEXTBAD) && (CurrentSessionType & SES_OK) && Key[KEY_WIDESCREEN].value && !AddrCmp(&Record.Addr, &pNodeItem->Addr))
			    {
				pstr = Record.pText;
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

//					pNodeItem->TypeMask |= N_EXPANDED;		// not used in LnkStat

                                        while((pNodeItemAux = pNodeItem->Next) && !(pNodeItemAux->TypeMask & N_GROUP)
						&& (k = AddrCmp(&pNodeItemAux->Addr, &Record.Addr)) < 0
                                        ) pNodeItem = pNodeItemAux;

                                        if(!pNodeItemAux || (pNodeItemAux->TypeMask & N_GROUP) || k)
                                        {
						pNodeItemAux = (struct NodeItem*)MyMalloc(sizeof(struct NodeItem));
                                                pNodeItemAux->Addr = Record.Addr;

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
/*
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
*/
					bMatchedNotInGroup = 1;
                                }
                            }
			}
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
        }

	if(bNoOneFileProcessedYet) ProgExit("No one binary log processed.\n", NULL, -1);

        if(LastTimestampInStatistics < FirstTimestampInStatistics) ProgExit(NoSessionsFound, NULL, -1);

// ==== Statistics processing ================================================================================================================================

	for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
        {
		if(pNodeItem->TypeMask & N_GROUP)
		{
			uint16_t GroupBitMask = pNodeItem->TypeMask & N_PREDEFINED_GROUP_MASK;

			if( !bAllowCountProtected && ((GroupBitMask == N_ALL_PROTECTED_GROUP) || (GroupBitMask == N_ALL_UNPROTECTED_GROUP)) )
			{
				sPrintAddr(&pNodeItem->Addr, GroupBitMask, strbuff, 0);
				fprintf(stderr, "At least one binary log does not have the ability to mark password protected sessions, therefore, the group '%s' is ignored\n", strbuff);
				pNodeItem->TypeMask |= N_SKIP;
			}

			if( !bAllowCountListed && ((GroupBitMask == N_ALL_LISTED_GROUP) || (GroupBitMask == N_ALL_UNLISTED_GROUP)) )
			{
				sPrintAddr(&pNodeItem->Addr, GroupBitMask, strbuff, 0);
				fprintf(stderr, "At least one binary log does not have the ability to mark listed sessions, therefore, the group '%s' is ignored\n", strbuff);
				pNodeItem->TypeMask |= N_SKIP;
			}
		}
	}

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
                PrepareFileName(linkstatname, strbuff, FirstTimestampInStatistics);
                MyFree((void**) &linkstatname);

		if(*strbuff)
		{
			if(!(fl = fopen(strbuff, (Key[KEY_LINKSTAT].value ? "at" : "wt")))) ProgExit(g_CantOpen, strbuff, -1);
		}
		else fl = stdout;
                
                fprintf(fl, "\n               %s\n"
                              "               %s Link Statistics %s"
                              "               %s\n\n",
			UpBan, LeftBan, RightBan, DownBan);

                PrintStatisticsDateAndTime();

		fprintf(fl, LinkHeader, "Address");

                if(Counter)
                {
                        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
                        {
                                if( !(pNodeItem->TypeMask & N_GROUP) && !(pNodeItem->TypeMask & N_SKIP)
				 && ((pNodeItem->TypeMask & N_USED) || Key[KEY_KEEPALL].value )) PrintLinkTableLine(bSystemNamePresent);
                        }

                }

                fprintf(fl, "%s\n", LinkTail);

                if(GroupCounter && Key[KEY_GROUP].value)
                {
                        fprintf(fl, "               %s\n"
                        	    "               %sGroup  Statistics%s"
                        	    "               %s\n\n",
                        	    UpBan, LeftBan, RightBan, DownBan);

			fprintf(fl, LinkHeader, " Group ");

                        for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
                        {
                                if( (pNodeItem->TypeMask & N_GROUP) && !(pNodeItem->TypeMask & N_SKIP)
					&& ( (pNodeItem->TypeMask & N_USED) || Key[KEY_KEEPALL].value )
				  ) PrintLinkTableLine(bGroupCommentPresent);
                        }

                        fprintf(fl, "%s\n", LinkTail);
                }

                for(pLineItem = pLineItemFirst->Next; pLineItem; pLineItem = pLineItem->Next)
                {
			pLineItemFirst->TotBytesRcv     += pLineItem->TotBytesRcv;
                        pLineItemFirst->TotBytesSnt     += pLineItem->TotBytesSnt;
                        pLineItemFirst->TotSesTime      += pLineItem->TotSesTime;
                        pLineItemFirst->TotSesInTime    += pLineItem->TotSesInTime;
                        pLineItemFirst->TotSesOutTime   += pLineItem->TotSesOutTime;
                        pLineItemFirst->TotSessions     += pLineItem->TotSessions;
                        pLineItemFirst->TotSesIn        += pLineItem->TotSesIn;
                        pLineItemFirst->TotSesOut       += pLineItem->TotSesOut;
                        pLineItemFirst->TotTransferTime += pLineItem->TotTransferTime;
                }

                fprintf(fl, "%s%s Total Received :  %s %s Total Ses In  :%6u %s Time In     :%s %s\n",
			TotalHeader, Delimeter1,
                        Int64toStr(pLineItemFirst->TotBytesRcv, false, true, strbuff), Delimeter1,
                        pLineItemFirst->TotSesIn, Delimeter1,
			sPrintTimePeriod(strbuff + 20, pLineItemFirst->TotSesInTime, 11), Delimeter1);

                fprintf(fl,   "%s Total Sent     :  %s %s Total Ses Out :%6u %s Time Out    :%s %s\n",
			Delimeter1,
                        Int64toStr(pLineItemFirst->TotBytesSnt, false, true, strbuff), Delimeter1,
                        pLineItemFirst->TotSesOut, Delimeter1,
			sPrintTimePeriod(strbuff + 20, pLineItemFirst->TotSesOutTime, 11), Delimeter1);

                fprintf(fl,   "%s Total Traffic  :  %s %s Total Sessions:%6u %s Time Online :%s %s\n%s",
			Delimeter1, 
                        Int64toStr(pLineItemFirst->TotBytesSnt + pLineItemFirst->TotBytesRcv, false, true, strbuff), Delimeter1,
                        pLineItemFirst->TotSessions, Delimeter1,
			sPrintTimePeriod(strbuff + 20, pLineItemFirst->TotSesTime, 11), Delimeter1,
			TotalTail);

		if(Key[KEY_DECIMALUNITS].value) fputs(" K is kB (1000 bytes), M is MB (1,000,000 bytes), G is GB (1,000,000,000 bytes)\n\n", fl);
		else fputs("  K is KiB (1024 bytes), M is MiB (1048576 bytes), G is GiB (1073741824 bytes)\n\n", fl);

                strftime(strbuff, BUFF_LEN, "%A, %d %B %Y, %X", &g_StartProgramTM);

                fprintf(fl, " %s Link statistics created at %s\n %s %s\n", Dot, strbuff, Dot, FULL_PROG_NAME MY_SIGN);

                ProgExit(NULL, NULL, 0);
        }
        else ProgExit(NoSessionsFound, NULL, -1);
}
