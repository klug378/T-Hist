/*
 * Copyright (c) 1996-2027 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

#include "chars.h"
#include "datetime.h"
#include "mailers.h"
#include "addr.h"
#include "binlogs.h"
#include "nodeitem.h"

// =========================================================================================== 

int isValidAddress(char* buffer)
{
	uint16_t* p16 = (uint16_t*)&buffer[2];	// Zone
	if(*p16 > 0x7FFF) return 0;

	p16 = (uint16_t*)&buffer[2];		// Net
	if(*p16 > 0x7FFF) return 0;

	p16 = (uint16_t*)&buffer[4];		// Node
	if(*p16 > 0x7FFF) return 0;

	p16 = (uint16_t*)&buffer[6];		// Point
	return (*p16 <= 0x7FFF);
}

// return MailerType constant or 0 if read error or file ended
// buffer must be at least 28 bytes length
unsigned int DetermineMailerType(int fileInHandle, char* buffer)
{
	if(read(fileInHandle, buffer, 28) != 28) return 0;

	uint32_t* p32 = (uint32_t*)buffer;

	if(*p32 == THIST_SIGNATURE)
	{
		if(lseek(fileInHandle, 5, SEEK_SET) != 5) return 0;

		switch(buffer[4])					// version of T-Hist format
		{
		    case 1: return M_THIST1;
		    case 2: return M_THIST2;
		    case 3: return M_THIST3;
		}

		return M_THISTUNKNOWN;                     		// version in buffer[4]
	}

	if(*p32 == KITTEN_SIGNATURE)
	{
		if(lseek(fileInHandle, 8, SEEK_SET) != 8) return 0;
		return M_KITTEN;                       			// version in buffer[4] ... buffer[7]
		
	}

	if((*p32 > TIMESTAMP_1990) && (buffer[4] == BRAKE_VER_CHAR) && (buffer[5] == 1)) // timestamp of the 1st event of The Brake!; log version in buffer[5]
	{
		if(lseek(fileInHandle, 6, SEEK_SET) != 6) return 0;
		return M_BRAKE; 
	}

	p32 = (uint32_t*)&buffer[10];					// timestamp of the 1st session of T_Mail new
	if((buffer[0] == '\xF1') && (buffer[1] == '\x00') && isValidAddress(&buffer[2]) && (*p32 > TIMESTAMP_1990))
	{
//		p32 = (uint32_t*)&buffer[14];                           // duration of the 1st session
//		if(*p32 < 864000)					// < 10 days
//		{
			if(lseek(fileInHandle, 2, SEEK_SET) != 2) return 0;
			return M_TMAIL;
//		}
	}

	if(lseek(fileInHandle, 0, SEEK_SET) != 0) return 0;

	p32 = (uint32_t*)&buffer[5];                                    // timestamp of the 1st session of BinkleyTerm-XE
	if( (buffer[2] == 0 || buffer[2] == 1) && (*p32 > TIMESTAMP_1990) )
	{
		p32 = (uint32_t*)&buffer[9];				// duration of the 1st session
		if(*p32 < 864000) return M_BTXE;			// < 10 days
	}

	uint16_t* p16 = (uint16_t*)&buffer[0];

	if(isValidAddress(&buffer[12]) && (*p16 >= 1990))		// year
	{
		p16 = (uint16_t*)&buffer[2];				// month
		if((*p16 - 1) < 12)			
		{
			p16 = (uint16_t*)&buffer[4];			// day
			if((*p16 - 1) < 30)
			{
				p16 = (uint16_t*)&buffer[6];		// hour
				if(*p16 < 24)
				{
					p16 = (uint16_t*)&buffer[8];	// min
					if(*p16 < 60)
					{
						p16 = (uint16_t*)&buffer[10];	// sec
						if(*p16 < 60) return M_FD;
					}
				}
			}

		}
	}

	if(isValidAddress(buffer))					// (T-Mail old / Binkd) or Bink/+
	{
		p32 = (uint32_t*)&buffer[8];				// timestamp of the 1st session of T_Mail old / Binkd
		if(*p32 > TIMESTAMP_1990)
		{
			p32 = (uint32_t*)&buffer[12];			// duration of the 1st session
			if(*p32 < 864000) return M_TMAILOLD;		// < 10 days
		}

		p32 = (uint32_t*)&buffer[24];				// timestamp of the 1st session of Bink/+
		if(*p32 > TIMESTAMP_1990) return M_BINKPLUS;
	}

	return M_UNKNOWN;
}

// =========================================================================================== 

struct History Record;

/*
static union
{
	struct BTXESessionInfo BTXEInfo;	// 313 bytes
	struct THistLogInfo THInfo;		// 256 bytes
	struct BinkSessionInfo BPInfo;		// 116 bytes
	struct FDSessionInfo FDInfo;		// 102 bytes
	struct TMailNewInfo TMNewInfo;		// 100 bytes
	struct BrakeSessionInfo BrakeSesInfo;	// 56 bytes
	struct KittenSessionInfo KittenInfo;	// 54 bytes
	struct TMailOldInfo TMOldInfo;		// 28 bytes
} buffer;
*/

uint8_t _buffer[sizeof(struct BTXESessionInfo) + 1];	// BTXESessionInfo - largest structure

// =========================================================================================== 

uint32_t CRC32(const uint8_t* buffer, size_t len)
{
	uLong crc = crc32(0L, Z_NULL, 0);
	crc = crc32(crc, (const Bytef*)buffer, len);
	return (uint32_t)crc;
}

int fReadRecord(int fileInHandle, struct History* pRecord, unsigned int Mailer)
{
	int index, StrLen, i, k;
	char *pstr;
	ssize_t Length;

	unsigned int Zone, Net, Node, Point;

	memset(pRecord, 0, sizeof(struct History));

	pRecord->pRawRecord = _buffer;
	pRecord->pText = pRecord->Text;

	unsigned int target = (Mailer & M_BINKDINVERTMASK);

        switch(target)
        {
	case M_THIST1:
	case M_THIST2:
	case M_THIST3:

		struct THistLogInfo* pTHInfo;

		uint8_t len_u8 = 0;
		uint32_t crc_u32 = 0;

		switch(target)
		{
		case M_THIST1:

			Length = sizeof(struct THistLogInfo);
			if(read(fileInHandle, _buffer, Length) != Length) return 0;			// read record body
			_buffer[Length + 1] = 0;							// put zero after record
			pTHInfo = (struct THistLogInfo*)_buffer;

			break;

		case M_THIST2:

			if(read(fileInHandle, _buffer, 1) != 1) return 0;				// read 1 byte of length
			Length = (ssize_t)_buffer[0];

			if( Length && read(fileInHandle, &_buffer[1], Length) != Length ) return 0;	// read record body
			memset(&_buffer[Length + 1], 0, sizeof(struct THistLogInfo) - Length);		// fill tail with zeros

			pTHInfo = (struct THistLogInfo*)&_buffer[1];

			break;

		case M_THIST3:

			for(;;)
			{
				if(read(fileInHandle, _buffer, 1) != 1) return 0;				// read 1 byte of length (head byte of length)
				Length = (ssize_t)_buffer[0];

				if( Length && read(fileInHandle, &_buffer[1], Length) != Length ) return 0;	// read record body

				if(read(fileInHandle, &crc_u32, 4) != 4) return 0;				// read 4 bytes of CRC32
				if(read(fileInHandle, &len_u8 , 1) != 1) return 0;				// read 1 byte of length (tail byte of length)

				if((len_u8 == _buffer[0]) && (crc_u32 == CRC32(_buffer, Length + 1))) break;	// head and tail bytes of length are equal and crc is correct

				if(lseek(fileInHandle, -(Length + 5), SEEK_CUR) ==  (off_t) - 1) return 0;	// seek back to byte after head byte of length
			}

			_buffer[Length + 1] = 0;								// put zero after record
			pTHInfo = (struct THistLogInfo*)&_buffer[1];

			break;
		}

//		pRecord->Addr         = pTHInfo->Addr;
		Zone  = (unsigned int)pTHInfo->Addr.Zone;
		Net   = (unsigned int)pTHInfo->Addr.Net;
		Node  = (unsigned int)pTHInfo->Addr.Node;
		Point = (unsigned int)pTHInfo->Addr.Point;

        	pRecord->SessionStart = (time_t)pTHInfo->SessionStart;
		pRecord->SessionTime  = pTHInfo->SessionTime;
        	pRecord->BytesRcv     = pTHInfo->BytesRcv;
        	pRecord->BytesSnt     = pTHInfo->BytesSnt;
		pRecord->FilesRcv     = pTHInfo->FilesRcv;
		pRecord->FilesSnt     = pTHInfo->FilesSnt;
		pRecord->SessionType  = pTHInfo->SessionType;

		pstr = pTHInfo->Strings;
//		strncpy(pRecord->Text, pstr, HISTORY_TEXT_SIZE - 1);
		strcpy(pRecord->Text, pstr);
		index = strlen(pRecord->Text);

		for(i = 0; i < 4; i++)
		{
			k = pTHInfo->StrIndex[i];

			if((k < THIST_TEXT_SIZE) /*&& (index < HISTORY_TEXT_SIZE - 3)*/
							&& *(pstr = &pTHInfo->Strings[k]) && strcmp(pTHInfo->Strings, pstr))
			{
				if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' ';	}
//				strncpy(pRecord->Text + index, pstr, HISTORY_TEXT_SIZE - index - 1);
				strcpy(pRecord->Text + index, pstr);
				index = strlen(pRecord->Text);
			}
		}

//		pRecord->Text[index] = 0;		// zero due to memset()

		if(target == M_THIST3)
		{
			*((uint32_t*)&_buffer[Length + 1]) = crc_u32;	// put CRC32 back to raw record
			_buffer[Length + 5] = len_u8;			// put tail byte of length back to raw record
		}

                break;

        case M_TMAIL:

		Length = sizeof(struct TMailNewInfo);
		if(read(fileInHandle, _buffer, Length) != Length) return 0;

		struct TMailNewInfo* pTMNewInfo = (struct TMailNewInfo*)_buffer;

//		pRecord->Addr         = pTMNewInfo->Addr;
		Zone  = (unsigned int)pTMNewInfo->Addr.Zone;
		Net   = (unsigned int)pTMNewInfo->Addr.Net;
		Node  = (unsigned int)pTMNewInfo->Addr.Node;
		Point = (unsigned int)pTMNewInfo->Addr.Point;

        	pRecord->SessionStart = (time_t)pTMNewInfo->SessionStart;
		pRecord->SessionTime  = pTMNewInfo->SessionTime;
        	pRecord->BytesRcv     = pTMNewInfo->BytesRcv;
        	pRecord->BytesSnt     = pTMNewInfo->BytesSnt;
		pRecord->FilesRcv     = pTMNewInfo->FilesRcv;
		pRecord->FilesSnt     = pTMNewInfo->FilesSnt;
		pRecord->SessionType  = pTMNewInfo->SessionType;

		StrLen = pTMNewInfo->reserved[0];
		if((StrLen > 0) && (StrLen <= TMAIL_RESERVED_SIZE - 1))
		{
			for(index = 0; (index < StrLen) && is7bitPrintedChar(pTMNewInfo->reserved[index + 1]); index++) pRecord->Text[index] = pTMNewInfo->reserved[index + 1];
//			pRecord->Text[index] = 0;	// zero due to memset()
		}

                break;

        case M_TMAILOLD:

		Length = sizeof(struct TMailOldInfo);
                if(read(fileInHandle, _buffer, Length) != Length) return 0;

		struct TMailOldInfo* pTMOldInfo = (struct TMailOldInfo*)_buffer;

//		pRecord->Addr         = pTMOldInfo->Addr;
		Zone  = (unsigned int)pTMOldInfo->Addr.Zone;
		Net   = (unsigned int)pTMOldInfo->Addr.Net;
		Node  = (unsigned int)pTMOldInfo->Addr.Node;
		Point = (unsigned int)pTMOldInfo->Addr.Point;

        	pRecord->SessionStart = (time_t)pTMOldInfo->SessionStart;
		pRecord->SessionTime  = pTMOldInfo->SessionTime;
        	pRecord->BytesRcv     = pTMOldInfo->BytesRcv;
        	pRecord->BytesSnt     = pTMOldInfo->BytesSnt;
		pRecord->FilesRcv     = pTMOldInfo->FilesRcv;
		pRecord->FilesSnt     = pTMOldInfo->FilesSnt;
		pRecord->SessionType  = pTMOldInfo->SessionType;

                break;

        case M_BINKPLUS:

		Length = sizeof(struct BinkSessionInfo);
                if(read(fileInHandle, _buffer, Length) != Length) return 0;

		struct BinkSessionInfo* pBPInfo = (struct BinkSessionInfo*)_buffer;

//                pRecord->Addr         = pBPInfo->Addr;
		Zone  = (unsigned int)pBPInfo->Addr.Zone;
		Net   = (unsigned int)pBPInfo->Addr.Net;
		Node  = (unsigned int)pBPInfo->Addr.Node;
		Point = (unsigned int)pBPInfo->Addr.Point;

                pRecord->SessionStart = (time_t)pBPInfo->SessionStart;
                pRecord->SessionTime  = pBPInfo->SessionEnd - pBPInfo->SessionStart;
                pRecord->BytesRcv     = pBPInfo->BytesRcv;
                pRecord->BytesSnt     = pBPInfo->BytesSnt;
		pRecord->FilesRcv     = pBPInfo->FilesRcv;
		pRecord->FilesSnt     = pBPInfo->FilesSnt;

                pRecord->SessionType  = SES_OK;
		if(pBPInfo->SessionType & FHMAIL_PROT) pRecord->SessionType |=  SES_PROT;

		for(index = 0; (index < BINKP_SYSTEMNAME) && is7bitPrintedChar(pBPInfo->system[index]); index++)
			pRecord->Text[index] = pBPInfo->system[index];

		if(is7bitPrintedChar(pBPInfo->location[0]))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }

			for(k = 0; (k < BINKP_LOCATION) && is7bitPrintedChar(pBPInfo->location[k]); k++, index++)
				pRecord->Text[index] = pBPInfo->location[k];
		}

//		pRecord->Text[index] = 0;	// zero due to memset()

                break;

        case M_BRAKE:

                static struct BrakeHeader Header;

                do
                {
			Length = sizeof(struct BrakeHeader);
                        if(read(fileInHandle, &Header, Length) != Length) return 0;

                        switch(Header.Code)
                        {
                          case BRAKE_IN:
                          case BRAKE_OUT:
				Length = sizeof(struct BrakeSessionInfo);
                                if(read(fileInHandle, _buffer, Length) != Length) return 0;
                                break;

                          case BRAKE_EMPTY:
                                break;

                          case BRAKE_VER:
                                if(read(fileInHandle, _buffer, 1) != 1) return 0;
                                break;

                          default:
                                if(read(fileInHandle, _buffer, 4) != 4) return 0;
                                break;
                        }

                } while((Header.Code != BRAKE_IN) && (Header.Code != BRAKE_OUT));

		struct BrakeSessionInfo* pBrakeSesInfo = (struct BrakeSessionInfo*)_buffer;

//		pRecord->Addr         = pBrakeSesInfo->Addr;
		Zone  = (unsigned int)pBrakeSesInfo->Addr.Zone;
		Net   = (unsigned int)pBrakeSesInfo->Addr.Net;
		Node  = (unsigned int)pBrakeSesInfo->Addr.Node;
		Point = (unsigned int)pBrakeSesInfo->Addr.Point;

		pRecord->SessionStart = (time_t)Header.SessionStart;
		pRecord->SessionTime  = pBrakeSesInfo->SessionTime;
		pRecord->BytesRcv     = pBrakeSesInfo->netRecv + pBrakeSesInfo->xmRecv + pBrakeSesInfo->filesRecv;
		pRecord->BytesSnt     = pBrakeSesInfo->netSend + pBrakeSesInfo->xmSend + pBrakeSesInfo->filesSend;
		pRecord->SessionType  = SES_OK | (Header.Code == BRAKE_IN ? SES_IN : SES_OUT);

		strcpy(pRecord->Text, "Handshake ");
		StrLen = strlen(pRecord->Text);

		switch(pBrakeSesInfo->Type)
		{
			case BRAKE_TYPE_FTS1 : strcpy(pRecord->Text + StrLen, "FTS-0001"); break;
			case BRAKE_TYPE_WAZOO: strcpy(pRecord->Text + StrLen, "WaZOO");    break;
			case BRAKE_TYPE_EMSI : strcpy(pRecord->Text + StrLen, "EMSI");     break;
			default              : strcpy(pRecord->Text + StrLen, "unknown");  break;
		}

		StrLen = strlen(pRecord->Text);
		strcpy(pRecord->Text + StrLen, "; Protocol ");
		StrLen = strlen(pRecord->Text);

		switch(pBrakeSesInfo->Protocol)
		{
			case BRAKE_PROT_ZMODEM: strcpy(pRecord->Text + StrLen, "ZMODEM"); break;
			case BRAKE_PROT_ZEDZAP: strcpy(pRecord->Text + StrLen, "ZedZap"); break;
			case BRAKE_PROT_DIRZAP: strcpy(pRecord->Text + StrLen, "DirZap"); break;
			case BRAKE_PROT_HYDRA : strcpy(pRecord->Text + StrLen, "Hydra"); break;
			default               : strcpy(pRecord->Text + StrLen, "unknown"); break;
		}

		break;

        case M_KITTEN:

		Length = sizeof(struct KittenSessionInfo);
                if(read(fileInHandle, _buffer, Length) != Length) return 0;

		struct KittenSessionInfo* pKittenInfo = (struct KittenSessionInfo*)_buffer;

//		pRecord->Addr         = pKittenInfo->Addr;
		Zone  = (unsigned int)pKittenInfo->Addr.Zone;
		Net   = (unsigned int)pKittenInfo->Addr.Net;
		Node  = (unsigned int)pKittenInfo->Addr.Node;
		Point = (unsigned int)pKittenInfo->Addr.Point;

                pRecord->SessionStart = (time_t)pKittenInfo->SessionStart;
                pRecord->SessionTime  = pKittenInfo->SessionEnd - pKittenInfo->SessionStart;
                pRecord->BytesRcv     = pKittenInfo->BytesRcv;
                pRecord->BytesSnt     = pKittenInfo->BytesSnt;
		pRecord->FilesRcv     = pKittenInfo->FilesRcv;
		pRecord->FilesSnt     = pKittenInfo->FilesSnt;
                pRecord->SessionType  = (pKittenInfo->SessionType & KITTEN_DIR ? SES_IN : SES_OUT);

                if(   pKittenInfo->SessionType & KITTEN_PROT   ) pRecord->SessionType |= SES_PROT;
                if( !(pKittenInfo->SessionType & KITTEN_ABORT) ) pRecord->SessionType |= SES_OK;

		strcpy(pRecord->Text, "Protocol ");
		StrLen = strlen(pRecord->Text);

		switch(pKittenInfo->SessionType & KITTEN_PROTOCOL_MASK)
		{
			case KITTEN_ZMODEM: strcpy(pRecord->Text + StrLen, "ZMODEM"); break;
			case KITTEN_ZEDZAP: strcpy(pRecord->Text + StrLen, "ZedZap"); break;
			case KITTEN_UNDEF : strcpy(pRecord->Text + StrLen, "undefined/NCP (session was aborted during EMSI)"); break;
			case KITTEN_DIRZAP: strcpy(pRecord->Text + StrLen, "DirZap"); break;
			case KITTEN_HYDRA : strcpy(pRecord->Text + StrLen, "Hydra"); break;
			case KITTEN_RHYDRA: strcpy(pRecord->Text + StrLen, "Hydra/RH1"); break;
			case KITTEN_XMODEM: strcpy(pRecord->Text + StrLen, "FTS-0001/XMODEM"); break;
			case KITTEN_KMP   : strcpy(pRecord->Text + StrLen, "KMP"); break;
			default           : strcpy(pRecord->Text + StrLen, "unknown"); break;
		}

		if(pKittenInfo->SessionType & KITTEN_EXTENSION)
		{
			StrLen = strlen(pRecord->Text);
			strcpy(pRecord->Text + StrLen, ", Kitten protocol extensions");
		}

		if(pKittenInfo->SessionType & KITTEN_FREQ)
		{
			StrLen = strlen(pRecord->Text);
			strcpy(pRecord->Text + StrLen, ", Freq(s) processed");
		}
/*
		if(pKittenInfo->SessionType & KITTEN_CHATEN)
		{
			StrLen = strlen(pRecord->Text);
			strcpy(pRecord->Text + StrLen, ", Chat enabled");
		}
*/
		if(pKittenInfo->SessionType & KITTEN_CHAT)
		{
			StrLen = strlen(pRecord->Text);
			strcpy(pRecord->Text + StrLen, ", Chat activated");
		}

                break;

        case M_BTXE:

		struct BTXESessionInfo* pBTXEInfo = (struct BTXESessionInfo*)_buffer;
		Length = sizeof(struct BTXESessionInfo);

                do
                {
                        if(read(fileInHandle, _buffer, Length) != Length) return 0;

                } while(pBTXEInfo->CallType != BTXE_MAILER && pBTXEInfo->CallType != BTXE_EXTMAIL);

//		pRecord->Addr         = pBTXEInfo->Addr;
		Zone  = (unsigned int)pBTXEInfo->Addr.Zone;
		Net   = (unsigned int)pBTXEInfo->Addr.Net;
		Node  = (unsigned int)pBTXEInfo->Addr.Node;
		Point = (unsigned int)pBTXEInfo->Addr.Point;

                pRecord->SessionStart = (time_t)pBTXEInfo->SessionStart;
                pRecord->SessionTime  = pBTXEInfo->SessionTime;
                pRecord->BytesRcv     = pBTXEInfo->BytesRcv;
                pRecord->BytesSnt     = pBTXEInfo->BytesSnt;
		pRecord->FilesRcv     = pBTXEInfo->FilesRcv;
		pRecord->FilesSnt     = pBTXEInfo->FilesSnt;
                pRecord->SessionType  = (pBTXEInfo->Direction ? SES_OUT : SES_IN);

                if( !(pBTXEInfo->Success) && pBTXEInfo->SubClass != BTXE_SC_FAILURE ) pRecord->SessionType |= SES_OK;
                if(pBTXEInfo->Protected) pRecord->SessionType |= SES_PROT;

		switch(pBTXEInfo->SubClass)
		{
			case BTXE_SC_FTS1   : strcpy(pRecord->Text, "Handshake FTS-0001"); break;
			case BTXE_SC_WAZOO  : strcpy(pRecord->Text, "Handshake WaZOO");    break;
			case BTXE_SC_EMSI   : strcpy(pRecord->Text, "Handshake EMSI");     break;
			case BTXE_SC_FAILURE: strcpy(pRecord->Text, "Handshake failure");  break;
			default             : break;
		}

		index = strlen(pRecord->Text);

		if(is7bitPrintedChar(pBTXEInfo->system[0]))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }
			for(k = 0; (k < BTXE_SYSTEMNAME) && is7bitPrintedChar(pBTXEInfo->system[k]); k++, index++) pRecord->Text[index] = pBTXEInfo->system[k];
		}

		if(is7bitPrintedChar(pBTXEInfo->location[0]))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }
			for(k = 0; (k < BTXE_LOCATION) && is7bitPrintedChar(pBTXEInfo->location[k]); k++, index++) pRecord->Text[index] = pBTXEInfo->location[k];
		}

		if(is7bitPrintedChar(pBTXEInfo->mailer[0]))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }
			for(k = 0; (k < BTXE_MAILERNAME) && is7bitPrintedChar(pBTXEInfo->mailer[k]); k++, index++) pRecord->Text[index] = pBTXEInfo->mailer[k];
		}

		if(is7bitPrintedChar(pBTXEInfo->name[0]))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }
			for(k = 0; (k < BTXE_SYSOPNAME) && is7bitPrintedChar(pBTXEInfo->name[k]); k++, index++)	pRecord->Text[index] = pBTXEInfo->name[k];
		}

		if(is7bitPrintedChar(pBTXEInfo->phone[0]))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }
			for(k = 0; (k < BTXE_PHONE) && is7bitPrintedChar(pBTXEInfo->phone[k]); k++, index++) pRecord->Text[index] = pBTXEInfo->phone[k];
		}

//		pRecord->Text[index] = 0;	// zero due to memset()

                break;

        case M_FD:

		Length = sizeof(struct FDSessionInfo);
                if(read(fileInHandle, _buffer, Length) != Length) return 0;

		struct FDSessionInfo* pFDInfo = (struct FDSessionInfo*)_buffer;

//		pRecord->Addr        = pFDInfo->Addr;
		Zone  = (unsigned int)pFDInfo->Addr.Zone;
		Net   = (unsigned int)pFDInfo->Addr.Net;
		Node  = (unsigned int)pFDInfo->Addr.Node;
		Point = (unsigned int)pFDInfo->Addr.Point;

                pRecord->SessionTime = pFDInfo->SessionTime;
                pRecord->BytesRcv    = pFDInfo->BytesRcv;
                pRecord->BytesSnt    = pFDInfo->BytesSnt;
                pRecord->SessionType = (pFDInfo->Flags == 1 ? SES_OK : 0);

                struct tm FDTime;
                FDTime.tm_sec    = pFDInfo->sec;
                FDTime.tm_min    = pFDInfo->min;
                FDTime.tm_hour   = pFDInfo->hour;
                FDTime.tm_mday   = pFDInfo->day;
                FDTime.tm_mon    = pFDInfo->month - 1;
                FDTime.tm_year   = pFDInfo->year - 1900;
                FDTime.tm_wday   = 0;
		FDTime.tm_yday   = 0;
		FDTime.tm_isdst  = -1;	// attempt to determine whether Daylight Savings Time is in effect for the specified time.
#ifdef _WIN32
		pRecord->SessionStart = _mkgmtime(&FDTime);
#else
                pRecord->SessionStart = timegm(&FDTime);
#endif
		index = 0;

		StrLen = pFDInfo->system[0];
		if((StrLen > 0) && (StrLen < FD_SYSTEMNAME))
		{
			for( ; (index < StrLen) && is7bitPrintedChar(pFDInfo->system[index + 1]); index++) pRecord->Text[index] = pFDInfo->system[index + 1];
//			pRecord->Text[index] = 0;	// zero due to memset()
		}

		StrLen = pFDInfo->location[0];
		if((StrLen > 0) && (StrLen < FD_LOCATION))
		{
			if(index) { pRecord->Text[index++] = ';'; pRecord->Text[index++] = ' '; }

			for(k = 0; (k < StrLen) && is7bitPrintedChar(pFDInfo->location[k + 1]); k++, index++) pRecord->Text[index] = pFDInfo->location[k + 1];
//			pRecord->Text[index] = 0;	// zero due to memset()
		}

                break;

        default:
                return 0;
        }

	if(Zone > 0x7FFF || Net > 0x7FFF || Node > 0x7FFF || Point > 0x7FFF)
	{
		char strbuff[HISTORY_TEXT_SIZE];
		strcpy(strbuff, pRecord->Text);
		index = sprintf(pRecord->Text, "Error: FTN-address (%u:%u/%u.%u) does not comply with FTS-1028", Zone, Net, Node, Point);
		if(strbuff[0])
		{
			pRecord->Text[index] = ';'; pRecord->Text[index + 1] = ' ';
			strcpy(pRecord->Text + index + 2, strbuff);
		}

		Zone = Net = Node = Point = 0;

	}

	pRecord->Addr.Zone  = (int16_t)Zone;
	pRecord->Addr.Net   = (int16_t)Net;
	pRecord->Addr.Node  = (int16_t)Node;
	pRecord->Addr.Point = (int16_t)Point;

	return 1;
}

#if defined(_T_HIST) || defined(_HISTCONV)

// returns the number of bytes written
int fWriteSignature(int fileOutHandle, unsigned int TargetMailer)
{
	uint32_t signature;
	
	unsigned int target = (TargetMailer & M_BINKDINVERTMASK);

	if(target == M_THIST1)
	{
		signature = THIST_SIGNATURE;
		write(fileOutHandle, &signature, 4);
		signature = 1;
		write(fileOutHandle, &signature, 1);
		return 5;
	}

	if(target == M_THIST2)
	{
		signature = THIST_SIGNATURE;
		write(fileOutHandle, &signature, 4);
		signature = 2;
		write(fileOutHandle, &signature, 1);
		return 5;
	}

	if(target == M_THIST3)
	{
		signature = THIST_SIGNATURE;
		write(fileOutHandle, &signature, 4);
		signature = 3;
		write(fileOutHandle, &signature, 1);
		return 5;
	}

	if(target == M_TMAIL)
	{
		signature = 0x00F1;
		write(fileOutHandle, &signature, 2);
		return 2;
	}

	if(target == M_KITTEN)
	{
		signature = KITTEN_SIGNATURE;
		write(fileOutHandle, &signature, 4);
		signature = KITTEN_VERSION;
		write(fileOutHandle, &signature, 4);
		return 8;
	}

	return 0;
}

#ifdef _HISTCONV

// returns the number of bytes written
int fSaveTH1asTH2(int fileOutHandle, const uint8_t* pRawRecord)
{
	int SizeOfRecord = sizeof(struct THistLogInfo) - 2;
	while(SizeOfRecord && !(pRawRecord[SizeOfRecord])) SizeOfRecord--;
	SizeOfRecord++;

	write(fileOutHandle, &SizeOfRecord, 1);
	write(fileOutHandle, pRawRecord, SizeOfRecord);

	return SizeOfRecord + 1;
}

// returns the number of bytes written
int fSaveTH1asTH3(int fileOutHandle, uint8_t* pRawRecord)
{
	int SizeOfRecord = sizeof(struct THistLogInfo) - 2;
	while(SizeOfRecord && !(pRawRecord[SizeOfRecord])) SizeOfRecord--;
	SizeOfRecord++;

	memmove(pRawRecord + 1, pRawRecord, SizeOfRecord);
	pRawRecord[0] = (uint8_t)SizeOfRecord;

	write(fileOutHandle, pRawRecord, SizeOfRecord + 1);

	uint32_t crc = CRC32(pRawRecord, SizeOfRecord + 1);
	write(fileOutHandle, &crc, 4);
	write(fileOutHandle, &SizeOfRecord, 1);

	return SizeOfRecord + 6;
}

// returns the number of bytes written
int fSaveTH2asTH3(int fileOutHandle, const uint8_t* pRawRecord)
{
	int SizeOfRecord = pRawRecord[0];
	write(fileOutHandle, pRawRecord, SizeOfRecord + 1);

	uint32_t crc = CRC32(pRawRecord, SizeOfRecord + 1);
	write(fileOutHandle, &crc, 4);
	write(fileOutHandle, &SizeOfRecord, 1);

	return SizeOfRecord + 6;
}

// returns the number of bytes written
int fSaveTH2asTH1(int fileOutHandle, uint8_t* pRawRecord)
{
	int SizeOfRecord = sizeof(struct THistLogInfo);
	memset(pRawRecord + (*pRawRecord) + 1, 0, SizeOfRecord - (*pRawRecord));
	write(fileOutHandle, pRawRecord + 1, SizeOfRecord);
	return SizeOfRecord;
}

// returns the number of bytes written
int fSaveTH3asTH1(int fileOutHandle, uint8_t* pRawRecord)
{
	int SizeOfRecord = sizeof(struct THistLogInfo);
//	memset(pRawRecord + (*pRawRecord) + 1, 0, 5);
	memset(pRawRecord + (*pRawRecord) + 1, 0, SizeOfRecord - (*pRawRecord));
	write(fileOutHandle, pRawRecord + 1, SizeOfRecord);
	return SizeOfRecord;
}

// returns the number of bytes written
int fSaveTH3asTH2(int fileOutHandle, const uint8_t* pRawRecord)
{
	int SizeOfRecord = (*pRawRecord) + 1;
	write(fileOutHandle, pRawRecord, SizeOfRecord);
	return SizeOfRecord;
}

uint16_t Binkd2TMail(uint16_t SessionType)
{
	if((SessionType & SES_IN) && (SessionType & SES_OUT)) SessionType &= ~SES_OK;	// reset "Ok"
	else
	{
		SessionType |= SES_OK;			// set "Ok"
		SessionType ^= (SES_OUT | SES_IN);	// swap In/Out
	}

	return SessionType;
}

uint16_t TMail2Binkd(uint16_t SessionType)
{
	if(SessionType & SES_OK)
	{
		SessionType ^= (SES_OUT | SES_IN);	// swap In/Out
		SessionType &= ~SES_OK;			// reset "Ok"
	}
	else SessionType |= (SES_OUT | SES_IN);		// set both In and Out

	return SessionType;
}

#endif

// returns the number of bytes written
int fWriteRecord(int fileOutHandle, struct History* pRecord, unsigned int SourceMailer, unsigned int TargetMailer)
{
	size_t SizeOfRecord = 0;

	unsigned int source = (SourceMailer & M_BINKDINVERTMASK);
	unsigned int target = (TargetMailer & M_BINKDINVERTMASK);

	switch(target)
	{
		case M_THIST3	: SizeOfRecord = (*pRecord->pRawRecord) + 6 ; break;	// valid only if source == M_THIST3
		case M_THIST2	: SizeOfRecord = (*pRecord->pRawRecord) + 1 ; break;	// valid only if source == M_THIST2 || source == M_THIST3
		case M_THIST1	: SizeOfRecord = sizeof(struct THistLogInfo); break;
		case M_TMAILOLD	: SizeOfRecord = sizeof(struct TMailOldInfo); break;
		case M_TMAIL	: SizeOfRecord = sizeof(struct TMailNewInfo); break;
		case M_KITTEN	: SizeOfRecord = sizeof(struct KittenSessionInfo); break;
		default		: return 0;
	}

	if(   ((source == M_THIST3) && (target == M_THIST3))
	   || ((source == M_THIST2) && (target == M_THIST2))
	   || ((source == M_THIST1) && (target == M_THIST1))
	   || ((source == M_TMAIL ) && (target == M_TMAIL ))
	   || ((source == M_TMAIL ) && (TargetMailer == M_TMAILOLD))
	   || ((SourceMailer == M_TMAILOLD) && (target == M_TMAIL ))
	   || ((SourceMailer == M_TMAILOLD) && (TargetMailer == M_TMAILOLD))
	   || ((SourceMailer == M_BINKDOLD) && (TargetMailer == M_BINKDOLD))
	   || ((SourceMailer == M_KITTEN  ) && (TargetMailer == M_KITTEN  ))   )
	{
		write(fileOutHandle, pRecord->pRawRecord, SizeOfRecord);
		return SizeOfRecord;
	}

#ifdef _HISTCONV

	if((source == M_THIST1) && (target == M_THIST2)) return fSaveTH1asTH2(fileOutHandle, pRecord->pRawRecord);
	if((source == M_THIST1) && (target == M_THIST3)) return fSaveTH1asTH3(fileOutHandle, pRecord->pRawRecord);

	if((source == M_THIST2) && (target == M_THIST1)) return fSaveTH2asTH1(fileOutHandle, pRecord->pRawRecord);
	if((source == M_THIST2) && (target == M_THIST3)) return fSaveTH2asTH3(fileOutHandle, pRecord->pRawRecord);

	if((source == M_THIST3) && (target == M_THIST1)) return fSaveTH3asTH1(fileOutHandle, pRecord->pRawRecord);
	if((source == M_THIST3) && (target == M_THIST2)) return fSaveTH3asTH2(fileOutHandle, pRecord->pRawRecord);

	struct TMailOldInfo* pTMOldInfo = (struct TMailOldInfo*)pRecord->pRawRecord;

	if( ((SourceMailer == M_TMAILOLD) || (source == M_TMAIL)) && (TargetMailer == M_BINKDOLD) )
	{
		pTMOldInfo->SessionType = TMail2Binkd(pTMOldInfo->SessionType);
		write(fileOutHandle, pRecord->pRawRecord, SizeOfRecord);
		return SizeOfRecord;
	}

	if( (SourceMailer == M_BINKDOLD) && ((TargetMailer == M_TMAILOLD) || (target == M_TMAIL)) )
	{
		pTMOldInfo->SessionType = Binkd2TMail(pTMOldInfo->SessionType);
		write(fileOutHandle, pRecord->pRawRecord, SizeOfRecord);
		return SizeOfRecord;
	}

	switch(target)
	{
		case M_TMAILOLD:

			pTMOldInfo = (struct TMailOldInfo*)pRecord->pRawRecord;

			pTMOldInfo->Addr 	 = pRecord->Addr;
			pTMOldInfo->SessionType  = pRecord->SessionType & SES_MASK_TMNEW; // save 'Protected' bit although it is not standard for T-Mail old
			pTMOldInfo->SessionStart = (uint32_t)pRecord->SessionStart;
			pTMOldInfo->SessionTime  = (uint32_t)pRecord->SessionTime;
			pTMOldInfo->BytesRcv	 = (uint32_t)pRecord->BytesRcv;
			pTMOldInfo->BytesSnt	 = (uint32_t)pRecord->BytesSnt;
			pTMOldInfo->FilesRcv	 = (uint8_t )pRecord->FilesRcv;
			pTMOldInfo->FilesSnt	 = (uint8_t )pRecord->FilesSnt;

			if(TargetMailer == M_BINKDOLD) pTMOldInfo->SessionType = TMail2Binkd(pTMOldInfo->SessionType);

			break;

		case M_TMAIL:

			struct TMailNewInfo* pTMNewInfo = (struct TMailNewInfo*)pRecord->pRawRecord;

			pTMNewInfo->Addr 	 = pRecord->Addr;
			pTMNewInfo->SessionType  = pRecord->SessionType & SES_MASK_TMNEW;
			pTMNewInfo->SessionStart = (uint32_t)pRecord->SessionStart;
			pTMNewInfo->SessionTime  = (uint32_t)pRecord->SessionTime;
			pTMNewInfo->BytesRcv	 = (uint32_t)pRecord->BytesRcv;
			pTMNewInfo->BytesSnt	 = (uint32_t)pRecord->BytesSnt;
			pTMNewInfo->FilesRcv	 = (uint8_t )pRecord->FilesRcv;
			pTMNewInfo->FilesSnt	 = (uint8_t )pRecord->FilesSnt;

			memset(&(pTMNewInfo->pos1), 0, TMAIL_RESERVED_SIZE + 8);

			if(pRecord->pText && *(pRecord->pText))
			{
				pTMNewInfo->reserved[0] = (uint8_t)strlen( strncpy(pTMNewInfo->reserved + 1, pRecord->pText, TMAIL_RESERVED_SIZE - 2) );
			}

			break;

		case M_THIST1:
		case M_THIST2:	// always build output record as M_THIST1. it will be saved as M_THIST2 later if needed.
		case M_THIST3:	// always build output record as M_THIST1. it will be saved as M_THIST3 later if needed.
			
			struct THistLogInfo* pTHInfo = (struct THistLogInfo*)pRecord->pRawRecord;

			pTHInfo->Addr		= pRecord->Addr;
			pTHInfo->SessionType	= pRecord->SessionType & SES_MASK_THIST;
			pTHInfo->SessionStart	= pRecord->SessionStart;
			pTHInfo->SessionTime	= pRecord->SessionTime;
			pTHInfo->BytesRcv	= pRecord->BytesRcv;
			pTHInfo->BytesSnt	= pRecord->BytesSnt;
			pTHInfo->FilesRcv	= pRecord->FilesRcv;
			pTHInfo->FilesSnt	= pRecord->FilesSnt;

			if(SourceMailer == M_BINKDOLD) pTHInfo->SessionType = Binkd2TMail(pTHInfo->SessionType);

//			*((uint32_t*)pTHInfo->StrIndex) = 0xFFFFFFFF;
//			memset(&(pTHInfo->Strings), 0, THIST_TEXT_SIZE);

			memset(&(pTHInfo->StrIndex), 0, THIST_TEXT_SIZE + 4);

			if(pRecord->pText && *(pRecord->pText))	strncpy(pTHInfo->Strings, pRecord->pText, THIST_TEXT_SIZE - 1);

			break;

		default:
			return 0;
	}

	if(target == M_THIST3) return fSaveTH1asTH3(fileOutHandle, pRecord->pRawRecord);
	if(target == M_THIST2) return fSaveTH1asTH2(fileOutHandle, pRecord->pRawRecord);

	write(fileOutHandle, pRecord->pRawRecord, SizeOfRecord);

#endif
	return SizeOfRecord;
}

#endif
	