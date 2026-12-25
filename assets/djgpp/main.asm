; Exercise: TODO(exercise): title
; Target:   32-bit protected-mode DOS (DPMI), NASM (-f coff) linked by DJGPP gcc
;
; Build: make      Run: make run      Clean: make clean
;
; The DJGPP C runtime does the DPMI setup and calls _main, so libc
; functions are available. DJGPP C symbols carry a leading underscore.
; cdecl: arguments on the stack (right to left), caller cleans up, return
; value in EAX. Preserve EBX, ESI, EDI, EBP. EAX, ECX and EDX are scratch.
; Flat model: CS/DS/ES/SS cover the program's own memory. Conventional
; memory (e.g. VGA at 0xA0000) needs the _dos_ds selector or nearptr.

        bits 32
        cpu 386                 ; raise to 486/586/686 to match the target CPU

        extern _puts
        global _main

section .data

msg_ready db 'Exercise ready.', 0

section .text

_main:
        push ebp
        mov ebp, esp

        push dword msg_ready
        call _puts
        add esp, 4

        ; TODO(exercise): your code goes here.

        xor eax, eax            ; return 0
        pop ebp
        ret
