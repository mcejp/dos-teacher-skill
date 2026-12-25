; Exercise: TODO(exercise): title
; Target:   16-bit real-mode DOS .EXE, NASM (-f obj) + Open Watcom wlink
;
; Build: make      Run: make run      Clean: make clean
;
; Layout: separate code, data and stack segments (a "small"-style EXE).
; DOS sets CS:IP from ..start and SS:SP from the STACK segment; DS and ES
; point at the PSP on entry, so DS must be loaded before touching our data.

        bits 16
        cpu 8086                ; raise to 186/286/386/486 to match the target CPU

segment code

..start:
        mov ax, data
        mov ds, ax              ; DS -> our data segment (ES still -> PSP)

        mov dx, msg_ready
        mov ah, 09h             ; INT 21h/AH=09h: print '$'-terminated string at DS:DX
        int 21h

        ; TODO(exercise): your code goes here.

        mov ax, 4C00h           ; INT 21h/AH=4Ch: terminate with return code AL=0
        int 21h

segment data

msg_ready db 'Exercise ready.', 13, 10, '$'

segment stack stack
        resb 1024
stacktop:
