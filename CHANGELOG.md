[CHANGELOG на русском языке](CHANGELOG-ru.md)

# Changelog of new T-Hist and related utilities

#### Terms used in this document

- The term `old versions` means `T-Hist` `0.30.alpha7` from 2003 and earlier versions of the utility, and the term `new versions` means versions `1.x.x`.

- The term `parameter` means parameter in the configuration file.

- The terms `group`, `group of addresses` means an address defined in the `Addr` parameter or in the `-a` command-line option with at least one wildcard char `*`.

## [1.11.0] - 2027-01-01

#### Added

- Added new predefined groups of addresses:

  - `Addr Normal` – group to which all successful sessions with any addresses belong

    (union of the groups `Normal` and `Failed` gives the group `All`);

  - `Addr Protected` – group to which all password-protected sessions with any addresses belong;

  - `Addr Unprotected` – group to which all unprotected sessions with any addresses belong

    (union of the groups `Protected` and `Unprotected` gives the group `All`);

  - `Addr Listed` – group to which all sessions with any listed addresses belong (that is, sessions with addresses present in the in the nodelists
    specified in the mailer configuration);

  - `Addr Unlisted` – group to which all sessions with any unlisted addresses belong

    (union of the groups `Listed` and `Unlisted` gives the group `All`).

  The `Protected` and `Unprotected` groups are taken into account when generating statistics only if the formats of all processed binary logs allow marking
  password-protected sessions. If at least one of the processed binary logs does not have this ability, the `Protected` and `Unprotected` groups are ignored,
  which is reported in `stderr`. In particular, these groups are ignored for the binary logs of Binkd mailer.

  The `Listed` and `Unlisted` groups are taken into account when generating statistics only if the formats of all processed binary logs allow marking sessions
  with listed addresses. So far, only binary logs of the native `T-Hist` format contain such marks (a binary log of this format is used in the qico 0.60.2+ mailer).
  If at least one of the processed binary logs does not have this ability, the `Listed` and `Unlisted` groups are ignored, which is reported in `stderr`.

#### Changed

- Sessions with an unresolved FTN-address due to handshake failure are set to the status `Aborted`/`Failed` and the statuses `Listed` and `Password protected` are reset
  regardless of how these statuses are stored in the binary log. This change does not affect the `DmpHist` utility. It prints the sessions status bits exactly as
  they are stored in the binary log.

## [1.10.0] - 2026-12-24

#### Added

- The sample configuration file [t-hist.ctl](./doc/t-hist.ctl) has been added with a detailed description of all parameters **in English**.
  The sample configuration file with a detailed description of all parameters **in Russian** has been renamed to [t-hist-ru.ctl](./doc/t-hist-ru.ctl).

#### Fixed

- Fixed an issue when truncating a binary log of the 3rd version of the native `T-Hist` format (if a non-zero `CutHistory` parameter is specified).
  Records preserving in the binary log after truncating were one byte shorter, and were considered incorrect at next log processing.

## [1.9.0] - 2026-11-09

#### Changed

- When sorting addresses, network numbers within each group are now ordered lexicographically. For example, the addresses `2:203/*` in the statistics will precede
  the addresses `2:50/*`. (In previous versions, network numbers were ordered as integers, so addresses `2:50/*` preceded the addresses`2:203/*`.)

## [1.8.4] - 2026-11-05

#### Added

- Two new specifiers have been added to format specifiers that allow you to substitute date and time fields in file names (for `T-Hist`: in the `Output`,
  `LinkStat`, `SessionStat` parameters and corresponding command-line options `-o`, `-l`, `-e`; for `LnkStat`: in the `-o` option):

  - `%F` – equivalent to `%Y-%m-%d`, that is, the year, month and day of the current date, separated by hyphens;
  - `%f` – like `%F`, but the year, month and day in `T-Hist` are taken from the value of the `Date` parameter or the `-d` option, and in `LnkStat` from the date
    of the oldest session taken into account in the statistics.

## [1.8.3] - 2026-10-31

#### Added

- `T-Hist` now has the `-p` command-line option that matches the `ProtectSummary` parameter. The option has the following values:

  - `-p`, `-p+` – as `ProtectSummary Yes`;
  - `-p-`   – as `ProtectSummary No`.

- Added the file [T-HIST-ru.html](./doc/T-HIST-ru.html) to the [doc](./doc) directory with a full description of the current version of `T-Hist` and related utilities.
  The file is automatically generated from [T-HIST-ru.md](./doc/T-HIST-ru.md).

#### Changed

- Linux executables with static libraries are compressed by [UPX](https://upx.github.io) 5.2.1 executable packer. (Previous versions were compressed by UPX 4.2.4.)

#### Fixed

- Fixed typos in documentation.

## [1.8.2] - 2026-10-24

#### Added

- Added the file [T-HIST-ru.md](./doc/T-HIST-ru.md) to the [doc](./doc) directory with a full description of the current version of `T-Hist` and related utilities
  (so far only in Russian).

- Added the ability to prevent utilities from reading the `t-hist.ctl` configuration file even if it is present in the current directory. To do this,
  use the command-line option `-c` with an empty value or with the value `-`. For example,

  ```text
  t-hist  /var/log/fido/binlog.dat -с
  lnkstat /var/log/fido/binlog.dat -с-
  dmphist -c /var/log/fido/binlog1.dat /var/log/fido/binlog2.dat
  ```

  Here the utilities will process the specified binary log (logs), ignoring the configuration file and using the default parameter values.

  In fact, when the `-c` option is empty, the Linux versions of the utilities will refer to `/dev/null` when reading the configuration file,
  and the Windows versions to `nul`.

- Similarly, you can prevent `T-Hist` from creating any of the output statistics files using the empty command-line options `-o`, `-l`, `-e`
  or, equivalently, `-o-`, `-l-`, `-e-`:

  - `-o`, `-o-` – do not create a file with a load graph and histograms (by default, this is the `t-hist.out` file);
  - `-l`, `-l-` – do not create a file with link statistics (by default, this is the `t-hist.lnk` file);
  - `-e`, `-e-` – do not create a file with session statistics (by default, this is the `t-hist.ses` file).

  Like with the `-c` option, when it is not allowed to create an output file, Linux versions of `T-Hist` write the corresponding statistics to `/dev/null`,
  and Windows versions to `nul`.

  Examples:

  - create session statistics and load graph with histograms for all binary logs specified in the `t-hist.ctl` configuration file, but do not create link statistics:
    ```text
    t-hist -l
    ```
  - without using the configuration file, create for the specified binary log for the current day only link statistics without a load graph and without session statistics:
    ```text
    t-hist /var/log/fido/binlog.dat -с -o -e
    ```

  In the last example, the result of `T-Hist` will be completely similar to the result of `LnkStat` with following options:

  ```text
  lnkstat /var/log/fido/binlog.dat -с -b0
  ```

  Here the option `-b0` (or simply `-b`) force `LnkStat` to start statistics from the beginning of the current day.

#### Changed

- Descriptions of command-line options in help for all utilities are updated. For help, use any of the options `-h`, `--help`, `-help`, `-?`.

- Small changes in the design of statistics and information messages.

- The `HistConv` utility, if there is no target format specified, converts the binary log to the 3rd version of the native `T-Hist` format (the previous versions
  have convert it to the second version of the format).

#### Fixed

- Fixed typos in the sample configuration file [t-hist.ctl](./doc/t-hist.ctl).

## [1.8.1] - 2026-10-16

#### Added

- Addresses with the `Listed` status are marked in the link statistics table for binary logs of the native `T-Hist` format of all versions. For binary logs of
  other formats, the `Listed` addresses are not marked.

#### Changed

- The columns width and the formatting of the link statistics table header have changed so that the `Listed` address marks can be printed.

- The columns width and the formatting of the table header created by the `LnkStat` utility have changed.

- Improved algorithm for printing addresses longer than 15 characters in the tables.

- In the link statistics, a comment for the `Unresolved` address is not printed if other addresses do not have text information.

## [1.8.0] - 2026-10-14

The binary log of the native `T-Hist` format (3rd version) is used in the qico mailer version 0.60.2 ([GitHub](https://github.com/glasslike/qico))
by Alexey Matrosov (2:203/910). You can use `T-Hist` to get statistics for this mailer.

#### Added

- The sample configuration file [t-hist.ctl](./doc/t-hist.ctl) has been added with a detailed description of all parameters corresponding to the current state
  of the project (so far only in Russian).

- Added predefined names of addresses and groups of addresses that can be used in the `Addr` parameters and in the `-a` command-line options
  (names are case-insensitive):

  - `Addr All` – as `Addr *:*/*.*`, a group covering all sessions (both successful and unsuccessful) with all addresses;

  - `Addr Failed` – like `Addr All`, but only for unsuccessful sessions (with failed handshake, aborted or ended due to any error) with any addresses;

  - `Addr Unresolved`, `Addr Undefined`, `Addr Unknown`, `Addr None` – as `Addr 0:0/0.0`, an any session that fails at the handshake stage before the FTN-address
    is resolved.

  The `Failed` group includes `Unresolved` / `Undefined` / `Unknown` / `None`.

  To get statistics only on unsuccessful sessions (aborted sessions with resolved addresses and sessions with an address unresolved due to a failed handshake),
  use the single parameter `Addr Failed` in the configuration file or the single command-line option `-afailed` when working without a configuration file.

  Add `Addr Failed` to the other `Addr` parameters in the configuration file to get the total statistics of failed sessions as part of the overall statistics
  for all sessions. The simplest option is:

  ```
  Addr All
  Addr Failed
  ```

  If, on the contrary, you want to exclude all failed sessions from statistics, use:

  ```
  Addr !Failed
  Addr All
  ```

  The order of the `Addr` parameters is not important.

- Created patch for Binkd to add support for the 3rd version of `T-Hist` binary log format. The patch is located in the [binkd_patch](./binkd_patch) directory.
  For more information, see [BINKD-PATCH.md](./binkd_patch/BINKD-PATCH.md).

#### Changed

- During the development of new versions of `T-Hist`, address processing rules and statistics generation algorithms have changed so much that the difference
  in the use of the characters `*` and `#` in the `Addr` parameters and in the `-a` command-line options has disappeared. Therefore, now the characters `*` and
  `#` are considered equivalent when specifying addresses. Using any of them makes the address a group that generates a separate line on the graph and in the
  link statistics for each specific FTN-address (this previously provided the `#` character), and creates a summary line in the graph and in the group statistics
  for all addresses belonging to this group (this previously provided the `*` character).

  To keep compatibility with previous versions, the `#` character will continue to be processed correctly when parsing addresses, so you do not need to change
  anything in the configuration files. But it is recommended to use the `*` character when specifying addresses groups, since it has the obvious meaning of
  a wildcard character.

- The `Group` parameter now defaults to `Yes` (previous versions had `No`). If you do not need group statistics, specify `Group No` in the configuration file
  or use the `-g-` command-line option.

- The parameter name `NoDrawZero` has been changed to `NoDrawEmpty`, which is more consistent with the meaning of the parameter. To keep compatibility
  with previous versions, the old parameter name `NoDrawZero` will continue to be processed correctly. But it is recommended to use the new name `NoDrawEmpty`.

- The `TimeShift` parameter can now be used without specifying any value. In this case, the value `TimeShift Auto` will be used.

#### Removed

- When processing the binary logs of The Brake! statistics on the periods of answering calls, dialing numbers, terminal operation, BBS calls and external
  programs runs are no longer generated. Statistics are created only for session records. All other events are skipped.

- The `BrakeSesStat` parameter is deprecated and ignored when reading the configuration file.

## [1.7.0] - 2026-10-10

Attention users of The Brake! mailer (if there are still such users). This is the latest version of `T-Hist`, creating for The Brake! mailer statistics
on the periods of answering calls, dialing numbers, terminal operation, BBS calls and external programs runs. Starting with the following versions,
in the binary logs of The Brake! mailer only session records will be processed. All other events will be skipped.

#### Added

- Sessions that ended unsuccessfully due to handshake fail are now displayed in statistics if the mailer writes information about such sessions to a binary log.
  Technically, if the handshake failed, then the FTN-address is unresolved, and the address `0:0/0.0` is written to the log. Until now, `T-Hist` has skipped records
  with this address, although it is wrong. Waiting for handshake completion can be lengthy. A session with failed handshake can last a noticeable time before the
  connection is broken. But this time has not yet been displayed in the statistics and has not been taken into account when calculating the load of the FTN-system.

  Now unsuccessful sessions with an unresolved address are printed in the session table, in the last line of the link table, in the last line of the graph,
  and their duration is taken into account when building histograms. For better readability of statistics, `T-Hist` and `LnkStat` instead of `0:0/0.0` print
  the word `Unresolved` as the address. The `DmpHist` utility does not make such a replacement and prints `0:0/0.0`.

  If you do not want to see such sessions in the statistics, then exclude the address `0:0/0.0` from processing:

  `Addr !0:0/0.0`

- When specifying addresses in the `Addr` parameters, you can omit address fields. Missing fields will be replaced with macro `#`.

- `T-Hist` and `LnkStat` utilities now have the `-a` command-line option that matches the `Addr` parameter. The option can be specified multiple times.
  The rules for specifying addresses are the same as for the `Addr` parameter, including the ability to specify a description of the address.

  If the configuration file is specified explicitly using the `-c` command-line option, or there is a configuration file with default name `t-hist.ctl` in the
  current directory, the addresses specified by the `-a` options will be added to the addresses from the `Addr` parameters of the configuration file.
  If the configuration file is not specified explicitly and no file with default name `t-hist.ctl` is found, but binary log (logs) is specified in the command line,
  then statistics will be generated only for the addresses specified by the `-a` options.

- Time intervals longer than 23 hours 59 minutes 59 seconds are now displayed as: number of days, number of hours, number of minutes. Such time intervals
  in daily statistics may appear when calculating the total duration of sessions on high-load FTN-nodes that support several parallel connections.
  Also, large total sessions durations can be in the multi-day statistics generated by the `LnkStat` utility.

- Developed and fully supported by the all utilities the 3rd version of the 64-bit native `T-Hist` format of binary logs (`T-Hist` format, version 3). Possessing
  all the advantages of the 2nd version of the format, the 3rd version allows checking the integrity of the binary log due to the checksum of each record.
  This allows mailer to fix situations where the previous record was not completely saved to the binary log due to a program crash or for some other reason.
  At the next start, the mailer can check the last record in the log, and if it is invalid, then delete it by going to the last valid record.
  `T-Hist`, processing binary logs of the 3rd version of the format, correctly skips broken records even if they are in the middle of the file.
  For more information about the 3rd version of the native `T-Hist` format, see [FORMATS.md](./doc/FORMATS.md).

#### Fixed

- Restored processing of excluded addresses (specified as `Addr !<address>`), which was broken in version `1.5.0`.

## [1.6.1] - 2026-10-04

#### Added

- In the specifications of the native `T-Hist` formats of binary logs, an additional `Listed` bit is used for session status. The bit is set
  if the address is present in the nodelists specified in the mailer configuration.

  Currently, the `Listed` status is printed in the session statistics for binary logs of the native `T-Hist` formats.
  For binary logs of other formats, the `Listed` status is not printed.

  Also updated patch for Binkd, which adds ability to save the `Listed` mark to the log when using the binary log of the native `T-Hist` format.
  The patch is located in the [binkd_patch](./binkd_patch) directory. For more information, see [BINKD-PATCH.md](./binkd_patch/BINKD-PATCH.md).

#### Fixed

- Fixed zeroing the numbers of sent and received files when converting binary logs with some combinations of input and output formats in the `HistConv` utility.
  (`T-Hist` does not use this information, but it must be saved when converting logs.)

#### Changed

- Changed the format of the session statistics table for binary logs of the native `T-Hist` formats. For sessions stored in such logs, status information
  is printed in a separate column in the form of letter combinations: `P` - Password protected, `L` - Listed, `A` - Aborted. For binary logs of other formats,
  the session statistics table is not changed.

- FTN-nodes addresses (that have a zero value in the `Point` field) are now printed without ending `.0` to improve the readability of statistics.
  The `Point` number is printed only if it is non-zero. This change does not affect the `DmpHist` utility.

- Improved algorithm for calculating of the average CPS values in the link statistics when `AdvancedCPS Yes` is specified in the configuration file.

## [1.6.0] - 2026-10-02

#### Added

- Added the ability to print traffic values using units based on decimal powers. In previous versions, the single-letter designations `K`, `M` and `G`
  after traffic values meant units based on binary powers, i.e. `KiB` – 1,024 bytes, `MiB` – 1,048,576 bytes and `GiB` – 1,073,741,824 bytes.
  Now it is possible to print traffic values in `kB` – 1,000 bytes, `MB` – 1,000,000 bytes and `GB` – 1,000,000,000 bytes.

  Use the new parameter `DecimalUnits` in the configuration file to select units. The valid values are:

  - `DecimalUnits Yes` – use decimal units `kB`, `MB` и `GB`;
  - `DecimalUnits No`  – use binary units `KiB`, `MiB` и `GiB`;
  - `DecimalUnits`   – the same as `DecimalUnits Yes`.

  The default value is `DecimalUnits No`. Thus, if this parameter is not specified, then utilities will print traffic values in binary units.

  In order to keep right formatting, the designations after traffic values in the statistics remain single-letter (`K`, `M`, `G`). And after the summary information,
  a decryption is printed whether they mean binary units (`KiB`, `MiB`, `GiB`) or decimal (`kB`, `MB`, `GB`).

- All utilities now have the `-r` command-line option that matches the `DecimalUnits` parameter. The option has the following values:

  - `-r`, `-r+` – as `DecimalUnits Yes`;
  - `-r-`   – as `DecimalUnits No`.

- `T-Hist` and `LnkStat` utilities now have the `-z` command-line option that matches the `TimeShift` parameter.
  The option has the following values:

  - `-z`   – as `TimeShift Auto` (shift the start time of each session by the difference between local time and UTC which was at the time of the session);
  - `-z<N>` – as `TimeShift <N>` (shift the start time of each session by `N` hours; `N` can be negative).

  The option sets the time shift globally for all processed binary logs. If you want to set time shift individually for each binary log,
  use the `TimeShift` parameter in the `[LINE]` 'sections for this binary log instead of the command-line option.

  If the `-z` option is not specified in the command line and the `TimeShift` parameter is not specified in the configuration file,
  the sessions start time is not shifted.

  The `DmpHist` utility does not have this option and does not take into account the `TimeShift` parameter if it is present in the configuration file.
  It prints the start time of sessions exactly as it is stored in the binary log, without any adjustments.

#### Fixed

- Fixed errors in calculating the difference between local time and UTC when using the `TimeShift Auto` parameter. Thanks to the help of Alexey Matrosov `2:203/910`.

#### Changed

- Format specifiers that can be used when specifying output file names (in the `Output`, `LinkStat`, `SessionStat` parameters and corresponding command-line
  options `-o`, `-l`, `-e`, as well as in the `-o` option of the `LnkStat` utility), are matched to the `strftime()` function specifiers.
  The following format specifiers are allowed:

  - `%Y` – year as a four-digit number (e.g. 2026);
  - `%y` – year as a number without a century (00 to 99);
  - `%m` – month as a decimal number (range 01 to 12);
  - `%d` – day of the month as a decimal number (range 01 to 31);
  - `%j` – day of the year as a decimal number (range 001 to 366);
  - `%w` – day of the week as a decimal, range 0 to 6, Sunday being 0;
  - `%u` – day of the week as a decimal, range 1 to 7, Monday being 1, Sunday being 7;
  - `%H` – hour as a decimal number using a 24-hour clock (range 00 to 23);
  - `%M` – minute as a decimal number (range 00 to 59);
  - `%S` – second as a decimal number (range 00 to 60).

- Changes in the formats of printing traffic and CPS values to improve the readability of statistics.

## [1.5.0] - 2026-09-27

#### Added

- All utilities can now work without a configuration file if at least one binary log file is specified in the command line.
  Log processing parameters are determined according to the following rules:

  - If the configuration file is not specified explicitly using the `-c` command-line option and no configuration file with default name `t-hist.ctl` is found
    in the current directory, the specified binary logs will be processed, and all parameters that were not specified by other command-line options will receive
    default values.

  - If the configuration file is specified explicitly using the `-c` command-line option, or there is a configuration file with default name `t-hist.ctl`
    in the current directory, the specified binary logs will be processed together with the logs from the configuration file, and parameters that were not specified
    by other command-line options will receive the values from the configuration file.

  Examples:

  ```text
  t-hist  /var/log/fido/binlog.dat
  t-hist  /var/log/fido/binlog.dat -d-1 -t12-24 -bTIO$ -g -k -mg 
  t-hist  /var/log/fido/binlog.dat -с/home/user/fido/config/t-hist.conf -w120
  lnkstat /var/log/fido/binlog.dat -b1.9.2026 -e20.9.2026 -g 
  dmphist /var/log/fido/binlog1.dat /var/log/fido/binlog2.dat -w- -u-
  ```

- Added the ability to truncate the KittenMail binary logs when the `CutHistory` parameter is not zero. At the moment, `T-Hist` can truncate the binary logs of the
  following formats/mailers: Binkd, T-Mail old and new formats, KittenMail and the binary logs of all versions of the native 'T-Hist' format. Other supported formats
  are not truncated and the `CutHistory` parameter is ignored.

- Developed and fully supported by the all utilities the 2nd version of the 64-bit native `T-Hist` format of binary logs (`T-Hist` format, version 2). Possessing all
  the advantages of the 1st version of the format, the 2nd version significantly reduce the size of the binary log file thanks to variable-length records.
  For more information, see [FORMATS.md](./doc/FORMATS.md).

- Created patch for Binkd to add support for the 2nd version of `T-Hist` binary log format. The patch is located in the [binkd_patch](./binkd_patch) directory.
  For more information, see [BINKD-PATCH.md](./binkd_patch/BINKD-PATCH.md).

- A new utility has been created: `HistConv` binary log formats converter. The utility creates for a specified binary log file the same log in a different format.
  The source file can be the binary log file of any mailer supported by `T-Hist`. The format of the source binary log is determined automatically.
  To select a target format, use the `-f` command-line option to specify one of the following formats:

  - native `T-Hist` format of versions 1 and 2;
  - format of T-Mail since version 2603 (T-Mail new format);
  - format of T-Mail before version 2603 (T-Mail old format);
  - Binkd format (T-Mail old format with inverted mark of session direction).

  If the target format is not specified using the `-f` option, then the binary log will be converted to the 2nd version of the native `T-Hist` format.

  Use the program help to get valid target format names:

  ```shell
  histconv --help
  ```

  When converting, only session records are saved in the output log. Records of other events that may be present in the binary logs of some mailers
  (for example, dialing periods, work in terminal, BBS using, etc.) are skipped.

#### Changed

- The `-h` command-line option is no longer needed to specify a binary log in the command-line. The binary logs are set by simply specifying the file names.

- The `-h` command-line option now displays the program's help.

#### Removed

- The `SupportNewFormat` parameter is deprecated and ignored when reading the configuration file. All binary log formats are fully supported.

## [1.4.2] - 2026-09-23

#### Fixed

- Fixed formatting corruption of the last row of the table with session statistics when the number of sessions exceeds 9999.

## [1.4.1] - 2026-09-22

#### Added

- Added Linux executables for arm64 architecture.

#### Fixed

- Fixed the shift of some lines of histograms when the total number of aborted and/or password-protected sessions exceeded 9999.

- Fixed incorrect printing of the total number of sessions when these values exceeded 65535.

- Fixed incorrect printing of traffic values exceeding 4 gigabytes in summary statistics for password protected and unprotected sessions.

## [1.4.0] - 2026-09-20

#### Added

- Developed and fully supported by all utilities a new binary log format (`T-Hist` format) with 64-bit values for incoming and outgoing traffic,
  which allows you to correctly store data on traffic exceeding 4 gigabytes.

  At the moment, none of the mailers supported by the `T-Hist` is able to store traffic values of more than 4 gigabytes in a binary log,
  since all existing formats use 32-bit values. Formats of the binary logs were developed in the dial-up era, when it was almost impossible
  to transfer such amounts of data in one session. But in the era of Fido-over-IP and high-speed networks, a session with more than 4 gigabytes
  of traffic is common, especially on large FTN hubs. Therefore, it becomes necessary to use new 64-bit formats.

  I suggest that FTN mailer developers use the native `T-Hist` binary log format in their software products. In addition to correctly storing data
  about sessions with large volumes of traffic, the format allows you to save text strings that `T-Hist` will be printed in wide-screen mode
  to the right of the load graph and to the right of the tables with statistics.

  For more information on native `T-Hist` binary log format, see [FORMATS.md](./doc/FORMATS.md).

- Created patches for Binkd to add support for the `T-Hist` binary log format. The patches are located in the [binkd_patch](./binkd_patch) directory.
  For more information, see [BINKD-PATCH.md](./binkd_patch/BINKD-PATCH.md).

- Comments in the configuration file can now start not only from the character `;` inherited from old versions, but also from the `#` character,
  which is more familiar in the linux environment. A special case is the handling of a line containing the parameter `Addr`.
  Such a line can be commented out by putting `#` before `Addr`, but after `Addr` the character `#` will already be considered a macro
  for specifying a group of addresses, and not the beginning of a comment.

#### Changed

- If there are no `Addr` parameters defined in the configuration file, the default group `Addr #:#/#.#` will be used.

- The parameters `Addr`, `AdvancedCPS`, `BrakeSesStat`, `BusyHist`, `Group`, `KeepAll`, `MiddLine`, `NoDrawZero`, `ProtectSummary`, `SupportNewFormat`, `SwapInOut`, `WideScreen`
  in the configuration file can now be used without specifying a value. In this case, the parameter `Addr` will be `#:#/#.#`, and all other listed parameters will be `Yes`.

- Processing logic of the command-line options `-g`, `-k`, `-n` is changed. In previous versions, setting these options without the following sign `+` or `-` changed the value
  of the corresponding parameter to the opposite. Now the ability to invert parameters is removed due to low demand, and the option without the following sign `+` or `-` is equivalent
  to the option with the sign `+`:

  - `-g` the same as `-g+`;
  - `-k` the same as `-k+`;
  - `-n` the same as `-n+`.

## [1.3.1] - 2026-09-16

#### Changed

- Minor changes in formatting of statistics headers.

## [1.3.0] - 2026-09-14

#### Added

- To control the wide-screen mode introduced in version `1.2.0`, the `WideScreen` parameter has been added with the following valid values:

  - `WideScreen Yes`  – enable wide-screen mode with no limit of the length of printed lines;
  - `WideScreen No`  – disable wide-screen mode; the length of all printed lines will not exceed 80 characters;
  - `WideScreen <N>`  – enable wide-screen mode and set the length of printed lines to no more than `N` characters (`N` is a positive integer;
    if you set `N` to less than 80, the wide-screen mode will be disabled and length of the lines will be limited to 80 characters).

  The default setting is `WideScreen Yes`.

- Extended valid values of the `-w` command-line option:

  - `-w`, `-w+` – as `WideScreen Yes`;
  - `-w-`   – as `WideScreen No`;
  - `-w<N>`  – as `WideScreen <N>`.

#### Fixed

- Fixed an error in the average CPS calculating in `AdvancedCPS Yes` mode, leading to abnormally high values
  in cases where the total duration of empty sessions exceeded the total duration of sessions with traffic.

#### Changed

- `AdvancedCPS`, `BrakeSesStat`, `BusyHist` and `SupportNewFormat` parameters are now set to `Yes` by default. (Previously, the default value was `No`.)

## [1.2.2] - 2026-09-10

#### Fixed

- Fixed incorrect calculation of the average CPS for traffic values exceeding 4 gigabytes.

#### Changed

- When printing traffic values in whole kilobytes, megabytes, or gigabytes, rounding to the nearest integer is performed.

## [1.2.1] - 2026-09-09

#### Fixed

- Fixed incorrect printing of traffic values exceeding 4 gigabytes.

- Corrected minor errors in the design of the printed information.

#### Changed

- Minor changes in the numbers output formats.

## [1.2.0] - 2026-09-01

#### Added

- All utilities have now a wide-screen mode that allows them to print lines longer than 80 characters. This mode is enabled by default,
  however, if you process the old-format binary logs (for example, Binkd logs) and do not use descriptions in the `Addr` parameters,
  then the generated statistics will still be no more than 80 characters wide.

  But if at least one of the conditions is met:

  - the binary log contains text information about the FTN systems or about the protocol of connection (such logs are: logs of Internet Rex, FrontDoor,
    Bink/+, FhMail, BinkleyTerm-XE, KittenMail, The Brake!, logs of some mailers compatible with T-Mail new format);

  - at least one of the parameters `Addr` has a description,

  the text information about FTN systems from binary log or from descriptions in the `Addr` parameters will be printed in wide-screen mode
  to the right of the load graph and to the right of the tables with statistics. If both the text information from binary log and the description
  in the `Addr` parameter exist for the address, then the information from binary log takes precedence.

- All utilities now have the `-w` command-line option to control wide-screen mode:

  - `-w`, `-w+` – enable wide-screen mode (default);
  - `-w-`   – disable wide-screen mode.

- Summary information about traffic and the number and duration of sessions is now printed after the sessions tables.
  This is an exact copy of the information printed after the load graph and histograms and after the tables with links and groups statistics.

- The `DmpHist` utility print before table not only the name of the binary log file, but also information about its format.

#### Changed

- Length of the description in the `Addr` parameters is not limited now. In previous versions, the description was printed to the left of the load
  graph (if there is a dividing lines enabled by `MiddLine` parameters) with a length of no more than 15 characters. Now the descriptions of addresses
  are printed (only in the wide screen mode) to the right of the load graph and to the right of the tables with statistics, where there is no length limit.

- If the group of addresses in the `Addr` paramter have both macros `#` and wildcards `*`, then wildcards will be automatically replaced with macros.
  Wildcards can now appear in non-group addresses only. For example, the address list:

  ```
  Addr 2:5020/378.*
  Addr 2:*/#.*
  ```

  will be transformed to

  ```
  Addr 2:5020/378.*
  Addr 2:#/#.#
  ```

  and the statistics will contain one common line for all points of node `2:5020/378` and separate lines for other addresses from zone 2,
  with which sessions were held.

- Minor changes in the design of tables with statistics and other printed information.

## [1.1.0] - 2026-08-27

#### Added

- On histograms, the load level that is greater than 0% but less than 3% is now displayed using the `_` character.
  Previously, due to the lack of a suitable pseudo-graphic symbol, this load level was either displayed excessively large - as a level of 3-10%,
  or not displayed at all.

- Summary information about traffic and the number and duration of sessions is now printed after the tables with links and groups statistics.
  This is an exact copy of the information that printed after the load graph and histograms.

- Quick guide "How to use T-Hist to generate statistics for unsupported mailers" is created (see [FORMATS.md](./doc/FORMATS.md)).

#### Fixed

- Completely fixed an issue when sessions with addresses not specified in the `Addr` parameters were mistakenly print in sessions table and always have "aborted" mark.
  In version `1.0.3`, this issue was fixed partially: only for explicitly excluded addresses. Now the sessions table contains only those addresses that correspond to the `Addr` parameters.

- Fixed the ignoring of the `ProtectSummary Yes` parameter. This parameter is used to print summary information about password-protected and unprotected sessions
  for the mailers that write the mark of a password session in the binary log.

- Fixed an issue during binary log truncation (if the `CutHistory` parameter is specified) when the 0-second duration sessions were recorded with a duration of 1 second.

- Restored support for the mailers Internet Rex, FrontDoor, BinkleyTerm-XE, The Brake!, which was broken in versions `1.0.0` – `1.0.4`.

#### Changed

- The order of adresses and groups of addresses in the `Addr` parameters is no longer important. Regardless of the order, when generating statistics,
  they will be sorted from less general to more general. And the excluded addresses and groups of addresses will be placed at the beginning of the adresses list.
  Re-specifying the same addresses will be ignored.

- The algorithm of browsing of the list of addresses specified by the `Addr` parameters has been changed. Previously, browsing the address list ended after the first match
  with the session address. Now, if the session address is not defined as excluded, the browsing will continue to the end of the list.
  Such an algorithm takes into account sessions with a separately specified addresses also in the statistics for the groups to which the addresses belongs.

- The `DmpHist` utility does not take into account the `TimeShift` parameter if it is present in the configuration file. It prints the start time of sessions exactly
  as it is stored in the binary log, without any adjustments.

## [1.0.4] - 2026-08-21

#### Changed

- Minor resizing the columns width of the links and groups tables.

- The `DmpHist` utility now print a more detailed description of session status bits at the end of the table.

## [1.0.3] - 2026-08-18

#### Fixed

- Fixed processing of addresses excluded from statistics (specified with the character `!`, for example `Addr !2:5020/378.1`).
  Previously, sessions with such addresses were mistakenly printed in sessions table, and always as aborted. Now such addresses are excluded from all types of statistics.

#### Changed

- Changing the format of the sessions tables. Now the session start time is printed with an accuracy of seconds (previously there was an accuracy of minutes).
  The session end time is excluded due to redundancy – statistics show the duration of sessions.

- Aborted Binkd sessions now are marked in the sessions table with `A` character after address. Previously, they were not marked.

- Improved algorithm for calculating average CPS when specifying `AdvancedCPS Yes` in the configuration file.

## [1.0.2] - 2026-08-14

#### Fixed

- Fixed incorrect handling of `ShowValue` parameter and `-s` command-line option.

#### Changed

- Minor changing of the diagnostic messages printed to `stderr`.

## [1.0.1] - 2026-08-13

#### Fixed

- Fixed truncation of binary logs (if the `CutHistory` parameter is specified).

## [1.0.0] - 2026-08-12

First new version. Added Linux support. Switch to UTF-8 encoding.

**Attention!** This version truncate the binary logs incorrectly (if the `CutHistory` parameter is specified).

#### Added

- Added Linux (x86_64 and i686) and Windows (x86_64 and i686) support.
  Executable files for each of the Linux architectures are compiled in two variants: with dynamic and with static libraries.
  Variants with static libraries are further compressed by [UPX 4.2.4](https://upx.github.io) executable packer to reduce their size.

- `LnkStat` and `DmpHist` utilities (but not `T-Hist`) now have the `-u` command-line option to select the encoding of the printed information:

  - `-u`, `-u+` – use UTF-8 encoding (default);
  - `-u-`   – use ASCII 7-bit encoding without pseudo-graphics.

#### Changed

- All utilities now print information and create output text files in UTF-8 encoding.
  To post statistics in FTN echo conferences or netmail, text files must be converted to the appropriate encoding. For example, for Russian-language echo conferences with CP866 encoding:

  ```shell
  iconv -f UTF-8 -t CP866 in.txt -o out.txt
  ```

- The `T-Hist` and `LnkStat` utilities assign a duration of 1 second to sessions read from a binary log with a duration of 0 seconds.
  This makes it possible to correctly take into account short sessions lasting less than 1 second in statistics. The zero value of the duration of such sessions
  occurs due to the time intervals in binary logs are recorded with an accuracy of a second.

  The `DmpHist` utility continues to work as before. It prints raw data from binary logs without any adjustment.
  For sessions shorter than a second, the utility will print a duration of 0 seconds, as recorded in the binary log.

- The `NoDrawZero` parameter also affects the load histograms (previously this parameter only affected load graph).
  Now the busy histogram always corresponds to the "summation" of all load graph lines.

#### Removed

- DOS and OS/2 support removed.
