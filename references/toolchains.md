# Toolchains: setup and cheat-sheet

The setup below is for a Linux host, including WSL2 with WSLg for the DOSBox window. Give the student only the section their lesson needs. Ask before installing anything system-wide.

## Contents
1. Open Watcom v2 (real mode)
2. DJGPP (protected mode)
3. NASM
4. DOSBox-X / DOSBox
5. Open Watcom flag cheat-sheet
6. DJGPP flag cheat-sheet
7. Mixing C and assembly

---

## 1. Open Watcom v2

1. Download a snapshot from the GitHub releases of `open-watcom/open-watcom-v2`. The "Current-build" release has `ow-snapshot.tar.xz`.
2. Extract it, e.g. `sudo mkdir -p /opt/watcom && sudo tar -xJf ow-snapshot.tar.xz -C /opt/watcom`.
3. Add this to the shell profile:
   ```bash
   export WATCOM=/opt/watcom
   export PATH=$WATCOM/binl64:$WATCOM/binl:$PATH
   export EDPATH=$WATCOM/eddat
   export INCLUDE=$WATCOM/h        # DOS headers. ($WATCOM/lh is for Linux targets.)
   ```
   For fish: `set -gx WATCOM /opt/watcom` and so on, with `fish_add_path $WATCOM/binl64 $WATCOM/binl`.
4. Check: `wcc -?` prints usage.

The template Makefile exports `INCLUDE=$WATCOM/h` itself. Sourcing `owsetenv.sh` sets INCLUDE to `lh`, which gives confusing errors with DOS-only headers like `<dos.h>`, so the override matters.

The OW debugger `wd` can debug DOS programs inside DOSBox with `-d2` builds. It's clunky, so `printf` plus writing to video memory is usually more practical for exercises.

## 2. DJGPP

1. The easiest route is the prebuilt cross-compilers from the GitHub releases of `andrewwutw/build-djgpp`. Pick `djgpp-linux64-gcc*.tar.bz2`.
2. Extract it to e.g. `/usr/local/djgpp`, then add `/usr/local/djgpp/bin` to PATH. Sourcing `/usr/local/djgpp/setenv` does the same.
3. Check: `i586-pc-msdosdjgpp-gcc --version`. Some builds use the `i386-pc-msdosdjgpp-` prefix; if so, set `PREFIX` in the Makefile.
4. **CWSDPMI** (runtime DPMI host): get `csdpmi7b.zip` from the DJGPP archive (`v2misc/` directory on delorie.com or a mirror) and extract `bin/CWSDPMI.EXE`. Point the Makefile at it with `make run CWSDPMI=/path/to/CWSDPMI.EXE`, or copy it into the project.
5. **FPU emulation** (486SX, Vortex86SX, 386 without a 387): link with `-lemu` (`LDLIBS=-lemu`) to build the emulator in. The alternative is to ship `emu387.dxe` beside the exe; find it with `find /usr/local/djgpp -iname 'emu387.dxe'`. If neither works, say so honestly. Library naming has varied between DJGPP releases.

## 3. NASM

`sudo apt install nasm`. Version 2.x supports both `-f obj` (OMF, for Watcom) and `-f coff` (for DJGPP).

## 4. DOSBox-X / DOSBox

- Prefer DOSBox-X. It's more configurable (CPU type, memory, and machine types such as `machine=vgaonly`). Install with `sudo apt install dosbox-x` where packaged, otherwise via Flatpak (`com.dosbox_x.DOSBox-X`). Plain `dosbox` (apt) also works with the Makefiles.
- With Flatpak there's no `dosbox-x` on PATH. Set `DOSBOX="flatpak run com.dosbox_x.DOSBox-X"` when running make.
- DOSBox is not cycle-accurate and is lenient in places:
  - EOI is tolerated loosely.
  - Timing loops behave differently.
  - No real DMA latency.
  - Plain DOSBox has no CPU-type enforcement, so 386 opcodes run fine on a "286".

  For "does this work on real hardware" questions, mention 86Box/PCem (accurate machine emulation) or the student's real machine.
- Setting CPU speed in DOSBox-X: `-set "cpu cycles=fixed 3000"` or similar, to approximate slow machines.

## 5. Open Watcom flag cheat-sheet (16-bit)

| Flag | Meaning |
|---|---|
| `-bt=dos` | target DOS (headers/macros) |
| `-ms -mc -mm -ml -mh` | small / compact / medium / large / huge model. Tiny = small + link `-l=com` |
| `-0 … -6` | instruction set: 8086 … Pentium Pro (still 16-bit code) |
| `-fpi` | inline x87 with emulator fallback (default) |
| `-fpi87` | inline x87, no emulator: requires an FPU |
| `-fpc` | floating point via library calls, no x87 opcodes |
| `-fp2 -fp3 -fp5 -fp6` | x87 instruction level (287/387/Pentium/PPro) |
| `-zq` | quiet |
| `-wx` | all warnings. `-we` makes warnings errors |
| `-d1` / `-d2` | line-number / full debug info |
| `-ox` / `-os` | optimize for speed / size |
| `-s` | remove stack-overflow checks. **Required** for ISR code, see pitfalls |
| `-zu` | SS != DGROUP: needed for code running on a foreign stack (ISRs, TSRs) |
| `-ecc` | default calling convention __cdecl instead of __watcall |

Linking:
- `wcl -l=dos` gives an .EXE.
- `wcl -l=com` with `-mt` gives a .COM.
- `wlink format dos` gives a bare EXE without libraries, as used for pure assembly.

Memory-model memo:

| Model | Code | Data |
|---|---|---|
| Small | near | near |
| Medium | far | near |
| Compact | near | far |
| Large | far | far |
| Huge | far | far, plus objects > 64 KB allowed |

## 6. DJGPP flag cheat-sheet

| Flag | Meaning |
|---|---|
| `-march=i386 / i486 / pentium / pentium-mmx / pentiumpro` | instruction set |
| `-O2 -g -Wall -Wextra` | template defaults |
| `-lemu` | built-in FPU emulator |
| `-fno-toplevel-reorder` / `-fno-reorder-functions` | keep function order, for "lock code from handler to handler_end" tricks |
| `-lm` | math library. libc covers most, but harmless |

The gcc output is already a stubbed .EXE. The stub finds CWSDPMI and loads the COFF image. `stubedit` can change the default stack size and other options.

## 7. Mixing C and assembly

### Open Watcom 16-bit + NASM

- Have assembly helpers called from C use `__cdecl` in the C prototype (e.g. `extern int __cdecl add2(int a, int b);`). This is the classic convention:
  - symbol gets a leading underscore (`_add2`)
  - arguments on the stack, right to left, caller cleans up
  - return value in AX (DX:AX for long or far pointer)
  - preserve BP, SI, DI, DS, SS and SP; AX, BX, CX, DX and ES are scratch
  - flags: the direction flag must be clear on return
- The default Watcom convention (`__watcall`) passes arguments in AX, DX, BX, CX and appends an underscore (`add2_`). It's efficient but easy to get wrong, so teach it only deliberately.
- **Near vs far:** in small/compact models functions are near, so end with `ret` and the first argument is at `[bp+4]`. In medium/large/huge they are far, so end with `retf` and the first argument is at `[bp+6]`. A mismatch crashes on return.
- Segment names that link with Watcom's C code in small model:
  ```nasm
  segment _TEXT public class=CODE use16
  segment _DATA public class=DATA use16
  group DGROUP _DATA
  ```
- With C in the project, don't use `..start` in the .asm. The C runtime owns the entry point.

### DJGPP + NASM

- Symbols carry a leading underscore (`_foo`).
- cdecl: arguments on the stack, return value in EAX. Preserve EBX, ESI, EDI and EBP.
- Use `section .text` / `.data` / `.bss` with `bits 32`.
- Flat model: DS = ES = SS cover the program. Conventional memory (VGA at A0000h, BIOS data area at 400h) needs a selector, e.g. load `_dos_ds` into a segment register, or use `__djgpp_conventional_base` after `__djgpp_nearptr_enable()`.
- GCC inline asm (AT&T syntax) is the other option for small snippets. Mention it, but NASM is clearer for students who chose Assembly.
