/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef BINLOG_H
#define BINLOG_H

#ifndef _STDINT_H
#include <stdint.h>
#endif

#ifndef	_TIME_H
#include <time.h>
#endif

#ifndef ADDR_H
#include "addr.h"
#endif

// =========================================================================================== 

// Session values
// bit masks for History::SessionType, TMailOldInfo::SessionType, TMailNewInfo::SessionType
#define SES_IN     0x0001
#define SES_OUT    0x0002
#define SES_OK     0x0004
#define SES_PROT   0x0008
#define SES_LISTED 0x0010

#define SES_MASK_TMOLD 0x0007
#define SES_MASK_TMNEW 0x000F
#define SES_MASK_THIST 0x001F

// ====== T-Mail before 2603, Binkd ====== 

struct __attribute__((packed)) TMailOldInfo	// 28 bytes; disable alignment
{
	struct _addr Addr;
        uint32_t SessionStart;	// unix timestamp of session beginning
        uint32_t SessionTime;	// session duration in seconds 
        uint32_t BytesRcv;	// bytes received
        uint32_t BytesSnt;	// bytes sent
        uint8_t  FilesRcv;	// files receieved
        uint8_t  FilesSnt;	// files sent
        uint16_t SessionType;	// bit-masked status
};

// ====== T-Mail since 2603 ====== 

#define TMAIL_RESERVED_SIZE 64

struct __attribute__((packed)) TMailNewInfo	// 100 bytes; disabe alignment
{
	struct _addr Addr;
        uint32_t SessionStart;	// unix timestamp of session beginning
        uint32_t SessionTime;	// session duration in seconds 
        uint32_t BytesRcv;	// bytes received
        uint32_t BytesSnt;	// bytes sent
        uint8_t  FilesRcv;	// files receieved
        uint8_t  FilesSnt;	// files sent
        uint16_t SessionType;	// bit-masked status
        uint32_t pos1;		// position in t-mail.log, firt string for the session
        uint32_t pos2;		// position in t-mail.log, last string for the session
        char     reserved[TMAIL_RESERVED_SIZE];	// reserved space
};

// ====== T-Hist log ====== 

#define THIST_SIGNATURE_STRING	"HIST"
#define THIST_SIGNATURE		0x54534948
//#define THIST_SIGNATURE_VER	0x01

#define THIST_TEXT_SIZE 206

struct THistLogInfo			// 256 bytes 
{
	struct _addr Addr;
	uint64_t SessionStart;		// unix timestamp of the session beginning
	uint64_t BytesRcv;		// bytes received
	uint64_t BytesSnt;		// bytes sent
	uint32_t FilesRcv;		// files receieved
	uint32_t FilesSnt;		// files sent
	uint32_t SessionTime;		// session duration in seconds 
	uint16_t SessionType;		// bit-masked status
	uint8_t  StrIndex[4];		// indexes of strings in Strings[]
	char Strings[THIST_TEXT_SIZE]	;//1st C-string - ipaddr	- starts from Strings[0]
					// 2nd C-string - peer_name	- starts from Strings[StrIndex[0]]; not present if StrIndex[0] >= THIST_TEXT_SIZE
					// 3rd C-string - system_name	- starts from Strings[StrIndex[1]]; not present if StrIndex[1] >= THIST_TEXT_SIZE
					// 4th C-string - location	- starts from Strings[StrIndex[2]]; not present if StrIndex[2] >= THIST_TEXT_SIZE
					// 5th C-string - sysop_name	- starts from Strings[StrIndex[3]]; not present if StrIndex[3] >= THIST_TEXT_SIZE
};

// SessionType:
//  Bit 0 is on for incoming session					SES_IN
//  Bit 1 is on for outgoing session   					SES_OUT
//  Bit 2 is on if session was correctly terminated (not aborted)	SES_OK
//  Bit 3 is on if session was password protected			SES_PROT
//  Bit 4 is on if address is listed					SES_LISTEN

// ====== The Brake! ====== 

struct __attribute__((packed)) BrakeHeader	// disable alignment
{
        uint32_t SessionStart;	// unix timestamp of session beginning
        uint8_t  Code;
};

// BrakeHeader::Code values
//#define BRAKE_ANSWER 0
//#define BRAKE_DIAL   1
//#define BRAKE_TERM   2
//#define BRAKE_BBS    3
//#define BRAKE_EXT    4
#define BRAKE_IN     5
#define BRAKE_OUT    6
#define BRAKE_EMPTY  7
#define BRAKE_VER    254
#define BRAKE_VER_CHAR '\xFE'

struct __attribute__((packed)) BrakeSessionInfo		// 56 bytes; disable alignment
{
	struct _addr Addr;
        uint8_t  Type;
        uint8_t  Protocol;
        uint8_t  CRC;
        uint32_t SessionTime;	// session duration in seconds 
        uint32_t netSend;
	uint32_t netRecv;
	uint32_t xmSend;
	uint32_t xmRecv;
	uint32_t filesSend;
	uint32_t filesRecv;
        char     domain[17];
};

// BrakeSessionInfo::Type values
#define BRAKE_TYPE_FTS1  0
#define BRAKE_TYPE_WAZOO 1
#define BRAKE_TYPE_EMSI  2

// BrakeSessionInfo::Protocol values
#define BRAKE_PROT_ZMODEM 0
#define BRAKE_PROT_ZEDZAP 1
#define BRAKE_PROT_DIRZAP 2
#define BRAKE_PROT_HYDRA  3

// ====== Bink/+, FhMail ====== 

#define BINKP_SYSTEMNAME 32
#define BINKP_LOCATION   34

// based on my revese-engineering of the real log of FhMail
struct __attribute__((packed)) BinkSessionInfo		// 116 bytes; disable alignment
{
	struct _addr Addr;
        char     domain[16];
        uint32_t SessionStart;	// unix timestamp of session beginning
        uint32_t SessionEnd;	// unix timestamp of session end
        char     system[BINKP_SYSTEMNAME];
        char     location[BINKP_LOCATION];
        uint8_t	 protocol;
        uint16_t FilesSnt;
	uint16_t FilesRcv;
        uint8_t  SessionType;
        uint32_t BytesRcv;
        uint32_t BytesSnt;
        uint32_t Cost;
};

#define FHMAIL_PROT      0x01
#define FHMAIL_FREQ      0x02
#define FHMAIL_TIMELIMIT 0x04
#define FHMAIL_BADEMSI   0x08
#define FHMAIL_CPSGUARD  0x10

/*
struct __attribute__((packed)) FhMailSessionInfo	// disable alignment
{
        struct  _addr Addr;
        char    domain[16];
        time_t  SessionStart;
        time_t  SessionEnd;
        char    system[32];
        char    Location[30];
        uint16_t  RxAvCps,TxAvCps;
        char    protocol;
        uint16_t  FilesSnt,FilesRcv;
        uint8_t   SessionType;
        uint32_t   BytesRcv;
        uint32_t   BytesSnt;
        uint32_t   Cost;
};
*/

// ====== KittenMail ====== 

#define KITTEN_SIGNATURE 0xD51AFF04
#define KITTEN_VERSION   0x00000001

struct __attribute__((packed)) KittenSessionInfo	// 54 bytes; disable alignment
{
	struct _addr Addr;
        uint32_t SessionStart;		// unix timestamp
        uint32_t SessionEnd;            // unix timestamp
        uint32_t BytesSnt;
        uint32_t BytesRcv;
        uint32_t SendTime;
        uint32_t RecvTime;
        uint32_t OffsetLog;
        uint32_t OffsetEnd;
        uint32_t SessionType;
        uint8_t  reserved1[4];
        uint32_t FilesSnt;
        uint32_t FilesRcv;
        uint8_t  reserved2[8];
};

// bit masks for KittenSessionInfo::SessionType
#define KITTEN_DIR       0x0001
#define KITTEN_PROT      0x0002
#define KITTEN_CHAT      0x0004
#define KITTEN_ABORT     0x0008
#define KITTEN_FREQ      0x0010
#define KITTEN_CHATEN    0x0020
#define KITTEN_PROT_MASK 0x0F00
#define KITTEN_EXTENSION 0x1000

#define KITTEN_ZMODEM    0x0000
#define KITTEN_ZEDZAP    0x0100
#define KITTEN_UNDEF     0x0200
#define KITTEN_DIRZAP    0x0300
#define KITTEN_HYDRA     0x0600
#define KITTEN_RHYDRA    0x0700
#define KITTEN_XMODEM    0x0800
#define KITTEN_KMP       0x0F00

#define KITTEN_PROTOCOL_MASK 0x0F00

// ====== BinkleyTerm-XE ====== 

#define BTXE_SYSOPNAME  40
#define BTXE_SYSTEMNAME 40
#define BTXE_LOCATION   40
#define BTXE_PHONE      25
#define BTXE_MAILERNAME 40

struct __attribute__((packed)) BTXESessionInfo	// 313 bytes; disable alignment
{
        int16_t  Task;
        uint8_t  Direction;			// 1 - outgoing, 0 - incoming
        uint8_t  CallType;			// Mailer, BBS, fax
        uint8_t  SubClass;      		// Session protocol for mail connections, for example
        uint32_t SessionStart;			// unix timestamp
        uint32_t SessionTime;

	char     name[BTXE_SYSOPNAME];		// Sysop name for mailer connections, user name for BBS
	char     system[BTXE_SYSTEMNAME];	// System name for mailer connections
	char     location[BTXE_LOCATION];	// Location of remote
	char     phone[BTXE_PHONE];		// Phone number
	char     mailer[BTXE_MAILERNAME];	// Remote's mailer
	uint32_t FilesRcv;
	uint32_t FilesSnt;
	uint32_t BytesRcv;
	uint32_t BytesSnt;
	uint32_t CPSin;
	uint32_t CPSout;
	uint32_t CPSall;
	uint32_t Cost;
	uint32_t Speed;
	struct _addr Addr;			// Remote's main address
	uint32_t unused;
	uint8_t  Protected;			// Session was password protected
	uint8_t  Success;			// 0 - Call was completed; 1 - user-aborted at our side

	char padding[300-235];
};

// BTXESessionInfo::CallType values
#define BTXE_MAILER     0
#define BTXE_BBS        1
#define BTXE_FAX        2
#define BTXE_EXTMAIL    9

// BTXESessionInfo::SubClass values for mailer calls
#define BTXE_SC_FTS1     0
#define BTXE_SC_WAZOO    1
#define BTXE_SC_EMSI     2
#define BTXE_SC_FAILURE  9

// ====== FrontDoor, Internet Rex ====== 

#define FD_SYSTEMNAME 31
#define FD_LOCATION   37

struct __attribute__((packed)) FDSessionInfo	// 102 bytes; disable alignment
{
        uint16_t year;           /*1990 - xxxx*/
        uint16_t month;          /*1 - 12*/
        uint16_t day;            /*1 - 31*/
        uint16_t hour;           /*0 - 23*/
        uint16_t min;            /*0 - 59*/
        uint16_t sec;            /*0 - 59*/
	struct _addr Addr;
        char     system[FD_SYSTEMNAME];	// Remote system (Pascal-string)
        char     location[FD_LOCATION];	// Remote system location (Pascal-string)
        uint8_t  Flags;		// 0x01 - ReceivedEndOfBatchSignal OK
        uint8_t  task;		// Task that added the entry (C)
        uint16_t SessionTime;	// Seconds spent on-line
        uint32_t BytesRcv;	// Total received bytes
        uint32_t BytesSnt;	// Total sent bytes
        uint16_t Cost;		// Cost of session
};

// ============================== T-Hist History Record ====================================== 

#define HISTORY_TEXT_SIZE THIST_TEXT_SIZE+128		// 128 chars are reserved for diagnostic messages

struct History
{
	struct _addr Addr;
        time_t   SessionStart;	// unix timestamp of session beginning
        uint64_t BytesRcv;	// bytes received
        uint64_t BytesSnt;	// bytes sent
	unsigned int FilesRcv;	// files receieved
	unsigned int FilesSnt;	// files sent
        unsigned int SessionTime; // session duration in seconds 
        uint16_t SessionType;	// bit-masked status
	uint8_t* pRawRecord;	// address of the raw record that has been readed from file
	char*    pText;		// T-Hist place here the address of a string
	char     Text[HISTORY_TEXT_SIZE];
};

extern struct History Record;

// =========================================================================================== 

unsigned int DetermineMailerType(int, char*);

int fReadRecord(int, struct History*, unsigned int);

//#if defined(_T_HIST) || defined(_HISTCONV)
#if defined(_T_HIST) || defined(_HISTCONV)

// returns the number of bytes written
int fWriteSignature(int, unsigned int);

// returns the number of bytes written
int fWriteRecord(int, struct History*, unsigned int, unsigned int);

#endif

#endif