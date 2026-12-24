/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#define PROG_NAME "HistConv"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#include "chars.h"
#include "datetime.h"
#include "memory.h"
#include "mailers.h"
#include "addr.h"
#include "binlogs.h"
#include "lineitem.h"
#include "common.h"

const char* const Help =
"HistConv converts binary logs of FTN mailers supported by T-Hist from one format to another.\n"
"Source formats/mailers:  Binkd, qico 0.60.2+, T-Mail, Argus, Internet Rex, FrontDoor, Bink/+,\n"
"                         FhMail, BinkleyTerm-XE, The Brake!, KittenMail, DVMmail, XMail32, BasicMail\n"
"                         and the native T-Hist formats.\n"
"Target formats/mailers:  The native T-Hist formats, T-Mail new and old formats, Binkd format.\n\n"
"Usage: histconv [option] source_file target_file \n\n"
"Options:\n"
"  -f <format>   <format> is a string with name of the target binary log format.\n"
"                Format names are case-insensitive. Valid format names are:\n"
"                for T-Hist format version 3   THIST3, T-HIST3, THIST-3, T-HIST-3, T-HIST, THIST\n"
"                for T-Hist format version 2   THIST2, T-HIST2, THIST-2, T-HIST-2\n"
"                for T-Hist format version 1   THIST1, T-HIST1, THIST-1, T-HIST-1\n"
"                for T-Mail new format         TMAIL, T-MAIL, TMAIL-NEW, T-MAIL-NEW\n"
"                for T-Mail old format         TMAILOLD, T-MAILOLD, TMAIL-OLD, T-MAIL-OLD\n"
"                for Binkd format              BINKD (T-Mail old format with inverted in/out sessions mark)\n\n"
"                If no target format is specified, T-Hist format version 2 will be used.\n\n"
"  -h, --help, -help, -?  Show this help message\n";

const char* const CantOpen = "Can't open %s";
const char* const UnknownKey = "Unknown option %s\nUse -h, --help, -help or -? to help";

#define FORMAT_TABLE_SIZE 23

struct
{
	const char* const FormatName;
	unsigned int Mailer;

} FormatTable[FORMAT_TABLE_SIZE] =
{
{ "THIST",       M_THIST3   },
{ "T-HIST",      M_THIST3   },

{ "THIST3",      M_THIST3   },
{ "T-HIST3",     M_THIST3   },
{ "THIST-3",     M_THIST3   },
{ "T-HIST-3",    M_THIST3   },

{ "THIST2",      M_THIST2   },
{ "T-HIST2",     M_THIST2   },
{ "THIST-2",     M_THIST2   },
{ "T-HIST-2",    M_THIST2   },

{ "THIST1",      M_THIST1   },
{ "T-HIST1",     M_THIST1   },
{ "THIST-1",     M_THIST1   },
{ "T-HIST-1",    M_THIST1   },

{ "TMAIL",       M_TMAIL    },
{ "TMAIL-NEW",   M_TMAIL    },
{ "T-MAIL",      M_TMAIL    },
{ "T-MAIL-NEW",  M_TMAIL    },

{ "TMAILOLD",    M_TMAILOLD },
{ "TMAIL-OLD",   M_TMAILOLD },
{ "T-MAILOLD",   M_TMAILOLD },
{ "T-MAIL-OLD",  M_TMAILOLD },

{ "BINKD",       M_BINKDOLD }
};

void ProgExit(const char* format, const char* string, int errlevel)
{
        if(format)
	{
		fprintf(stderr, format, string);
		fputc('\n', stderr);
	}
        FreeLineItemList();
        exit(errlevel);
}

int main(int argc, char** argv)
{
        unsigned int i;
	char* outfilename = 0;
	unsigned int TargetMailer = M_THIST3;

        fprintf(stderr, FULL_PROG_NAME " - FTN mailer's binary logs converter.\n" MY_COPYRIGHT "\n\n");

        for(--argc; argc; argc--)
        {
		char* pstr = *++argv;
                if(*pstr == '-')
		{
			pstr++;

	                switch(*pstr++)
                	{	// *pstr points to first char after key char

	                case 'f':
				if(!*pstr)
				{
					if(argc == 1) ProgExit("Empty option -f", NULL, -1);
					--argc;
					pstr = *++argv;
				}

                		for(i = 0; i < FORMAT_TABLE_SIZE; i++) if(!strcasecmp(pstr, FormatTable[i].FormatName)) break;

				if(i == FORMAT_TABLE_SIZE) ProgExit("Unknown format name \"%s\"", pstr, -1);

				TargetMailer = FormatTable[i].Mailer;
                        	break;

	                case '?':
				if(*pstr) ProgExit(UnknownKey, pstr-2, -1);
	                        ProgExit(Help, NULL, 0);
                        	break;

	                case 'h':
				if(*pstr)
				{
					if(strcasecmp(pstr - 1, "help")) ProgExit(UnknownKey, pstr-2, -1);
					ProgExit(Help, NULL, 0);
				}
				else ProgExit(Help, NULL, 0);
	                        break;

	                case '-':
	                        if(strcasecmp(pstr, "help")) ProgExit(UnknownKey, pstr-2, -1);
				ProgExit(Help, NULL, 0);
	                        break;

	                default:
        	                ProgExit(UnknownKey, pstr-2, -1);
                	}
		}
		else
		{
			if(pLineItem)
			{
				if(outfilename)	ProgExit("Too many files are specified", NULL, -1);
				else outfilename = pstr;
			}
			else
			{
                        	CreateNewListItem();
                        	if(!AddLogFileNameToListItem(pstr)) ProgExit("Invalid binary log name: %s", pstr, -1);
			}
		}
        }

	if(!pLineItem) ProgExit("No files are specified\nUse -h, --help, -help or -? to help", NULL, -1);
	if(!outfilename) ProgExit("No output file is specified\nUse -h, --help, -help or -? to help", NULL, -1);

// ==== Binary logs processing ======================================================================================

#ifdef _WIN32
	int fileInHandle = open(pLineItem->FileName, O_RDONLY | O_BINARY);
#else
	int fileInHandle = open(pLineItem->FileName, O_RDONLY);
#endif
	if(fileInHandle == -1) ProgExit(CantOpen, pLineItem->FileName, -1);

	bool bBinkPlusFirstFile = false;

	unsigned int BinkPlusDirection = 0;

	char buffer[28];

	unsigned int CurrentMailer = DetermineMailerType(fileInHandle, buffer);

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
			ProgExit("Source log %s has unsupported version of T-Hist format\n", pLineItem->FileName, -1);
			break;

		case M_BINKPLUS:

			if(!pLineItem->pBinkPlusChar)
			{
                       		close(fileInHandle);
				ProgExit("Maybe file %s has a Bink/+ format, but it has wrong file extension\n", pLineItem->FileName, -1);
			}

			BinkPlusDirection = ( *(pLineItem->pBinkPlusChar) == 'I' || *(pLineItem->pBinkPlusChar) == 'i' ? SES_IN : SES_OUT);
                        bBinkPlusFirstFile = true;
			pLineItem->Mailer = M_BINKPLUS;

			break;

		case M_FD:

			if(!pLineItem->pBinkPlusChar)
			{
                       		close(fileInHandle);
				ProgExit("Maybe file %s has a FrontDoor format, but it has wrong file extension\n", pLineItem->FileName, -1);
			}

//			!!! first record will be read later
//			read(fileInHandle, buffer, sizeof(struct FDSessionInfo));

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
			ProgExit("Source log %s is empty or read error\n", pLineItem->FileName, -1);
			break;

		case M_UNKNOWN:
		default:

                       	close(fileInHandle);
			ProgExit("Source log %s has an unknown format\n", pLineItem->FileName, -1);
	}

	CurrentMailer = pLineItem->Mailer;

	unsigned int SourceRecordsProcessed = 0, TargetRecordsWritten = 0;
	unsigned int SignatureBytesWritten = 0, OneRecordBytesWritten = 0, TotalRecordsBytesWritten = 0;

#ifdef _WIN32
	int fileOutHandle = open(outfilename, O_CREAT | O_WRONLY | O_TRUNC | O_BINARY, 0644);
#else
	int fileOutHandle = open(outfilename, O_CREAT | O_WRONLY | O_TRUNC, 0644);
#endif
	if(fileOutHandle != -1) SignatureBytesWritten = fWriteSignature(fileOutHandle, TargetMailer);
	else
	{
		close(fileInHandle);
		ProgExit("Unable to create output binary log %s", outfilename, -1);
	}

Loop:
	printf("Source file: %s\nFormat: ", pLineItem->FileName);

	switch(CurrentMailer)
	{
	    case M_THIST1:
	    case M_THIST2:
	    case M_THIST3:
	    case M_BINKDTHIST1:
	    case M_BINKDTHIST2:
	    case M_BINKDTHIST3:
		printf("T-Hist, format version: %d\n\n", (int)buffer[4]);	// version number stored by DetermineMailerType()
		break;

	    case M_TMAIL:
	    case M_BINKDTMAIL:
	 	puts("T-Mail new\n");
		break;

	    case M_TMAILOLD:
		puts("T-Mail old\n");
		break;

	    case M_BINKDOLD:
		puts("Binkd (T-Mail old)\n");
		break;

	case M_FD:
/*
		The first record is not a valid history entry. It contains the date/time when the file was last packed
		or when it was created if it has never been packed.
*/
		if(fReadRecord(fileInHandle, &Record, M_FD))
		{
			printf("FrontDoor %s sessions", BinkPlusDirection == SES_IN ? "incoming" : "outgoing");
			if(bBinkPlusFirstFile) printf("; file with %s sessions will be processed after this file", BinkPlusDirection == SES_IN ? "outgoing" : "incoming");
			puts("\n");
		}
		else
		{
			close(fileInHandle);
			ProgExit("Source log %s is empty or read error\n", pLineItem->FileName, -1);
		}

		break;

	    case M_BINKPLUS:
		printf("Bink/+ %s sessions", BinkPlusDirection == SES_IN ? "incoming" : "outgoing");
		if(bBinkPlusFirstFile) printf("; file with %s sessions will be processed after this file", BinkPlusDirection == SES_IN ? "outgoing" : "incoming");
		puts("\n");
		break;

	    case M_BTXE:
		puts("BinkleyTerm-XE; only sessions records will be converted; records of other events will be skipped\n");
		break;

	    case M_BRAKE:
		printf("The Brake!, log version: %d; only sessions records will be converted; records of other events will be skipped\n\n", (int)buffer[5]);
		break;

	    case M_KITTEN:
		printf("KittenMail, format version: %u\n\n", *(uint32_t*)&buffer[4]);
		break;

	    default:
		puts("unrecognized\n");
		break;
	}

	if( !BinkPlusDirection || bBinkPlusFirstFile )	// only after 1st file for N_BINKPLUS or M_FD
	{	
	    printf("Target file: %s\nFormat: ", outfilename);

	    switch(TargetMailer)
	    {
	    case M_THIST1:
		puts("T-Hist, format version: 1\n");
		break;

	    case M_THIST2:
		puts("T-Hist, format version: 2\n");
		break;

	    case M_THIST3:
		puts("T-Hist, format version: 3\n");
		break;

	    case M_TMAIL:
		puts("T-Mail new\n");
		break;

	    case M_TMAILOLD:
		puts("T-Mail old\n");
		break;

	    case M_BINKDOLD:
		puts("Binkd (T-Mail old)\n");
		break;

	    default:
		break;
	    }
	}

	while(fReadRecord(fileInHandle, &Record, CurrentMailer))
	{
		SourceRecordsProcessed++;

		if(BinkPlusDirection) Record.SessionType |= BinkPlusDirection;

		if( (OneRecordBytesWritten = fWriteRecord(fileOutHandle, &Record, CurrentMailer, TargetMailer)) )
		{
			TotalRecordsBytesWritten += OneRecordBytesWritten;
			TargetRecordsWritten++;
		}
	}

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
//			if(CurrentMailer == M_FD) read(fileInHandle, buffer, sizeof(struct FDSessionInfo));

			goto Loop;
		}
	}

	close(fileInHandle);

	printf("Conversion completed.\n%u valid record(s) from source file(s) processed.\n%u record(s) written to target file.\n%u bytes written to target file.\n",
		SourceRecordsProcessed, TargetRecordsWritten, TotalRecordsBytesWritten + SignatureBytesWritten);

	if(TargetRecordsWritten)
	{
		if(TargetMailer == M_THIST2 || TargetMailer == M_THIST3) printf("Average single ");
		else printf("Single ");

		printf("record size: %u bytes.\n", TotalRecordsBytesWritten / TargetRecordsWritten);
	}

	ProgExit(NULL, NULL, 0);
}
