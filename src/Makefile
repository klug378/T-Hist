# Makefile
# 
# make		Generates all binaries, runs UPX for static Linux binaries.
# make linux	Only generates dynamic Linux binaries (x86_64, i686, arm64) inside ./linux.
# make static	Only generates static Linux binaries (x86_64, i686, arm64) inside ./linux-static and runs UPX.
# make x86_64   Only generates dynamic x86_64 Linux binaries inside ./linux.
# make arm64	Only generates dynamic arm64 binaries inside ./linux and static arm64 binaries inside ./linux-static.
# make debug    Generates debug Linux x86_64 binaries inside ./linux-debug.
# make windows	Only generates the Windows executables inside ./windows.

# make upx	Runs UPX for ./linux-static/*

# make clean

# sudo make install
# sudo make uninstall

# make t-hist
# make lnkstat
# make dmphist
# make histconv


# Shell configurations
SHELL := /bin/sh

# Installation Path
INSTALLDIR := /usr/local/bin

# Core programs and target platforms
PROGRAMS := t-hist lnkstat dmphist histconv
ARCHS    := x86_64 i686 arm64 x86_64-static i686-static arm64-static win64 win32

# Build flags
PARAM := -s -Os -flto -Wl,--gc-sections -Wall -Wextra -Wformat
DEBUGPARAM := -s -Os -Wall -Wextra -Wformat -fsanitize=address -DDEBUG

# Compilers and cross-compilation environments
CC_x86_64        := gcc
CC_i686          := i686-linux-gnu-gcc --sysroot=/
CC_arm64         := aarch64-linux-gnu-gcc --sysroot=/
CC_x86_64-static := gcc -static
CC_i686-static   := i686-linux-gnu-gcc -static --sysroot=/
CC_arm64-static  := aarch64-linux-gnu-gcc -static --sysroot=/
CC_win64         := x86_64-w64-mingw32-gcc -static
CC_win32         := i686-w64-mingw32-gcc -static

# Source definitions per program
SRCS_t-hist   := chars.c memory.c datetime.c mailers.c addr.c binlogs.c lineitem.c nodeitem.c config.c common.c t-hist.c
SRCS_lnkstat  := chars.c memory.c datetime.c addr.c binlogs.c lineitem.c nodeitem.c config.c common.c lnkstat.c
SRCS_dmphist  := chars.c memory.c datetime.c mailers.c addr.c binlogs.c lineitem.c config.c common.c dmphist.c
SRCS_histconv := chars.c memory.c binlogs.c lineitem.c histconv.c

# Define macro parameters per program
EXTRAPARAM_t-hist   := -D_T_HIST
EXTRAPARAM_lnkstat  := -D_LNKSTAT
EXTRAPARAM_dmphist  := -D_DMPHIST
EXTRAPARAM_histconv := -D_HISTCONV

# Create lists to hold target files for individual target hooks
TARGETS_ALL        :=
TARGETS_LINUX      :=
TARGETS_STATIC     :=
TARGETS_WIN        :=
TARGETS_X86_64_DYN :=  # List tracking only dynamic x86_64 binaries
TARGETS_DEBUG      :=  # List tracking debug binaries


.PHONY: all clean upx linux windows static arm64 x86_64 debug install uninstall $(PROGRAMS)

# Default: Build everything, then optimize statics with UPX
all:
	@$(MAKE) build_all
	@$(MAKE) upx

# Explicit multi-step hook to guarantee UPX executes *after* binaries exist
build_all:


# Define rule factories to map every program + architecture combination cleanly
define ARCH_RULE
# 1 = Program Name, 2 = Architecture Label, 3 = Output Path, 4 = Extra Link Flags

# Map human-readable sources to target-specific build objects
OBJS_$(1)_$(2) := $$(patsubst %.c,.objs/$(1)/$(2)/%.o,$$(SRCS_$(1)))

# Step 1: Rule to build specific object files from source elements
.objs/$(1)/$(2)/%.o: %.c
	@mkdir -p $$(@D)
	$$(CC_$(2)) $$(PARAM) $$(EXTRAPARAM_$(1)) -c $$< -o $$@

# Step 2: Final link rule combining objects into execution files
$(3): $$(OBJS_$(1)_$(2))
	@mkdir -p $$(@D)
	$$(CC_$(2)) $$(PARAM) $$(EXTRAPARAM_$(1)) $$^ -o $$@ -lz $(4)

# Accumulate targets into standard arrays
TARGETS_ALL += $(3)
build_all: $(3)
endef


# Separate explicit rules engine for Debug Mode binaries to isolate flags and directories cleanly
define DEBUG_RULE
# 1 = Program Name

OBJS_DEBUG_$(1) := $$(patsubst %.c,.objs-debug/$(1)/%.o,$$(SRCS_$(1)))

.objs-debug/$(1)/%.o: %.c
	@mkdir -p $$(@D)
	$$(CC_x86_64) $$(DEBUGPARAM) $$(EXTRAPARAM_$(1)) -c $$< -o $$@

linux-debug/$(1)-debug: $$(OBJS_DEBUG_$(1))
	@mkdir -p $$(@D)
	$$(CC_x86_64) $$(DEBUGPARAM) $$(EXTRAPARAM_$(1)) $$^ -o $$@ -lz

TARGETS_DEBUG += linux-debug/$(1)-debug
endef


# Loop engine generating rules for all tools across every architecture
define PROGRAM_FACTORY
  $(call ARCH_RULE,$(1),x86_64,linux/$(1)-x86_64,)
  $(call ARCH_RULE,$(1),i686,linux/$(1)-i686,)
  $(call ARCH_RULE,$(1),arm64,linux/$(1)-arm64,)
  $(call ARCH_RULE,$(1),x86_64-static,linux-static/$(1)-x86_64-static,)
  $(call ARCH_RULE,$(1),i686-static,linux-static/$(1)-i686-static,)
  $(call ARCH_RULE,$(1),arm64-static,linux-static/$(1)-arm64-static,)
  $(call ARCH_RULE,$(1),win64,windows/$(1)-64,-static)
  $(call ARCH_RULE,$(1),win32,windows/$(1),-static)
  
  $(call DEBUG_RULE,$(1))


  # Collect targets for component-specific build steps
  TARGETS_LINUX      += linux/$(1)-x86_64 linux/$(1)-i686 linux/$(1)-arm64
  TARGETS_STATIC     += linux-static/$(1)-x86_64-static linux-static/$(1)-i686-static linux-static/$(1)-arm64-static
  TARGETS_WIN        += windows/$(1)-64 windows/$(1)
  TARGETS_X86_64_DYN += linux/$(1)-x86_64
  TARGETS_ARM64      += linux/$(1)-arm64 linux-static/$(1)-arm64-static

  # Map individual program names as standalone rules (e.g. 'make t-hist')
  $(1): linux/$(1)-x86_64 linux/$(1)-i686 linux/$(1)-arm64 linux-static/$(1)-x86_64-static linux-static/$(1)-i686-static linux-static/$(1)-arm64-static windows/$(1)-64 windows/$(1)
endef

$(foreach prog,$(PROGRAMS),$(eval $(call PROGRAM_FACTORY,$(prog))))


# Component targets (allows 'make linux', 'make windows', 'make static')
linux: $(TARGETS_LINUX)

windows: $(TARGETS_WIN)

arm64: $(TARGETS_ARM64)

static: $(TARGETS_STATIC)
	@$(MAKE) upx

# Target to compile only dynamic x86_64 binaries
x86_64: $(TARGETS_X86_64_DYN)

# Debug target: Builds the specialized x86_64 debug binaries
debug: $(TARGETS_DEBUG)

# UPX compression processing
upx:
	@if command -v upx >/dev/null 2>&1; then \
		echo "Compressing static binaries with UPX..."; \
		upx -q --best linux-static/*-static 2>/dev/null; \
	else \
		echo "Warning: upx not found, skipping compression."; \
	fi

# Installation rule: Installs dynamic x86_64 binaries stripped of target extensions
install: $(TARGETS_X86_64_DYN)
#	@mkdir -p $(INSTALLDIR)
	@for prog in $(PROGRAMS); do \
		echo "Installing linux/$$prog-x86_64 to $(INSTALLDIR)/$$prog"; \
		install -m 755 linux/$$prog-x86_64 $(INSTALLDIR)/$$prog; \
	done

# Uninstall rule: Clean binaries out of target directories
uninstall:
	@for prog in $(PROGRAMS); do \
		echo "Removing $(INSTALLDIR)/$$prog"; \
		rm -f $(INSTALLDIR)/$$prog; \
	done

# Clean project directory fully
clean:
#	rm -rf linux linux-static linux-debug windows .objs .objs-debug
	rm -rf .objs .objs-debug linux-debug
