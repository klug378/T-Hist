/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifdef DEBUG

const char* dashstr = "-------------------------------------------------------------------------------------------------\n";

void PrintNodeItemList()
{
	fputs("                 S     EG F  TALPU - Skip Expanded Group Failed TextBad AdvCPS Listed Protected Used\n", stderr);
	fputs(dashstr, stderr);

	for(pNodeItem = pNodeItemFirst; pNodeItem; pNodeItem = pNodeItem->Next)
	{
		uint16_t mask = pNodeItem->TypeMask;
		sPrintAddr(&pNodeItem->Addr, mask, strbuff, 16);
		if(mask & N_SKIP) fputc('!', stderr);
		fprintf(stderr, "%s", strbuff);
		if( !(mask & N_SKIP) ) fputc(' ', stderr);
		fprintf(stderr, "%08b %08b", mask >> 8, mask & 0xFF);
		if(pNodeItem->SystemName) fprintf(stderr, "  \"%s\"", pNodeItem->SystemName);
		fputc('\n', stderr);
	}
	fputc('\n', stderr);
}

const char* GetParsingStatusStr(unsigned int n)
{
	switch(n)
	{
		case 0:	return "CLI option    ";

		case PARSE_ALLOW:
			return "default       ";

		case PARSE_ALLOW | PARSE_COMMON_KEY:
			return "[COMMON]      ";

		case PARSE_ALLOW | PARSE_LINE_KEY:
			return "[LINE]        ";

		case PARSE_ALLOW | PARSE_COMMON_KEY | PARSE_LINE_KEY:
			return "[COMMON][LINE]";

		default: return "unknown       ";
	}
}

void PrintDigitalKey(int keynum, int value)
{
	fputs(Key[keynum].str, stderr);
	for(int i = 22 - Key[keynum].len; i; i--) fputc(' ', stderr);
       	fprintf(stderr, "%s      Dec: %5d       Hex: %04X       Bin: %08b %08b\n", GetParsingStatusStr(Key[keynum].parse), value, value, value >> 8, value & 0x00FF);
}

void PrintStringKey(int keynum, const char* str)
{
	fputs(Key[keynum].str, stderr);
	for(int i = 22 - Key[keynum].len; i; i--) fputc(' ', stderr);
        fprintf(stderr, "%s      %s\n", GetParsingStatusStr(Key[keynum].parse), str);
}

void PrintLineItemList()
{
	for(pLineItem = pLineItemFirst; pLineItem; pLineItem = pLineItem->Next)
	{
		fprintf(stderr, "History %s", pLineItem->FileName);
#if defined(_T_HIST) || defined(_LNKSTAT)
		if(isMailerBinkd(pLineItem->Mailer)) fprintf(stderr, ",%d,%d", pLineItem->LinesIn, pLineItem->LinesOut);
  #ifdef _T_HIST
		if(pLineItem->LineName) fprintf(stderr, " \"%s\"", pLineItem->LineName);
  #endif
#endif
		fputc('\n', stderr);
		fputs(dashstr, stderr);
#ifdef _T_HIST
		PrintDigitalKey(KEY_BUSYHIST, pLineItem->HistogramMask);
		PrintDigitalKey(KEY_CUTHISTORY, pLineItem->CutShift);
#endif
		PrintDigitalKey(KEY_SWAPINOUT, pLineItem->bSwapInOut);
		PrintDigitalKey(KEY_BINKDABORTED, pLineItem->bBinkdAborted);
		PrintDigitalKey(KEY_ADVANCEDCPS, pLineItem->bAdvancedCPS);

		if(Key[KEY_TIMESHIFT].value == INT_MIN) sprintf(strbuff, "Auto (%d)\n", (int)(GetUTCoffset(0) / 3600));
		else sprintf(strbuff, "%d\n", Key[KEY_TIMESHIFT].value);
		PrintStringKey(KEY_TIMESHIFT, strbuff);

//		fputc('\n', stderr);
	}
}

void PrintParameters()
{
	int i;
	fputs("\nParameter             Source              Value (for '[COMMON]', 'default', 'CLI option' sources)\n", stderr);
	fputs(dashstr, stderr);

	for(i = 0; i < KEYS; i++)
	{
		// Keys parsed only in [LINE] section will be printed in PrintLineItemList()
		if( (Key[i].parse & (PARSE_COMMON_KEY | PARSE_LINE_KEY)) == PARSE_LINE_KEY ) continue;

		switch(i)
		{
			case KEY_LINE:
			case KEY_COMMON:
			case KEY_TIME:
			case KEY_DATE:
			case KEY_HISTORY:
			case KEY_NAME:
			case KEY_TIMESHIFT:
			case KEY_NODRAWEMPTY:
			case KEY_ADDR:	break;

			default: PrintDigitalKey(i, Key[i].value); break;
		}
	}
	fputc('\n', stderr);

#ifdef _T_HIST
	PrintStringKey(KEY_OUTPUT, outname);
	PrintStringKey(KEY_LINKSTAT, linkstatname);
	PrintStringKey(KEY_SESSIONSTAT, sesstatname);

	struct tm TM;

	safe_gmtime(&TimeStamp, &TM);
	strftime(strbuff, BUFF_LEN, "%d %B %Y, %T", &TM);
	PrintStringKey(KEY_DATE, strbuff);

	sprintf(strbuff, "%u:%02u:%02u-%u:%02u:%02u",
			TimeParameterStart.hrs, TimeParameterStart.min, TimeParameterStart.sec,
			TimeParameterStop.hrs, TimeParameterStop.min, TimeParameterStop.sec);
	PrintStringKey(KEY_TIME, strbuff);

	if(Key[KEY_TIMESHIFT].value == INT_MIN) sprintf(strbuff, "Auto (%d)\n", (int)(GetUTCoffset(0) / 3600));
	else sprintf(strbuff, "%d\n", Key[KEY_TIMESHIFT].value);
	PrintStringKey(KEY_TIMESHIFT, strbuff);

	safe_gmtime(&StartStatisticsTimestamp, &TM);
	strftime(strbuff, BUFF_LEN, "Statistics start timestamp: %F %T\n", &TM);
	fputs(strbuff, stderr);

	safe_gmtime(&StopStatisticsTimestamp, &TM);
	strftime(strbuff, BUFF_LEN, "Statistics end timestamp  : %F %T\n\n", &TM);
	fputs(strbuff, stderr);
#endif
	PrintLineItemList();
}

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
