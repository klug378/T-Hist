#define PROG_VER "1.10.0"

/*
 * Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378
 * SPDX-License-Identifier: MIT
 */

#ifndef COMMON_H
#define COMMON_H

#if defined(__linux__)

  #if defined(__aarch64__)
    #define PROG_OS "Linux-arm64"
  #elif defined(__LP64__)
    #define PROG_OS "Linux-x86_64"
  #else
    #define PROG_OS "Linux-i686"
  #endif

  #define _MAX_PATH 1024

#elif defined(_WIN32)

  #if defined(__x86_64__)
    #define PROG_OS "Win64"
  #else
    #define PROG_OS "Win32"
  #endif

#endif

#define FULL_PROG_NAME PROG_NAME " " PROG_VER "/" PROG_OS
#define MY_SIGN " by Mikhail Markovskiy (klug) 2:5020/378"
#define MY_COPYRIGHT  "Copyright (c) 1996-2026 Mikhail Markovskiy (klug) 2:5020/378."
#define COMMON_HEADER " for Binkd, qico 0.60.2+, T-Mail, Argus, Internet Rex, FrontDoor,\nBink/+, FhMail, BinkleyTerm-XE, The Brake!, KittenMail, DVMmail, XMail32, BasicMail.\n" MY_COPYRIGHT "\n\n"
#define COMMON_HELP "\n\n  -h, --help, -help, -?    Show this help message\n\nIf no binary-log is specified, the ones from the configuration file will be processed.\nIf binary-logs are specified both in the command line and in the configuration file, they will be processed all.\n";


#if defined(_T_HIST) || defined(_LNKSTAT) || defined(_DMPHIST)

#define BUFF_LEN 	1024
#define BUFF_LEN_HALF	512

extern char strbuff[];

extern const char* const g_NullDevice;

extern const char* const g_CantOpen;
extern const char* const g_ReadError;
extern const char* const g_UnknownOption;
extern const char* const g_ConfigNotFound;
extern const char* const g_InvalidAddr;

void ConfigError(unsigned int, const char*);
char* Int32toStr(unsigned int, bool, bool, char*);
char* Int64toStr(uint64_t,     bool, bool, char*);

#if defined(_T_HIST) || defined(_LNKSTAT)

extern time_t g_StartProgramTimestamp;
extern struct tm g_StartProgramTM;

void PrepareFileName(const char*, char*, time_t);

#endif

#endif

#endif
