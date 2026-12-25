/*
 * Exercise: TODO(exercise): title
 * Target:   32-bit protected-mode DOS (DPMI), DJGPP
 *
 * Build: make      Run: make run      Clean: make clean
 */
#include <stdio.h>
#include <stdlib.h>
#include <dpmi.h>           /* __dpmi_* calls, __dpmi_regs */
#include <go32.h>           /* _go32_dpmi_* helpers, _dos_ds, __tb (transfer buffer) */
#include <pc.h>             /* inportb/outportb, inportw/outportw */
#include <sys/farptr.h>     /* _farpeekb/_farpokeb etc. with _dos_ds selector */
#include <crt0.h>           /* _crt0_startup_flags */

/*
 * Uncomment to lock all program memory at startup. Simplest way to keep
 * interrupt handlers from page-faulting under CWSDPMI's virtual memory.
 */
/* int _crt0_startup_flags = _CRT0_FLAG_LOCK_MEMORY; */

/*
 * TODO(exercise): describe the task here.
 */

int main(void)
{
    __dpmi_version_ret ver;

    if (__dpmi_get_version(&ver) == 0)
        printf("Exercise ready (DPMI %d.%02d).\n", ver.major, ver.minor);
    else
        printf("Exercise ready.\n");

    /* TODO(exercise): your code goes here. */

    return EXIT_SUCCESS;
}
