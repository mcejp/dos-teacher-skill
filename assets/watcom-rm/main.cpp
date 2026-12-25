/*
 * Exercise: TODO(exercise): title
 * Target:   16-bit real-mode DOS, Open Watcom v2 C++
 *
 * Build: make      Run: make run      Clean: make clean
 *
 * Note: in 16-bit builds, <iostream>, exceptions and RTTI add a lot of code
 * and data to a 64 KB-limited segment. <stdio.h> is the usual choice here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <dos.h>    /* _dos_getvect/_dos_setvect, _chain_intr, MK_FP, FP_SEG/FP_OFF, int86 */
#include <conio.h>  /* inp/outp, kbhit, getch */

/*
 * TODO(exercise): describe the task here.
 */

int main()
{
    printf("Exercise ready.\n");

    // TODO(exercise): your code goes here.

    return EXIT_SUCCESS;
}
