###############################################################################
#                                                                             #
#                      T-Hist configuration file sample                       #
#                                                                             #
###############################################################################
;
; Parameter names and their values are case-insensitive, with the exception of
; file names in Linux.
;
; Apostrophes in parameter descriptions are not elements of parameters or their
; values, but are used only to improve the readability.
;
; Comments can start with '#' and ';'.
;
; -----------------------------------------------------------------------------
;
; Configuration file consists of sections [COMMON] and [LINE].
; The [COMMON] section contains parameters common to all binary logs.
; The [LINE] section specifies the one binary log and parameters related only
; to this log.
;
; The [LINE] and [COMMON] directives can be set multiple times. Each new [LINE]
; directive specifies a new binary log. Each new [COMMON] directive continues
; the specifying of the common parameters.
;
; The 'History' and 'Name' parameters can be specified in the [LINE] section
; only. 
; The 'AdvancedCPS', 'BinkdAborted', 'BusyHist', 'CutHistory', 'SwapInOut' and
; 'TimeShift' parameters can be specified in both the [LINE] and [COMMON]
; sections.
; All other parameters can be specified in the [COMMON] section only.
;
; If a parameter can be specified in both the [COMMON] and [LINE] sections,
; then the value of this parameter specified in the [COMMON] section applies
; to those binary logs for which this parameter was not specified in the [LINE]
; section.
;

###############################################################################

[COMMON]     ; Start of the section with parameters common to all binary logs

; -----------------------------------------------------------------------------

; Output t-hist.out
;
; Name of the output file with graph and histograms of FTN-system loading.
; The parameter corresponds to the '-o' command-line option.
;
; Default value: 't-hist.out'.
;
; You can use format specifiers to substitute current date and time fields in
; the file name. Most format specifiers are matched to the strftime() function
; specifiers. Allowed specifiers and their values are:
;
;   %Y – year as a four-digit number (e.g. 2026);
;   %y – year as a number without a century (00 to 99);
;   %m – month as a decimal number (range 01 to 12);
;   %d – day of the month as a decimal number (range 01 to 31);
;   %F - equivalent to %Y-%m-%d, that is, the year, month and day of the
;        current date, separated by hyphens;
;   %f - like %F, but the year, month and day are taken from the value of the
;        'Date' parameter or the '-d' command-line option;
;        а из значения параметра 'Date' или опции командной строки '-d';
;   %j – day of the year as a decimal number (range 001 to 366);
;   %w – day of the week as a decimal, range 0 to 6, Sunday being 0;
;   %u – day of the week as a decimal, range 1 to 7, Monday being 1,
;        Sunday being 7;
;   %H – hour as a decimal number using a 24-hour clock (range 00 to 23);
;   %M – minute as a decimal number (range 00 to 59);
;   %S – second as a decimal number (range 00 to 60).
;   %% - '%' character.
;
; For example, if you specify
;
;   'Output /home/user/fido/t-hist-%Y-%m-%d.out'
;
; the file '/home/user/fido/t-hist-2026-10-15.out' will be created
; on October 15, 2026.
;
; If you precede the file name with a '+' character, the generated statistics
; will be appended to the end of the file if it already exists. For example:
;
;   'Output +/home/user/fido/t-hist.out'
;
; If you do not need a file with graphs and histograms, then you can use
; '/dev/null' as the file name in Linux and 'nul' in Windows.
;
; The 'Output' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; LinkStat t-hist.lnk
;
; Name of the output file with link statistics.
; The parameter corresponds to the '-l' command-line option.
;
; Default value: 't-hist.lnk'.
;
; The rules for specifying the link statistics file name are exactly the
; same as for the 'Output' parameter.
;
; The 'LinkStat' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; SessionStat t-hist.ses
;
; Name of the output file with session statistics.
; The parameter corresponds to the '-s' command-line option.
;
; Default value: 't-hist.ses'.
;
; The rules for specifying the session statistics file name are exactly the
; same as for the 'Output' parameter.
;
; The 'SessionStat' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; Date 15.10.2026
;
; Generate statistics for specified date.
; The parameter corresponds to the '-d' command-line option.
;
; Default value: current date.
;
; The date is specified in the format 'DD.MM.YYYY', where DD is the day,
; MM is the month, and YYYY is the year.
; Each of the date elements can be specified both in absolute value
; (positive numbers) and in relative value (negative numbers).
;
; Positive numbers mean the day, month or year of a calendar date.
; Negative numbers mean a shift to the past relative to the current day,
; month or year, respectively.
;
; If the date element is missing or equal to 0, the current day, month,
; or year is used.
;
; If the day number is greater than the number of days in a given month,
; the day number adjusts on the last last day in that month and a warning
; message is printed to stderr.
;
; Examples:
;
;   Date 15.10.2026     ; October 15, 2026.
;   Date 1.6            ; June 1 of the current year
;   Date 7..2026        ; 7th day of the current month 2026
;   Date 25             ; 25th day of current month and current year
;   Date 1.-1           ; first of previous month
;   Date 31.-1          ; last day of previous month
;   Date 40.-1          ; last day of previous month
;                       ; (automatic adjustment)
;   Date 20.-2          ; 20th day of the month before last
;   Date 0.0.0          ; current date
;   Date ..             ; current date
;   Date 0              ; current date
;   Date                ; current date
;   Date -1             ; yesterday
;   Date -2             ; day before yesterday
;   Date -100           ; 100 days before today
;
; The 'Date' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; Time 0-8
;
; Time interval (24 hours maximum) for which statistics will be generated.
; The parameter corresponds to the '-t' command-line option.
;
; Default value: '00:00:00-23:59:59'.
;
; The time interval is specified as 'hh:mm:ss-HH:MM:SS', where
;   hh:mm:ss is the start time of the statistics,
;   HH:MM:SS is the end time of the statistics.
; A hyphen '-' is placed between them (spaces are allowed: ' - ').
;
; If the start time is greater than or equal to the end time, then the time
; interval will start with the time hh:mm:ss of the previous day and end with
; the time HH:MM:SS of the day for which statistics are generated.
;
; The values of hours, minutes and seconds can be omitted. In this case,
; the value '0' will be substituted. Examples:
;
;   Time 0:30-7:30  ; 0:30:00 -  7:30:00
;   Time 0-8        ; 0:00:00 -  8:00:00
;   Time :30-7::59  ; 0:30:00 -  7:00:59
;   Time -8         ; 0:00:00 -  8:00:00
;   Time 1-         ; 1:00:00 - 23:59:59
;   Time -          ; 0:00:00 - 23:59:59
;   Time            ; 0:00:00 - 23:59:59
;   Time 23:30-7:30 ; from 23:30:00 of the date preceding the date of
;                   ; statistics, until  7:30:00 statistics date
;   Time 22-22      ; from 22:00:00 of the date preceding the date of
;                   ; statistics, until 22:00:00 statistics date
;   Time 0-0        ; 0:00:00 - 23:59:59
;   Time 0-24       ; 0:00:00 - 23:59:59
;
; Note 1. The length of the load graph and the range of the time interval for
; histograms are rounded to the nearest hour: the start time is round down to
; the beginning of the hour, the end time is round up to the beginning of the
; next hour. For example, for 'Time 0:30-7:30', the time axis of the graph
; and histograms will be from 0 to 8 hours.
;
; Note 2. The interval on the graph and histogram time axis can exceed the
; duration of the time interval specified by the 'Time' parameter. The duration
; of the graph in hours can only be: 1, 2, 3, 4, 6, 8, 12, 16 or 24 hours
; (divisors of the number 48). If the duration of the interval specified by the
; 'Time' parameter does not match any of these numbers, then the duration of
; the interval of the graph and histogram time axis will be the nearest allowed
; number that is not less than the specified interval.
;
; The 'Time' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; TimeShift 0
;
; Shift the start time of sessions read from the binary log by a given number
; of hours forward or backward.
; The parameter corresponds to the '-z' command-line option.
;
; Default value: 0
;
; The parameter allows you to adjust the start time of sessions if the
; statistics are shifted relative to real time intervals.
;
; Allowed values:
;
;   TimeShift <N>   ; shift the start time of each session by N hours
;                   ; (N can be negative)
;   TimeShift Auto  ; shift the start time of each session by the difference
;                   ; between local time and UTC which was at the time of the
;                   ; session
;   TimeShift       ; the same as 'TimeShift Auto'
;
; Use the 'TimeShift Auto' or 'TimeShift' without value, if the mailer writes
; UTC timestamps. (Such a mailer, for example, is qico 0.60.2+.)
;
; Note. The DmpHist utility does not take into account the 'TimeShift'
; parameter if it is present in the configuration file. It prints the start
; time of sessions exactly as it is stored in the binary log, without any
; adjustments.
;
; The 'TimeShift' parameter can be specified in both the [LINE] and [COMMON]
; sections.
; -----------------------------------------------------------------------------

; WideScreen Yes
;
; The parameter determines whether to use the wide-screen mode that allows
; to print lines longer than 80 characters.
; The parameter corresponds to the '-w' command-line option.
;
; Default value: 'Yes'.
;
; If the binary log contains text information about the FTN systems, or about
; the protocol of connection, or diagnostic messages (such mailers are:
; qico 0.60.2+, Internet Rex, FrontDoor, Bink/+, FhMail, BinkleyTerm-XE,
; KittenMail, The Brake!, some mailers with binary logs in the T-Mail new
; format, and mailers using binary logs of the native 'T-Hist' format of all
; versions), or if at least one of the parameters 'Addr' has a description,
; the text information about FTN systems from binary log or from descriptions
; in the 'Addr' parameters will be printed in the wide-screen mode to the right
; of the load graph and to the right of the tables with statistics.
; If both the text information from binary log and the description in the
; 'Addr' parameter exist for the address, then the information from binary log
; takes precedence.
;
; Allowed values:
;
;   WideScreen Yes      ; enable wide-screen mode with no limit of the length
;                       ; of printed lines
;   WideScreen No       ; disable wide-screen mode; the length of all printed
;                       ; lines will not exceed 80 characters
;   WideScreen <N>      ; enable wide-screen mode and set the length of printed
;                       ; lines to no more than N characters (N is a positive
;                       ; integer); if specify N < 80, wide-screen mode will
;                       ; be disabled
;   WideScreen          ; the same as 'WideScreen Yes'
;
; Note. Not all mailers store additional information in binary logs.
; For example, there is no such information in the binary logs of the Binkd
; mailer. If you do not use descriptions in the 'Addr' parameters, then the
; statistics for Binkd will be no more than 80 characters wide even in
; wide-screen mode.
;
; The 'WideScreen' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; Group Yes
;
; The parameter determines whether to print statistics for address groups and
; whether to print address groups on the load graph (see the 'Addr' parameter
; below for address groups).
; The parameter corresponds to the '-g' command-line option.
;
; Default value: 'Yes'.
;
; Allowed values:
; 
;   Group Yes           ; print groups on the graph and in the link statistics
;                       ;
;   Group No            ; do not print groups on the graph and in the link
;                       ; statistics
;   Group               ; the same as 'Group Yes'
;
; The 'Group' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; MiddLine Group
;
; The parameter determines whether to split rows on the load graph with
; horizontal lines. The parameter corresponds to the '-m' command-line option.
;
; Default value: 'No'.
;
; Allowed values:
;
;   MiddLine Yes        ; split all rows on the load graph with horizontal
;                       ; lines
;   MiddLine No         ; do not split rows
;                       ;
;   MiddLine Group      ; split only those rows that belong to different
;                       ; address groups
;                       
; The 'MiddLine' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; KeepAll Yes
;
; The parameter determines whether to print on the load graph and in the link
; statistics all addresses and address groups specified by the 'Addr'
; parameters, or only those with which there were sessions.
; The parameter corresponds to the '-k' command-line option.
;
; Default value: 'No'.
;
; Allowed values:
;
;   KeepAll Yes         ; print all addresses and address groups on the load
;                       ; graph and in the link statistics, even if there were
;                       ; no sessions with them
;   KeepAll No          ; print on the load graph and in the link statistics
;                       ; only those addresses and address groups with which
;                       ; there were sessions
;   KeepAll             ; the same as 'KeepAll Yes'
;
; The 'KeepAll' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; ShowValue Ses
;
; By default, after each line of the load graph, the number of sessions and the
; values of sent and received traffic are printed.
; полученного и переданного трафика. The 'ShowValue 'parameter allows to print
; the summary session time in minutes or average CPS instead of the number of
; sessions. The parameter corresponds to the '-s' command-line option.
;
; Allowed values:
;
;   ShowValue Ses       ; print number of sessions (default value)
;                       ;
;   ShowValue CPS       ; print average CPS
;                       ;
;   ShowValue Time      ; print the summary session time in minutes
;
; The 'ShowValue' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; BusyHist TIOPU$
;
; The parameter determines which histograms will be printed after the load graph.
; The parameter corresponds to the '-b' command-line option.
;
; Default value: 'Yes' (print all histograms).
;
; Allowed values:
;
;   BusyHist Yes        ; print all histograms
;                       ;
;   BusyHist No         ; do not print histograms
;                       ;
;   BusyHist            ; the same as 'BusyHist Yes'
;                       ;
;   BusyHist <mask>     ; print histograms specified by the <mask>;
;                       ; the mask is a string contains the following characters
;                       ; in any order:
;                       ;   T - histogram of all sessions (total load)
;                       ;   I - histogram of the incoming sessions
;                       ;   O - histogram of the outgoing sessions
;                       ;   P - histogram of the password protected sessions
;                       ;   U - histogram of the unprotected sessions
;                       ;   $ - do not print empty histograms
;                       ; The 'P' and 'U' characters are considered only for
;                       ; mailers that mark password protected sessions in the
;                       ; binary logs
;
; Note. Not all mailers mark password protected sessions in the binary logs.
; For mailers that do not mark password protected sessions, histograms of the
; password protected and unprotected sessions will not be print regardless of
; the value of the 'BusyHist' parameter.
;
; The 'BusyHist' parameter can be specified in both the [LINE] and [COMMON]
; sections.
; -----------------------------------------------------------------------------

; NoDrawEmpty Yes
;
; The parameter determines whether to mark on the load graph and take into
; account in histograms the empty sessions, that is, sessions with zero
; traffic. (The old parameter name is 'NoDrawZero'.)
; The parameter corresponds to the '-n' command-line option.
;
; Default value: 'No'.
;
; Allowed values:
;
;   NoDrawEmpty Yes     ; mark the empty sessions on the load graph and take
;                       ; into account in histograms
;   NoDrawEmpty No      ; do not mark the empty sessions on the load graph and
;                       ; do not take into account in histograms
;   NoDrawEmpty         ; the same as 'NoDrawEmpty Yes'
;
; The 'NoDrawEmpty' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; ProtectSummary Yes
;
; The parameter determines whether to print information on password protected
; sessions and unprotected sessions in the summary information at the bottom of
; the statistics. The parameter corresponds to the '-p' command-line option.
;
; Default value: 'No'.
;
; Allowed values:
;
;   ProtectSummary Yes  ; print information on password protected sessions and
;                       ; unprotected sessions
;   ProtectSummary No   ; do not print information on password protected
;                       ; sessions and unprotected sessions
;   ProtectSummary      ; the same as 'ProtectSummary Yes'
;
; The value of the parameter is taken into account only if the formats of all
; processed binary logs allow marking password-protected sessions.
; If the format of at least one of the processed binary logs does not support
; such marking, then the summary information on password protected sessions and
; unprotected sessions will not be printed regardless of the value of the
; 'ProtectSummary' parameter. In particular, this applies to binary logs of the
; Binkd mailer (logs of the T-Mail old format).
;
; The 'ProtectSummary' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; DecimalUnits No
;
; The parameter determines whether to use units based on decimal powers
; (kB, MB, GB) or based on binary powers (KiB, MiB, GiB) when printing traffic
; values. The parameter corresponds to the '-r' command-line option.
;
; Default value: 'No'.
;
; Allowed values:
;
;   DecimalUnits Yes    ; use decimal units:
;                       ;   kB  - 1,000 bytes
;                       ;   MB  - 1,000,000 bytes
;                       ;   GB  - 1,000,000,000 bytes
;   DecimalUnits No     ; use binary units:
;                       ;   KiB - 1,024 bytes
;                       ;   MiB - 1,048,576 bytes
;                       ;   GiB - 1,073,741,824 bytes
;   DecimalUnits        ; the same as 'DecimalUnits Yes'
;
; In order to keep right formatting, the designations after traffic values in
; the statistics is a single-letter (K, M, G). After the summary information,
; a decryption is printed whether they mean binary units (KiB, MiB, GiB) or
; decimal (kB, MB, GB).
;
; The 'DecimalUnits' parameter can be specified in the [COMMON] section only.
; -----------------------------------------------------------------------------

; AdvancedCPS Yes
;
; The parameter determines how to calculate the average CPS (Chars Per Second,
; which is equivalent to bytes/s).
;
; Default value: 'Yes'.
;
; Allowed values:
;
;   AdvancedCPS Yes     ; from the duration of each non-empty session (session
;                       ; with non-zero traffic), the average duration of empty
;                       ; sessions (with zero traffic) for a given address or
;                       ; address group is subtracted, and then the traffic
;                       ; value is divided by the sum of the adjusted durations
;                       ; of non-empty sessions
;                       ;
;   AdvancedCPS No      ; duration of sessions is not adjusted before
;                       ; calculating CPS
;                       ;
;   AdvancedCPS         ; the same as 'AdvancedCPS Yes'
;
; The 'AdvancedCPS' parameter can be specified in both the [LINE] and [COMMON]
; sections.
; -----------------------------------------------------------------------------

; SwapInOut No
;
; The parameter allows you to fix the situation when the marks of incoming and
; outgoing sessions are inverted (incoming are marked as outgoing, and outgoing
; marked as incoming). In particular, this applies to Binkd mailer binary logs.
;
; Default value: 'No'.
;
; Allowed values:
;
;   SwapInOut Yes       ; incoming sessions are considered outgoing and
;                       ; outgoing sessions are considered incoming
;   SwapInOut No        ; do not invert session direction
;                       ;
;   SwapInOut           ; the same as 'SwapInOut Yes'
;
; The 'SwapInOut' parameter can be specified in both the [LINE] and [COMMON]
; sections.
; -----------------------------------------------------------------------------

; BinkdAborted In
;
; Binkd mailer binary log does not contain information about direction for
; aborted sessions. The 'BinkdAborted' paramter determines whether aborted
; sessions are considered incoming or outgoing.
;
; Default value: 'In'.
;
; Allowed values:
;
;   BinkdAborted In     ; all aborted sessions are considered incoming
;                       ;
;   BinkdAborted Out    ; all aborted sessions are considered outgoing
;
; The value of the parameter is taken into account only when processing binary
; logs of the Binkd mailer. The paramete is ignored for all other supported
; binary log formats.
;
; The 'BinkdAborted' parameter can be specified in both the [LINE] and [COMMON]
; sections.
; -----------------------------------------------------------------------------

; CutHistory 7
;
; The parameter determines whether to truncate the binary log after statistics
; generated.
;
; Default value: 0 (do not truncate the binary log).
;
; The value of the parameter is a non-negative integer that specifies the
; number of days (including the current day), the data for which will be
; preserved in the binary log after truncating. For example:
;
;   CutHistory 0  ; do not truncate the binary log
;                 ;
;   CutHistory 1  ; truncate the binary log, preserving records for current day
;                 ; 
;   CutHistory 2  ; truncate the binary log, preserving records for current and
;                 ; previous days (yesterday and today)
;   CutHistory 3  ; truncate the binary log, preserving records for the last
;                 ; three days (the day before yesterday, yesterday and today)
;   CutHistory 30 ; truncate the binary log, preserving records for the last
;                 ; 30 days, including the current day
;
; The ability to truncate the binary log is implemented for logs of the
; following formats/mailers: Binkd binary logs, T-Mail binary logs of old and
; new formats, KittenMail binary logs and binary logs of all versions of the
; native T-Hist format. Other supported formats are not truncated, and the
; 'CutHistory' parameter is ignored.
;
; The 'CutHistory' parameter can be specified in both the [LINE] and [COMMON]
; sections.

###############################################################################

[LINE]           ; Start of the section with parameters for the 1st binary log

; -----------------------------------------------------------------------------

History /var/log/fido/binlog.dat,2,2

; The 'History' parameter specifies the binary log to be processed.
; This parameter must be present in each [LINE] section, and only once.
;
; Parameter format:
;
;   History <binary_log>[,<N>[,<M>]]
;
; Here <binary_log> is the name of the binary log file for processing,
;      <N> и <M>    are non-negative integers or is empty.
;
; Commas and numbers must appear immediately after the filename without spaces.
; A space, tab, or comment terminates the parameter.
;
; The optional numbers N and M specify the maximum number of simultaneous
; incoming (N) and outgoing (M) sessions. These values are needed to calculate
; the percentage of the FTN system load and to scale histograms. The ability
; to make multiple sessions simultaneously is typical for IP mailers.
;
; If there is no comma after the name of the binary log (and therefore there
; are no numbers N and M), then it is considered that there are no simultaneous
; sessions, the percentage of load is not adjusted, the histograms are not
; scaled. The absence of simultaneous sessions is typical for modem lines.
;
; If there is a comma after the binary log name, then it is considered that
; simultaneous sessions are possible. In this case, if any of the numbers
; (or both) is missing, then instead of the missing number, the default is one
; (not zero!).
;
; Examples:
;
;   History binlog.dat     ; no simultaneous sessions (typical for modem lines)
;                          ;
;   History binlog.dat,1,1 ; no more than 1 incoming and no more than 
;                          ; 1 outgoing can be held simultaneously
;   History binlog.dat,2,4 ; no more than 2 incoming and no more than 
;                          ; 4 outgoing can be held simultaneously
;   History binlog.dat,2   ; no more than 2 incoming and no more than 
;                          ; 1 outgoing can be held simultaneously
;   History binlog.dat,,4  ; no more than 1 incoming and no more than 
;                          ; 4 outgoing can be held simultaneously
;   History binlog.dat,    ; the same as 'History binlog.dat,1,1'
;                          ;
;   History binlog.dat,,   ; the same as 'History binlog.dat,1,1'
;                          
; One of the two numbers can be explicitly set to zero. In this case, it is
; considered that there are no corresponding sessions at all. If the number of
; incoming sessions is set to zero, then all sessions in the binary log will be
; considered outgoing regardless of their actual direction. Similarly, if the
; number of outgoing sessions is set to zero, then all sessions in the binary
; log will be considered incoming. If you set both numbers to zero, the program
; will report an error and exit.
;
; Examples:
;
;   History binlog.dat,0,4 ; there are no incoming sessions, and no more than
;                          ; 4 outgoing sessions simultaneously
;   History binlog.dat,2,0 ; there are no outgoing sessions, and no more than
;                          ; 2 incoming sessions simultaneously
;   History binlog.dat,0   ; the same as 'History binlog.dat,0,1'
;                          ; 
;   History binlog.dat,,0  ; the same as 'History binlog.dat,1,0'
;                          ; 
;   History binlog.dat,0,0 ; error
;
; Note 1. Due to the peculiarities of the Binkd binary logs, when specifying
; them, it is obligatory to specify at least one comma after the file name.
; This is the only way T-Hist can distinguish the Binkd binary log from the
; binary logs of other mailers that using the log format of older versions
; of T-Mail.
;
; Note 2. For binary logs of FrontDoor, Bink/+, BinkleyTerm-XE, FhMail,
; Internet Rex, KittenMail и The Brake!, the N and M values are ignored,
; the load percentage is not adjusted, the histograms are not scaled.
;
; The 'History' parameter can be specified in the [LINE] section only.
; -----------------------------------------------------------------------------

; Name "The first line"
; 
; The parameter specifies the text string that will be printed before the
; session table and before the histograms for this binary log.
;
; Default value:
;
;   - an empty string if only one binary log is processed;
;
;   - string "Line N," if several binary logs are processed, where N is the
;     sequence number of the section [LINE] in the configuration file.
;
; The 'Name' parameter can be specified in the [LINE] section only.

###############################################################################

;[LINE]         ; Start of the section with parameters for the 2nd binary log

; -----------------------------------------------------------------------------

; History /var/log/fido/binkd.sts,2,2
;		        ; binary log of Binkd mailer that simultaneously hold no more
;               ; than 2 incoming and no more than 2 outgoing sessions
;
; Name "Binkd line"
;
; SwapInOut Yes ; for this binary log, the marks of incoming and outgoing
;               ; sessions should be swapped
;
; BinkdAborted Out
;               ; for this binary log, aborted sessions are considered outgoing
;
; BusyHist TIO$ ; for this binary log, build only non-empty histograms:
;               ; total load, incoming sessions, outgoing sessions
;
; CutHistory 30 ; for this binary log, truncate it after the processing,
;               ; preserving records for the last 30 days, including
;               ; the current day

###############################################################################

;[LINE]         ; Start of the section with parameters for the 3rd binary log

; -----------------------------------------------------------------------------

; History /var/log/fido/qico-binlog
;
; Name "qico line"
;
; TimeShift Auto
;               ; for this binary log, shift the start time of each session by
;               ; the difference between local time and UTC which was at the
;               ; time of the session
;
; BusyHist TIOPU$
;               ; for this binary log, build all non-empty histograms
;
; CutHistory 7  ; for this binary log, truncate it after the processing,
;               ; preserving records for the last 7 days

###############################################################################

[COMMON]        ; Continuation of the section with parameters common to all
                ; binary logs

; -----------------------------------------------------------------------------

; FTN addresses for which statistics are generated are specified using the
; 'Addr' parameters and the '-a' command-line options. Parameter format:
;
; Addr <address> ["<description>"]
;
; Here <address>     - FTN addresses '<Zone>:<Net>/<Node>.<Point>'
;		       or the name of one of the predefined groups (see below)
;
;      <description> - optional text string describing the address, which can
;                      be displayed to the right of the table row and the graph
;                      row in widescreen mode
; For example:
;
; Addr 2:5020/378.0 "My address"
;
; Each of the address fields <Zone>, <Net>, <Node>, <Point> is either
; an integer from 0 to 32767 inclusive, a wildcard '*', or empty.
;
; 'Addr 'parameters can be reused, but only in the [COMMON] section.
;
; -----------------------------------------------------------------------------
;
; Using at least one wildcard '*' when specifying an address makes that address
; a group. For each address from the binary log that corresponds to at least
; one specified group, a line in the link table  and a graph row will be
; created. Also, sessions with this address will be taken into account in group
; statistics for this group in the group table and in the graph for groups.
;
; Any of the <Zone>, <Net>, <Node>, <Point> fields can be empty. Missing fields
; are automatically replaced with wildcards '*'. Examples:
;
; ###   specified   ###   will be used   ###
;
; Addr 2:5020/378    ; Addr 2:5020/378.*
; Addr 2:5020        ; Addr 2:5020/*.*
; Addr 2:            ; Addr 2:*/*.*
; Addr 2:5020.378    ; Addr 2:5020/*.378
; Addr 2:/378        ; Addr 2:*/378.*
; Addr 2:/.378       ; Addr 2:*/*.378
; Addr 2:.378        ; Addr 2:*/*.378
; Addr :5020/378     ; Addr *:5020/378.*
; Addr :5020.378     ; Addr *:5020/*.378
; Addr :5020         ; Addr *:5020/*.*
; Addr 5020/         ; Addr *:5020/*.*
; Addr 5020/378      ; Addr *:5020/378.*
; Addr 5020.378      ; Addr *:*/5020.378
; Addr /378.0        ; Addr *:*/378.0
; Addr 378.0         ; Addr *:*/378.0
; Addr 378           ; Addr *:*/378.*
; Addr :/.           ; Addr *:*/*.*
; Addr :/            ; Addr *:*/*.*
; Addr :.            ; Addr *:*/*.*
; Addr /.            ; Addr *:*/*.*
; Addr :             ; Addr *:*/*.*
; Addr /             ; Addr *:*/*.*
; Addr .             ; Addr *:*/*.*
; Addr               ; Addr *:*/*.*
;
; -----------------------------------------------------------------------------
;
; There are predefined address and address groups that can be used in the
; 'Addr' parameters and '-a' command-line options:
;
; Addr All           ; the same as 'Addr *:*/*.*', that is, group to which all
;                    ; sessions (both successful and unsuccessful) with
;                    ; any addresses belong
;                    
; Addr Failed        ; group to which all unsuccessful sessions (aborted;
;                    ; with failed handshake; terminated due to any error) with
;                    ; any addresses belong
;                    
; Addr Normal        ; group to which all successful sessions with
;                    ; any addresses belong
;
;      Union of the groups 'Failed' and 'Normal' gives the group 'All'.
;
; Addr Protected     ; group to which all password-protected sessions with
;                    ; any addresses belong
;
; Addr Unprotected   ; group to which all unprotected sessions with
;                    ; any addresses belong
;
;      Union of the groups 'Protected' and 'Unprotected' gives the group 'All'.
; 
; Addr Listed        ; group to which all sessions with any listed addresses
;                    ; belong (that is, sessions with addresses present in the
;                    ; in the nodelists specified in the mailer configuration)
;
; Addr Unlisted      ; group to which all sessions with any unlisted addresses
;                    ; belong
;
;      Union of the groups 'Listed' and 'Unlisted' gives the group 'All'.
;
; 
; Addr Unresolved    ; the same as 'Addr 0:0/0.0', that is, any session,
; Addr Undefined     ; failed at handshake stage before the FTN address was
; Addr Unknown       ; resolved
; Addr None          ; 
;
; The 'Failed' group includes 'Unresolved'/'Undefined'/'Unknown'/'None'.
;
;
; The 'Protected' and 'Unprotected' groups are taken into account when
; generating statistics only if the formats of all processed binary logs allow
; marking password-protected sessions. If at least one of the processed binary
; logs does not have this ability, the 'Protected' and 'Unprotected' groups
; are ignored.
;
; The 'Listed' and 'Unlisted' groups are taken into account when generating
; statistics only if the formats of all processed binary logs allow marking
; sessions with listed addresses. If at least one of the processed binary logs
; does not have this ability, the 'Listed' and 'Unlisted' groups are ignored.
;
; -----------------------------------------------------------------------------
;
; You can exclude specific addresses and address groups from statistics.
; To do this, you need to put the '!' before the address. Examples:
;
; Addr !2:5020/378.1 ; exclude address 2:5020/378.1
;                    ;
; Addr !2:5020/378   ; exclude address group 2:5020/378.*
;                    ;
; Addr !2:*/9999.*   ; exclude address group 2:*/9999.*
;                    ;
; Addr !Unresolved   ; exclude address 0:0/0.0, which corresponds to sessions
;                    ; that failed at the handshake stage before the
;                    ; FTN address was resolved
;                    ;
; Addr !Failed       ; exclude all unsuccessful sessions, both with resolved
;                    ; addresses and with unresolved addresses
;
; -----------------------------------------------------------------------------
;
; Order of specifying addresses using 'Addr 'parameters is not important.
; Regardless of the order in which addresses and address groups are specified,
; when generating statistics, they will be sorted from less general to more
; general. Excluded addresses and address groups will be placed at the top of
; the list. Duplicates of the same addresses will be ignored.
;
; During the statistics generating for each session read from the binary log,
; a sorted list of addresses is browsed from beginning to end. If the address
; matches the one excluded from the statistics, the browsing will stop and
; the session will be ignored. Otherwise, for each address specified by the
; 'Addr' parameters or the '-a' command-line options, with which the address
; read from the binary log will match, information about the session will be
; added. After matching the non-excluded address, the process is not
; interrupted, and the list of addresses continues to be browsed to the end.
; This allows you to take into account the processed session in several group
; statistics at once. 
;
; -----------------------------------------------------------------------------
;
; If neither the configuration file nor the command-line options specify any
; addresses, then the default group 'Addr All' (the same as 'Addr *:*/*.*')
; will be used.
;
; -----------------------------------------------------------------------------

Addr All
Addr Failed

###############################################################################
#                                                                             #
#                     End of the T-Hist configuration file                    #
#                                                                             #
###############################################################################
