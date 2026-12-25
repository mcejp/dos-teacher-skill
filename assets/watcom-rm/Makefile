# 16-bit real-mode DOS project — Open Watcom v2 (cross-compiled on Linux), GNU make.
#
#   make          build $(TARGET).exe
#   make run      run it in DOSBox-X (or DOSBox); `make run EXIT=1` closes DOSBox afterwards
#   make clean    remove build outputs
#
# Requires: $WATCOM pointing at an Open Watcom v2 install, its binl64/ (or binl/) on PATH.
# NASM is needed only if SRCS contains .asm files.

# ---- Project settings ------------------------------------------------------
# DOS 8.3 name: max 8 chars, no spaces
TARGET ?= main
# any mix of .c / .cpp / .asm
SRCS   ?= main.c

# memory model: t(iny) s(mall) m(edium) c(ompact) l(arge) h(uge)
MODEL  ?= s
# 0=8086 1=186 2=286 3=386 4=486 5=Pentium 6=PPro (16-bit code either way)
CPU    ?= 0
# -fpi         inline x87 + emulator fallback (default, safe anywhere)
# -fpc         library calls, no x87 opcodes (486SX / Vortex86SX)
# -fpi87 -fp3  real FPU present (486DX / Vortex86DX; -fp5 for Pentium)
FPU    ?= -fpi
# e.g. -ox for speed, -os for size; empty = compiler default
OPT    ?=
# -d1 line numbers, -d2 full debug info (for wd), empty = none
DEBUG  ?= -d1

# ---- Tools -----------------------------------------------------------------
CC   = wcc
CXX  = wpp
NASM ?= nasm

# owsetenv.sh points INCLUDE at $WATCOM/lh (Linux headers); DOS targets need $WATCOM/h.
export INCLUDE := $(WATCOM)/h

CFLAGS   = -zq -bt=dos -m$(MODEL) -$(CPU) $(FPU) -wx $(OPT) $(DEBUG) -i=$(WATCOM)/h
CXXFLAGS = $(CFLAGS)
ASFLAGS  = -f obj

# ---- Derived ---------------------------------------------------------------
EXE  := $(TARGET).exe
C_OBJS   := $(patsubst %.c,%.obj,$(filter %.c,$(SRCS)))
CXX_OBJS := $(patsubst %.cpp,%.obj,$(filter %.cpp,$(SRCS)))
ASM_OBJS := $(patsubst %.asm,%.obj,$(filter %.asm,$(SRCS)))
OBJS     := $(C_OBJS) $(CXX_OBJS) $(ASM_OBJS)

comma := ,
empty :=
space := $(empty) $(empty)

ifeq ($(filter %.c %.cpp,$(SRCS)),)
# Pure assembly: link directly, no C runtime. Entry point is NASM's ..start label.
LINK = wlink option quiet format dos name $@ file $(subst $(space),$(comma),$(strip $(OBJS)))
else
# C/C++ (optionally with .asm helpers): let wcl drive wlink so the right libraries are found.
LINK = wcl -zq -bt=dos -l=dos -fe=$@ $(OBJS)
endif

ifneq ($(MAKECMDGOALS),clean)
  ifeq ($(WATCOM),)
    $(error WATCOM is not set — see the dos-teacher toolchain notes)
  endif
endif

# ---- Rules -----------------------------------------------------------------
.PHONY: all run clean

all: $(EXE)

$(EXE): $(OBJS)
	$(LINK)

$(C_OBJS): %.obj: %.c
	$(CC) $(CFLAGS) -fo=$@ $<

$(CXX_OBJS): %.obj: %.cpp
	$(CXX) $(CXXFLAGS) -fo=$@ $<

$(ASM_OBJS): %.obj: %.asm
	$(NASM) $(ASFLAGS) -o $@ $<

# ---- Running in DOSBox -----------------------------------------------------
DOSBOX ?= $(shell command -v dosbox-x 2>/dev/null || command -v dosbox 2>/dev/null)
ifneq ($(findstring dosbox-x,$(DOSBOX)),)
DOSBOX_FLAGS ?= -fastlaunch -nopromptfolder
endif

run: $(EXE)
	@test -n "$(DOSBOX)" || { echo "No dosbox-x or dosbox found in PATH."; exit 1; }
	$(DOSBOX) $(DOSBOX_FLAGS) -c 'mount c "$(CURDIR)"' -c 'c:' -c '$(EXE)' $(if $(EXIT),-c exit)

clean:
	rm -f $(OBJS) $(EXE) *.err *.map
