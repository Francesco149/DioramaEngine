/* ysf/later.c — pointers to retail blocks whose own files are not in Felghana's build yet (the registry binds them). Whoever brings
 * the file named in a line into a module takes that line out. */
#include "gdamage.h"
#include "gload.h"
#include "rfont.h"
#include "gupdate.h"
#include "rview.h"

rview *g_view;                    /* rview.c */
rview_lens *g_lens;               /* rview.c */
gdamage_refs g_gdamage;           /* gdamage.c */
gload_refs g_gload;               /* gload.c */
gmapload_refs g_gmapload;         /* gload.c */
rbmfont *g_rm_font;               /* rmenu.c */
gupdate_refs g_gupdate;           /* gupdate.c (its update is in a part left out) */
