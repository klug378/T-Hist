/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#define PROG_NAME "DumpHist"
//#define _DMPHIST

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

#include "chars.h"
#include "datetime.h"
#include "mailers.h"
#include "addr.h"
#include "binlogs.h"
#include "lineitem.h"
#include "nodeitem.h"
#include "config.h"
#include "common.h"

const char* const Help =
"Usage:  dmphist [option]... [binary-log]...\n\n"
"By default, the configuration file is 't-hist.ctl' in the current directory.\n"
"You can use a different configuration file using the '-c' command-line option.\n\n"
"Options:\n"
"  -c[<config-file>|-]    -c<config-file>  Set configuration file name\n"
"                         -c, -c-          Do not use configuration file\n"
"  -r[+|-]                -r, -r+          Use decimal units kB, MB, GB for traffic\n"
"                         -r-              Use binary units KiB, MiB, GiB for traffic (default)\n"
"  -w[+|-|<N>]            -w, -w+          Enable wide-screen mode (default)\n"
"                         -w-              Disable wide-screen mode\n"
"                         -w<N>            Enable wide-screen mode and set right margin to N\n"
"  -u[+|-]                -u, -u+          UTF8 output (default)\n"
"                         -u-              ASCII 7-bit output"
COMMON_HELP;

// =============================== UTF8 ============================================

const char* const HeaderUTF =
"┌───────────────────┬──────────────────────────┬───────┬────────┬────────┬────┐\n"
"│      Address      │     Session timestamp    │Time(s)│Received│  Sent  │PNOI│\n"
"├───────────────────┼──────────────────────────┼───────┼────────┼────────┼────┤";

const char* const TailUTF =
"└───────────────────┴──────────────────────────┴───────┴────────┴────────┴────┘\n"
"               Password protected session; not all mailers mark it ───────┘│││\n"
"               No-error session (not aborted); not all mailers mark it ────┘││\n"
"                                                      Outgoing session ─────┘│\n"
"                                                      Incoming session ──────┘";

const char* const HeaderNewUTF =
"┌──────────────────┬──────────────────────────┬───────┬────────┬────────┬─────┐\n"
"│     Address      │     Session timestamp    │Time(s)│Received│  Sent  │LPNOI│\n"
"├──────────────────┼──────────────────────────┼───────┼────────┼────────┼─────┤";


const char* const TailNewUTF =
"└──────────────────┴──────────────────────────┴───────┴────────┴────────┴─────┘\n"
"                                                      Listed address ────┘││││\n"
"                                                      Password protected ─┘│││\n"
"                                                      No-error session ────┘││\n"
"                                                      Outgoing session ─────┘│\n"
"                                                      Incoming session ──────┘";
const char* const DelimeterUTF = "│";

// =============================== ASCII ===========================================

const char* const HeaderASCII =
"+-----------------------------------------------------------------------------+\n"
"|      Address      |     Session timestamp    |Time(s)|Received|  Sent  |PNOI|\n"
"|-------------------+--------------------------+-------+--------+--------+----|";

const char* const TailASCII =
"+-----------------------------------------------------------------------------+\n"
"               Password protected session; not all mailers mark it _______||||\n"
"               No-error session (not aborted); not all mailers mark it ____|||\n"
"                                                      Outgoing session _____||\n"
"                                                      Incoming session ______|";

const char* const HeaderNewASCII =
"+-----------------------------------------------------------------------------+\n"
"|     Address      |     Session timestamp    |Time(s)|Received|  Sent  |LPNOI|\n"
"|------------------+--------------------------+-------+--------+--------+-----|";

const char* const TailNewASCII =
"+-----------------------------------------------------------------------------+\n"
"                                                      Listed address ____|||||\n"
"                                                      Password protected _||||\n"
"                                                      No-error session ____|||\n"
"                                                      Outgoing session _____||\n"
"                                                      Incoming session ______|";
const char* const DelimeterASCII = "|";

// ================================================================================

FILE* fl = NULL;

void ProgExit(const char* format, const char* string, int errlevel)
{
        if(format) fprintf(stderr, format, string);
	fputc('\n', stderr);

        if(fl) fclose(fl);
        FreeLineItemList();
        exit(errlevel);
}

int main(int argc, char** argv)
{
	char filename[_MAX_PATH];
        char *pstr, *pstr1;

        unsigned int i, j;
	int k;

        unsigned int ParseSection = 0;

	bool bNoOneFileProcessedYet = true, bNoPreviousHistory = false, bBinkPlusFirstFile = false, bASCII7bit = false;

	time_t Time;
	struct tm TM;

	const char* Header    = HeaderUTF;
	const char* HeaderNew = HeaderNewUTF;
	const char* Tail      = TailUTF;
	const char* TailNew   = TailNewUTF;
	const char* Delimeter = DelimeterUTF;

        fprintf(stderr, FULL_PROG_NAME "\nBinary logs dumper" COMMON_HEADER);

        strcpy(filename, "t-hist.ctl");

// === Command line options processing ======================================================================================

        for(--argc; argc; argc--)
        {
		pstr = *++argv;
                if(*pstr == '-')
		{
			pstr++;
			char FirstChar = *(pstr + 1), SecondChar = *(pstr + 2);

	                switch(*pstr++)
                	{	// *pstr == FirstChar

			case 'c':					// config file name
				switch(FirstChar)
				{
				case '\0':
					strcpy(filename, g_NullDevice);
					break;

				case '-':
					if(SecondChar) ProgExit(g_UnknownOption, pstr-2, -1);
					strcpy(filename, g_NullDevice);
					break;

				default:
					strcpy(filename, pstr);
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

			case 'u':                     		// UTF8/ASCII
                        	if( FirstChar == '-' && !SecondChar )
				{
					Header    = HeaderASCII;
					HeaderNew = HeaderNewASCII;
					Tail      = TailASCII;
					TailNew   = TailNewASCII;
					Delimeter = DelimeterASCII;

					bASCII7bit = true;
	                        	break;
				}

                        	if( !FirstChar || (FirstChar == '+' && !SecondChar) )
				{
					Header    = HeaderUTF;
					HeaderNew = HeaderNewUTF;
					Tail      = TailUTF;
					TailNew   = TailNewUTF;
					Delimeter = DelimeterUTF;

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
                        if(AddLogFileNameToListItem(pstr)) bNoOneFileProcessedYet = false;
			else ProgExit("Invalid binary log name: %s", pstr, -1);
		}
        }

// ==== Config file processing ======================================================================================

        if((fl = fopen(filename, "rt")))
	{
            for(j = 1; fgets(strbuff, BUFF_LEN, fl); j++) if(SkipSpaces(strbuff, &pstr))
            {       
                for(i = 0; i < KEYS; i++) if(!strncasecmp(pstr, Key[i].str, Key[i].len)) break;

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
                        bNoPreviousHistory = false;

                        if(AddLogFileNameToListItem(pstr)) bNoOneFileProcessedYet = false;
			else ConfigError(j, "invalid 'History' value");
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

            if(bNoOneFileProcessedYet) ProgExit("No binary logs defined.", NULL, -1);
            if(bNoPreviousHistory) ProgExit("No binary log defined in last [LINE] section.", NULL, -1);
	}
	else
	{
	    fprintf(stderr, g_ConfigNotFound, filename);
	    if(bNoOneFileProcessedYet) ProgExit(NULL, NULL, -1);
	    fputs(" Default parameter values and command line options will be used.\n\n", stderr);
	}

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
//			!!! first record will be read later
/*			if(read(fileInHandle, strbuff, sizeof(struct FDSessionInfo)) != sizeof(struct FDSessionInfo))
			{
				close(fileInHandle);
				fprintf(stderr, g_ReadError, pLineItem->FileName);
				continue;
			}
*/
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

Loop:
          printf("\nFile   : %s\nFormat : ", pLineItem->FileName);

	  switch(CurrentMailer)
	  {
		case M_THIST1:
		case M_THIST2:
		case M_THIST3:
		case M_BINKDTHIST1:
		case M_BINKDTHIST2:
		case M_BINKDTHIST3:
			printf("T-Hist, format version: %u\n", (uint8_t)strbuff[4]);	// version number stored by DetermineMailerType()
			break;

		case M_TMAIL:
		case M_BINKDTMAIL:
			puts("T-Mail new");
			break;

		case M_TMAILOLD:
			puts("T-Mail old");
			break;

		case M_BINKDOLD:
			puts("Binkd (T-Mail old)");
			break;

		case M_FD:
/*
			The first record is not a valid history entry. It contains the date/time when the file was last packed
			or when it was created if it has never been packed.
*/
			if(fReadRecord(fileInHandle, &Record, M_FD))
			{
				Time = Record.SessionStart;
				safe_gmtime(&Time, &TM);
				printf("FrontDoor %s sessions, log timestamp: %s", BinkPlusDirection == SES_IN ? "incoming" : "outgoing", asctime(&TM) );
			}
			else
			{
				close(fileInHandle);
				fprintf(stderr, g_ReadError, pLineItem->FileName);
				continue;
			}
			
			break;

		case M_BINKPLUS:
			printf("Bink/+ %s sessions\n", BinkPlusDirection == SES_IN ? "incoming" : "outgoing");
			break;

		case M_BTXE:
			puts("BinkleyTerm-XE");
			break;

		case M_BRAKE:
			i = strbuff[5];						// log timestamp stored by DetermineMailerType()
			strbuff[4] = strbuff[5] = strbuff[6] = strbuff[7] = 0;
			safe_gmtime((time_t*)strbuff, &TM);			// log timestamp started from buffer[0]
			printf("The Brake!, log version: %d, log timestamp: %s", i, asctime(&TM));
			break;

		case M_KITTEN:
			printf("KittenMail, format version: %u\n", *(uint32_t*)&strbuff[4]);
			break;

		default:
			puts("unrecognized");
			break;
	  }

	  bNoOneFileProcessedYet = false;

          puts(isMailerMarkListedSessions(CurrentMailer) ? HeaderNew : Header);

          while(fReadRecord(fileInHandle, &Record, CurrentMailer))
          {
		printf("%s", Delimeter);

		pstr = strbuff;

		i = (isMailerMarkListedSessions(CurrentMailer) ? 17 : 18);
		j = sPrintAddr(&Record.Addr, N_GROUP, strbuff, i);

		if(j > (i + 1)) j = strlen(pstr = sSkipAddrZone(strbuff, i));
		if(j == i) putchar(' ');

		printf("%s%s", pstr, Delimeter);

		safe_gmtime(&Record.SessionStart, &TM);
		pstr = pstr1 = asctime(&TM);
                while(*pstr1 && *pstr1 != '\n') pstr1++;
                *pstr1 = 0;

                printf(" %s %s", pstr, Delimeter);

		if(Record.SessionTime > 999999) printf(">999999");
		else printf("%6u ", Record.SessionTime);

                printf("%s %s %s %s %s", Delimeter, Int64toStr(Record.BytesRcv, true, true, strbuff+80),
					 Delimeter, Int64toStr(Record.BytesSnt, true, true, strbuff+120),
					 Delimeter);

                i = Record.SessionType | BinkPlusDirection;

		if(isMailerMarkListedSessions(CurrentMailer)) putchar(i & SES_LISTED ? '1' : '0');
                putchar(i & SES_PROT   ? '1' : '0');
                putchar(i & SES_OK     ? '1' : '0');
                putchar(i & SES_OUT    ? '1' : '0');
                putchar(i & SES_IN     ? '1' : '0');
		printf("%s", Delimeter);
	
		if(Key[KEY_WIDESCREEN].value && *Record.pText)
		{
			if(bASCII7bit)
			{
				for(pstr = Record.pText; is7bitPrintedChar(*pstr); pstr++);
				*pstr = 0;
			}

			printf(" %s", utf8_strncpy(strbuff, Record.pText, Key[KEY_WIDESCREEN].value));
		}

		putchar('\n');

          }

          puts(isMailerMarkListedSessions(CurrentMailer) ? TailNew : Tail);

          close(fileInHandle);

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
                if(fileInHandle == -1) fprintf(stderr, "\n%s sessions log processed but %s sessions log (%s) not found; skip it\n",
							BinkPlusDirection & SES_IN ? "Outgoing" : "Incoming", 
							BinkPlusDirection & SES_IN ? "incoming" : "outgoing",
							pLineItem->FileName);
                else
		{
//			!!! first record will be read later
//			if(CurrentMailer == M_FD) read(fileInHandle, strbuff, sizeof(struct FDSessionInfo));

			goto Loop;
		}
          }
        }

	if(!bNoOneFileProcessedYet)
	{
		if(Key[KEY_DECIMALUNITS].value) puts("\n K is kB (1000 bytes), M is MB (1,000,000 bytes), G is GB (1,000,000,000 bytes)");
		else puts("\n K is KiB (1024 bytes), M is MiB (1048576 bytes), G is GiB (1073741824 bytes)");
	}

	ProgExit(NULL, NULL, 0);
}
