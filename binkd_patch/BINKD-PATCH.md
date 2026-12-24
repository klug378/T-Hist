[BINKD-PATCH на русском языке](BINKD-PATCH-ru.md)

# Adding support for new binary log formats to Binkd by patching `binlog.c` file from Binkd source

It is possible to add support for new binary log formats to Binkd by patching file `binlog.c` from Binkd repository
[https://github.com/pgul/binkd](https://github.com/pgul/binkd) or [https://github.com/shadowlmd/binkd](https://github.com/shadowlmd/binkd).
At the same time, the functioning of the native Binkd binary log specified by `binlog` parameter will not be affected.

In the sample of Binkd configuration file, there are commented lines next to the `binlog` parameter:

```
# Uncomment if you want FrontDoor-style binary log
#
#fdinhist in.his
#fdouthist out.his
```

These parameters are usually not used, so you can change the code in the `binlog.c` file so that the log specified by
the `fdouthist`/`fdinhist` parameters is written in a different format with extended capabilities.

The [binkd_patch](../binkd_patch) directory of `T-Hist` repository contains three patches for `binlog.c`:

- [binlog-thist-v3.patch](binlog-thist-v3.patch) – use native `T-Hist` format (3rd version) for `fdouthist`/`fdinhist` binary log;
- [binlog-thist-v2.patch](binlog-thist-v2.patch) – use native `T-Hist` format (2nd version) for `fdouthist`/`fdinhist` binary log;
- [binlog-tmail-new.patch](binlog-tmail-new.patch) – use T-Mail new format for `fdouthist`/`fdinhist` binary log.

All these formats have advanced capabilities to compare with the Binkd binary log format. In particular, the formats allows you to mark
whether the session was password protected or not, allowing `T-Hist` to generate statistics on protected and unprotected sessions.
Also, the formats allows you to mark aborted sessions without losing information about their direction. Finally, the formats allows you
to store text information that `T-Hist` can print in wide-screen mode. For more information on this binary log formats, see [FORMATS.md](../doc/FORMATS.md).

Patches only modify the `binlog.c` file and do not affect any other Binkd source files. With the patches applied,
Binkd successfully compiles for Linux and Windows.

### Select the patch

Use a patch with the native `T-Hist` format if:

- you have sessions with more than 4 gigabytes sent or received (native `T-Hist` format has 64-bit values for incoming and outgoing traffic);

- you want to see more text information about FTN systems that `T-Hist` can printed in wide-screen mode;

- you want to see whether the address was `Listed` or not.

Use a patch with the T-Mail new format if:

- you have no sessions with more than 4 gigabytes sent or received;

- you need no more than 63 characters to display information about FTN systems, or you disable wide-screen mode in `T-Hist`;

- you want to use any other utilities that process T-Mail binary logs.

### Using the patch

1. Clone the Binkd repo:

   `git clone https://github.com/pgul/binkd`

   or

   `git clone https://github.com/shadowlmd/binkd`

2. Change into the new binkd source directory:

   `cd binkd`

3. Copy the selected patch here.

4. Apply the patch

   `git apply binlog-thist-v3.patch`

   or

   `git apply binlog-thist-v2.patch`

   or

   `git apply binlog-tmail-new.patch`

5. Compile Binkd. To compile under Linux, run:

   `cp mkfls/unix/* .`

   `./configure`

   `make`

   To compile for other systems, see the instructions in the Binkd repository.

6. In the Binkd configuration file, uncomment one of the two parameters `fdouthist`/`fdinhist` (no matter which one)
   and specify the file name of the new binary log. If both parameters are uncomment, then the file name from `fdouthist` will be used.

   Now, Binkd will write the session history to both the native binary log (specified in the `binlog` parameter) and the new one.

   If you have previously used any of the patches, and now decided to change the format of the new binary log, then after applying the new patch,
   delete the binary log file of the previous format.

7. Specify a new binary log in the `T-Hist` configuration file to create statistics on it.
