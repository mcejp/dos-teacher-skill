# 32-bit protected-mode DOS project (DPMI) — DJGPP cross-compiler on Linux, GNU make.
#
#   make          build $(TARGET).exe
#   make run      run it in DOSBox-X (or DOSBox); `make run EXIT=1` closes DOSBox afterwards
#   make clean    remove build outputs
#
# At runtime the program needs a DPMI host. DOSBox has none built in, so CWSDPMI.EXE
# must sit next to the .exe (or on the DOS PATH). Set CWSDPMI=/path/to/CWSDPMI.EXE
# and `make run` copies it here if missing.

# ---- Project settings ------------------------------------------------------
# DOS 8.3 name: max 8 chars, no spaces
TARGET ?= main
# any mix of .c / .cpp / .asm
SRCS   ?= main.c

# i386 i486 pentium pentium-mmx pentiumpro pentium2 pentium3
MARCH  ?= i386
OPT    ?= -O2
DEBUG  ?= -g
# add -lemu for targets without an FPU (486SX, Vortex86SX, 386 without 387)
LDLIBS ?=

# ---- Tools -----------------------------------------------------------------
PREFIX ?= i586-pc-msdosdjgpp-
CC   = $(PREFIX)gcc
CXX  = $(PREFIX)g++
NASM ?= nasm

CFLAGS   = -march=$(MARCH) $(OPT) $(DEBUG) -Wall -Wextra
CXXFLAGS = $(CFLAGS)
ASFLAGS  = -f coff
LDFLAGS  =

# ---- Derived ---------------------------------------------------------------
EXE  := $(TARGET).exe
C_OBJS   := $(patsubst %.c,%.o,$(filter %.c,$(SRCS)))
CXX_OBJS := $(patsubst %.cpp,%.o,$(filter %.cpp,$(SRCS)))
ASM_OBJS := $(patsubst %.asm,%.o,$(filter %.asm,$(SRCS)))
OBJS     := $(C_OBJS) $(CXX_OBJS) $(ASM_OBJS)

ifneq ($(filter %.cpp,$(SRCS)),)
LD = $(CXX)
else
LD = $(CC)
endif

# ---- Rules -----------------------------------------------------------------
.PHONY: all run clean

all: $(EXE)

$(EXE): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(C_OBJS): %.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(CXX_OBJS): %.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(ASM_OBJS): %.o: %.asm
	$(NASM) $(ASFLAGS) -o $@ $<

# ---- Running in DOSBox -----------------------------------------------------
CWSDPMI ?=
DOSBOX ?= $(shell command -v dosbox-x 2>/dev/null || command -v dosbox 2>/dev/null)
ifneq ($(findstring dosbox-x,$(DOSBOX)),)
DOSBOX_FLAGS ?= -fastlaunch -nopromptfolder
endif

run: $(EXE)
	@test -n "$(DOSBOX)" || { echo "No dosbox-x or dosbox found in PATH."; exit 1; }
	@if ! ls | grep -qi '^cwsdpmi\.exe$$'; then \
	  if [ -n "$(CWSDPMI)" ]; then cp "$(CWSDPMI)" CWSDPMI.EXE; \
	  else echo "Warning: CWSDPMI.EXE not found here; the program will fail with 'no DPMI'. Set CWSDPMI=/path/to/CWSDPMI.EXE"; fi; \
	fi
	$(DOSBOX) $(DOSBOX_FLAGS) -c 'mount c "$(CURDIR)"' -c 'c:' -c '$(EXE)' $(if $(EXIT),-c exit)

clean:
	rm -f $(OBJS) $(EXE)
