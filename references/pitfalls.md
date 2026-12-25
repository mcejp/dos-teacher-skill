# Review checklist: DOS pitfalls

Check the student's code against the sections that apply. Not every item applies to every exercise; skip what's irrelevant. Report findings in order of severity: bugs, then robustness, then style. Each finding should explain the concrete failure: what breaks, when, and on what (DOSBox vs real hardware).

## Contents
1. General (all modes)
2. Interrupt handlers (all modes)
3. Real mode
4. Protected mode (DJGPP / DPMI)
5. Hardware-specific
6. C++
7. Assembly

---

## 1. General

- **Unchecked return values**:
  - DOS calls signal errors with CF set (AX = error code)
  - `int86` result: check `r.x.cflag`
  - `fopen`/`malloc` NULL (16-bit heaps are tiny)
  - `__dpmi_*` returning -1
- **No cleanup on exit**: video mode, interrupt vectors, PIT rate, PIC masks and keyboard state should be restored on every exit path:
  - normal return
  - error exits
  - `exit()` from deep inside
  - Ctrl-C / Ctrl-Break (INT 23h / 1Bh)
  - critical-error abort (INT 24h)

  An exit that leaves a hooked vector pointing into freed memory crashes the machine later, often in the next program, which makes it hard to diagnose.
- **CPU-speed-dependent timing**: empty `for` loops as delays break across machines and DOSBox cycle settings. Use the PIT, the BIOS tick count (0040:006C), or vertical retrace.
- **Wrong CPU target**: instructions or compiler flags beyond the stated CPU, e.g. `-3` code for an 8086, `pusha` on 8086, `-march=pentium` for a Vortex86SX. DOSBox often runs them anyway.
- **Floating point on an FPU-less target** (486SX, Vortex86SX, 386 without a 387, 8086 without an 8087) without `-fpc`/`-fpi` (Watcom) or emulation (DJGPP `-lemu`). Even with emulation, FP in a hot loop or an ISR is a design smell on these targets, so suggest fixed-point.
- **Missing `volatile`**: variables shared between an ISR and the main loop, and memory-mapped hardware (VGA memory, BIOS data area). Without it the optimizer may cache them in a register and hoist them out of loops (`while (!flag);` spins forever). This shows up with `-ox`/`-O2` but not at the default optimization level, so it looks like an intermittent bug.
- **Read-modify-write races** on multi-byte shared variables: a 32-bit tick counter on a 16-bit CPU is read in two halves while the ISR can fire between them. Fix with `_disable()`/`_enable()` around the read, or read twice and compare.

## 2. Interrupt handlers (any mode)

- **Hardware IRQ without EOI**: send `outp(0x20, 0x20)` for IRQ 0–7. For IRQ 8–15 send it to both the slave (`0xA0`) and the master (`0x20`). Missing EOI means no further interrupts at that or lower priority. EOI must come *after* the device is serviced (e.g. after reading port 60h for the keyboard), not before.
- **Double EOI or EOI plus chain**: when chaining to the original handler (BIOS), that handler sends the EOI. Sending your own as well can acknowledge a different pending IRQ.
- **Not chaining when you should**: e.g. a replaced INT 8 that never calls the BIOS handler. The BIOS tick count stops, floppy motors never turn off, and DOS time freezes. If the PIT was reprogrammed faster, chain only at the original 18.2 Hz rate.
- **Calling DOS or BIOS from a hardware ISR**: DOS is not reentrant, so `printf`, file I/O and `malloc` are out. Interrupting DOS mid-call and re-entering it corrupts its state. TSRs must check the InDOS flag (INT 21h/34h) and the critical-error flag before calling DOS. In an ISR, set a flag or write to a buffer and let the main loop do the work.
- **Too much work in the ISR**: long handlers delay other IRQs and drop serial bytes or keystrokes. Keep handlers short.
- **`cli`/`sti` scope**: interrupts left disabled on a code path. A missing `_enable()` after an early `return` hangs the machine. Disabling interrupts for long stretches also counts.
- **Installing or restoring a vector non-atomically**: writing the IVT segment and offset separately with interrupts enabled. Use `_dos_setvect` / INT 21h AH=25h, or wrap with cli/sti.
- **Not saving the old vector** or restoring the wrong one.
- **Unmasking/masking the PIC incorrectly**: overwriting the whole IMR (`outp(0x21, 0xFE)`) instead of read-modify-write, which silently disables the keyboard, disk and other IRQs. The original mask also needs restoring on exit.

## 3. Real mode (Open Watcom 16-bit)

- **ISR declaration**: must be `void __interrupt __far handler(void)`. Watcom then saves all registers and loads DS. Calling functions from it needs care:
  - stack checking must be off (`-s`, or `#pragma off (check_stack)` around ISR code). The stack check compares against the *program's* stack bounds, but the ISR runs on whatever stack was active, so it fails spuriously and calls the stack-overflow handler from inside an interrupt.
  - code assuming SS == DS (the default) breaks on a foreign stack, because pointers to locals become wrong. Compile ISR-called code with `-zu`, or keep ISRs self-contained.
- **`_chain_intr(old)`** never returns, so code after it is dead. Store the old handler as `void (__interrupt __far *old)(void)`.
- **Near/far pointer mismatches**:
  - building a pointer to video memory as a near pointer in small model
  - `MK_FP` misuse
  - passing a near pointer where a far one is expected (or the reverse) in mixed-model code
  - casting `int` to a pointer
- **Segment wraparound**: far pointer arithmetic only changes the offset, so `p + n` wraps at 64 KB within the same segment. Buffers ≥ 64 KB need `__huge` pointers (huge model) or manual normalization.
- **Memory model too small**: big static arrays overflowing DGROUP (the "DGROUP exceeds 64K" link error, or a stack/heap collision at runtime). Suggest compact/large model or `_fmalloc` / `halloc`.
- **Stack size**: the default stack is small, and deep recursion or big local arrays overflow it silently with `-s`. Use `option stack=` on the link line (`wcl -k<size>`).
- **TSRs**: wrong paragraph count passed to INT 21h/31h. Too small corrupts the resident code; too large wastes conventional memory. Also: not freeing the environment block, and no check for already being installed (use the INT 2Fh multiplex).
- **Assuming segment register values**: e.g. that ES points at your data, or DS is unchanged after an INT call. Some BIOS calls clobber ES or BP.

## 4. Protected mode (DJGPP / DPMI)

- **Unlocked memory touched by ISRs**: CWSDPMI pages memory to disk, so a page fault inside a hardware ISR is fatal. Lock the handler code and every variable it touches:
  - `_go32_dpmi_lock_code(handler, (long)handler_end - (long)handler)` together with `_go32_dpmi_lock_data(&var, sizeof var)`. This only works if gcc keeps function order (`-fno-toplevel-reorder` or the function attributes), and it is easy to forget a variable.
  - Simpler: `int _crt0_startup_flags = _CRT0_FLAG_LOCK_MEMORY;`, which locks everything (and disables virtual memory).
- **Using raw function pointers as handlers**: a C function can't be a PM interrupt handler directly. Use `_go32_dpmi_allocate_iret_wrapper` + `_go32_dpmi_set_protected_mode_interrupt_vector`, or `_go32_dpmi_chain_protected_mode_interrupt_vector`, which adds a wrapper that chains. Wrappers must be freed on exit (`_go32_dpmi_free_iret_wrapper`).
- **Real-mode interrupts reflected to PM**: hardware IRQs that occur while the CPU is in real mode (during a DOS call) go to the real-mode vector first. DPMI reflects them to the PM handler, but the latency differs. For high-rate IRQs, mention real-mode callbacks or a real-mode stub. That's an advanced topic; flag it rather than requiring it.
- **Accessing conventional memory with a plain pointer**: `(char *)0xA0000` is *not* VGA memory under DJGPP, and writing there corrupts the program's own address space. Use one of:
  - `_farpokeb(_dos_ds, 0xA0000 + off, c)` / `movedata` / `dosmemput`
  - `__djgpp_nearptr_enable()` + `__djgpp_conventional_base`. This disables memory protection, so the program must check the return value, call `__djgpp_nearptr_disable()` when done, and re-read the base after any malloc, since it can change.
- **Passing pointers to real-mode services**: DOS and BIOS (`__dpmi_int`) can't see PM memory. Data must go through the transfer buffer (`__tb`, size `_go32_info_block.size_of_transfer_buffer`) or memory from `__dpmi_allocate_dos_memory`, copied with `dosmemput`/`dosmemget`. Watch for:
  - forgetting to set `r.x.ds`/`r.x.es` = `__tb >> 4` and the offset = `__tb & 0x0F`
  - not zeroing `__dpmi_regs` (a garbage SS:SP or flags value makes DPMI crash)
- **Selectors vs segments**: a real-mode segment value loaded into a PM segment register causes a GPF. Use `__dpmi_segment_to_descriptor`, or the pre-made `_dos_ds`.
- **I/O port helpers**: use `inportb`/`outportb` from `<pc.h>`. Hand-written inline asm that gets the AT&T operand order wrong is a common mistake.
- **Missing CWSDPMI at runtime**: "Load error: no DPMI". Not a code bug, but explain it if it comes up.

## 5. Hardware-specific (spot-check when relevant)

- **Keyboard (IRQ1)**: read port 60h in the ISR. On XT-class machines the key also has to be acknowledged via port 61h. Extended scancodes start with an E0 prefix, and break codes have bit 7 set. The BIOS keyboard buffer isn't filled unless you chain.
- **PIT**: program the mode/command byte (port 43h) before the divisor, send the divisor low byte then high byte to 40h, and restore divisor 0 (65536) on exit. A divisor of 1 is invalid in some modes.
- **VGA mode 13h**: set the mode with INT 10h AX=0013h and restore with INT 10h AX=0003h (or the saved mode). The framebuffer is at A000:0000 (one byte per pixel, 320×200). Draw during vertical retrace (port 3DAh bit 3) to avoid tearing, and wait for the *start* of retrace, not just "in retrace". Palette: write the index to 3C8h, then R, G, B (6-bit values) to 3C9h.
- **Serial (8250/16550)**: enable the FIFO only after detecting a 16550A. Enable OUT2 in the MCR, or IRQs never reach the PIC. Read IIR in a loop until "no interrupt pending".
- **Sound Blaster / DMA**: the buffer must not cross a 64 KB physical page boundary. In PM it must be in DOS memory and physically contiguous (`__dpmi_allocate_dos_memory`). Reset the DSP and check for the 0xAA response. Parse `BLASTER` instead of hard-coding 220h/IRQ5/DMA1.

## 6. C++

- **16-bit builds**: `<iostream>`, exceptions, RTTI and templates with many instantiations bloat code and DGROUP. Suggest `<stdio.h>` and builds without `-xs` (exception support) unless the lesson is about C++ itself.
- **Global constructors and destructors**: an object whose constructor hooks a vector, or whose destructor unhooks it, runs at an unclear point relative to `main`. More importantly, destructors don't run on `abort()`, Ctrl-Break or a crash. RAII for vector restore is good style but needs a backup plan for abnormal exits.
- **ISRs as member functions**: they can't be used directly. They must be static or free functions with the right calling convention (`__interrupt __far` in Watcom; a plain function wrapped by `_go32_*` in DJGPP).
- **`new` in ISRs or with locked memory** (DJGPP): allocations after startup aren't locked unless `_CRT0_FLAG_LOCK_MEMORY` is set.

## 7. Assembly

- **DS not set** at program start in an EXE: DS points at the PSP. In an ISR, DS is whatever the interrupted code had.
- **Clobbered registers**: an ISR that doesn't save and restore everything it touches (including flags behaviour and segment registers). Helpers called from C that don't preserve the registers the convention requires: BP/SI/DI/DS in 16-bit cdecl; EBX/ESI/EDI/EBP in DJGPP.
- **Wrong return instruction**: `ret` vs `retf` vs `iret`, and a mismatched stack cleanup (`ret n`).
- **Direction flag** left set (`std` without `cld`): breaks the caller's `rep movs` and the C library.
- **Stack misuse**: unbalanced push/pop on some path, no STACK segment in an EXE (the linker warns; SS:SP lands somewhere unfortunate), and a stack that's too small for nested interrupts.
- **Instructions beyond the target CPU**: NASM's `cpu` directive catches these at assembly time, so suggest setting it.
- **Multiplication and division edge cases**: `div` with DX not cleared (DX:AX ÷ r) causes a divide overflow, which raises INT 0. `idiv` needs `cwd`/`cdq` first.
- **Self-modifying code or code-segment writes** on 486+ without a jump to flush the prefetch queue. Rare in exercises, but mention it if seen.
