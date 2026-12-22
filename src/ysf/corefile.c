/* ysf/corefile.c — see ysf/corefile.h */
#include "ysf/corefile.h"
#include "strutil.h"

/* YSF_00508a60 (EAX): spaces and tabs taken out in place, a lead byte's successor kept whatever it is (a NUL there is copied and
 * passed over: retail reads on behind it) */
void str_strip_blanks(char *s)
{
    char *d = s;
    for (; *s; s++) {
        if (str_sjis_lead((uint8_t)*s)) {
            *d++ = *s++;
            *d++ = *s;
        } else if (*s != ' ' && *s != '\t') {
            *d++ = *s;
        }
    }
    *d = 0;
}
