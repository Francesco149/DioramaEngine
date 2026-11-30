/* rh_hooks.c — port functions vs retail on IDENTICAL state, inside the running game.
 *
 *   --hook shadow:NAME[@N]   retail runs (authoritative); the port re-runs on the same inputs
 *                            and every Nth call (default 1) is compared; divergences logged
 *   --hook replace:NAME      the port runs INSTEAD of retail (hybrid mode)
 * Hooks are call-site rewrites (all direct E8 calls to the VA). A port function never calls its
 * own retail VA. Add a function = one pre/post/rep set + one table row (+ rhost.py VERIFY_HOOKS).
 * Report lines (parsed by rhost.py verify):
 *   hook-result shadow NAME calls=C diverge=D skipped=S compared=K [first: ...]
 *
 * STACK-NEUTRAL TRAMPOLINE. Retail reads uninitialized stack (FUN_00437d30 uploads a vertex
 * from a stale local), so a hook must leave retail's stack exactly as a direct call would. The
 * call site jumps to a per-hook entry stub that touches nothing below ESP: it saves the
 * registers, switches to the hook stack [HOOK_LO, HOOK_TOP) (inside the main stack reservation,
 * between rh_scrub.c's system stack and retail's), runs hook_enter (pre-snapshots, or the port
 * itself in replace mode), comes back and enters retail AT THE CALLER'S ESP with only the
 * return-address slot swapped for the post stub. Post: switch to the hook stack, put the
 * caller's return address back into the (now dead) slot, run hook_leave (the port on the
 * pre-state + compare, retail's outcome restored), return with retail's eax/edx. Host frames,
 * snapshots and the port never touch retail's stack. NESTING: a port function may call retail
 * code (an unported callee, a draw callback) that enters another hook; a stub entered while ESP is
 * already off retail's stack (the hook stack, or the sound fiber's) stays where it is instead of
 * resetting to HOOK_TOP, and the single-slot globals are put back for the outer frame afterwards.
 * (Callee-cleaned bytes per hook: `pops`.) X87 RETURNS (`fret`): retail's st0 is popped into a slot by
 * the post stub before any host code runs (host code needs an empty x87 stack) and reloaded on the way
 * out; in replace mode the port's double is loaded into st0. */
#include <math.h>
#include "rhost.h"
#include "nnk.h"
#include "mbcs.h"
#include "pacer.h"
#include "sysapi.h"
#include "ini.h"
#include "ginifile.h"
#include "crandom.h"
#include "drawlist.h"
#include "d3dbuf.h"
#include "rstate.h"
#include "rshader.h"
#include "rxform.h"
#include "rmesh.h"
#include "rview.h"
#include "rscene.h"
#include "rflush.h"
#include "rsprite.h"
#include "rtext.h"
#include "crt.h"
#include "gminit.h"
#include "crtm.h"
#include "strutil.h"
#include "image.h"
#include "rfont.h"
#include "rmenu.h"
#include "rhud.h"
#include "rshop.h"
#include "rcredits.h"
#include "rpicture.h"
#include "rtitle.h"
#include "rfx.h"
#include "ractor.h"
#include "ranim.h"
#include "rlocus.h"
#include "rdialog.h"
#include "rparticles.h"
#include "rgoxx.h"
#include "gmath.h"
#include "ani.h"
#include "rani.h"
#include "rwndtext.h"
#include "system.h"
#include "d3denum.h"
#include "gframe.h"
#include "gobj.h"
#include "gload.h"
#include "rinput.h"
#include "rcursor.h"
#include "gwnd.h"
#include "gdispatch.h"
#include "gemotion.h"
#include "gwndtext.h"
#include "gwnddialog.h"
#include "gwndzzz.h"
#include "gmgrid.h"
#include "gmpanel.h"
#include "gwnddialognew.h"
#include "gxx.h"
#include "gactor.h"
#include "gactmove.h"
#include "gactpush.h"
#include "gactdraw.h"
#include "gacttick.h"
#include "ghit.h"
#include "gai.h"
#include "gcast.h"
#include "gactidle.h"
#include "gmotion.h"
#include "genemy_a.h"
#include "genemy_b.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gaistep.h"
#include "gsound.h"
#include "geffect.h"
#include "gdamage.h"
#include "genemy_f.h"
#include "genemy_g.h"
#include "gaim.h"
#include "genemy_e.h"
#include "genemy_h.h"
#include "gscript.h"
#include "genemy.h"
#include "gactpl.h"
#include "gxxnew.h"
#include "gregion.h"
#include "gfade.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "crt.h"
#include "rh_msvccrt_rows.h"
#include "rh_gquit_rows.h"
#include "rh_gquitdev_rows.h"
#include "rh_gteardown_rows.h"
#include "rh_gshot_rows.h"
#include "rh_gb7u_rows.h"
#include "rh_gb7s_rows.h"
#include "rh_gb8a_rows.h"
#include "rh_gb8m_rows.h"
#include "rh_gb8u_rows.h"
#include "rh_gb8s_rows.h"

typedef struct hframe hframe;
typedef struct {
    const char *name; uint32_t va;
    uint8_t pops;                        /* bytes the retail function pops on return (thiscall/stdcall args) */
    void (*pre)(hframe *);               /* shadow: before retail runs (snapshots) */
    void (*post)(hframe *);              /* shadow: after — the port on the pre-state, compare */
    void (*rep)(hframe *);               /* replace: the port instead of retail (NULL: shadow only) */
    uint8_t fret;                        /* returns a double in st0 (rows: `.fret = 1`) */
    uint8_t entry;                       /* reached through pointers (a render task): replace also jmps from the entry */
    uint8_t tail;                        /* reached by tail calls (`jmp va`): those redirected too (shadow and replace) */
    int mode;                            /* 0 off, 1 shadow, 2 replace */
    uint32_t every;
    long calls, compared, diverge, skipped; char first[256];
} hook_t;
struct hframe {
    hook_t *h;
    uint32_t esp, ret;                   /* ESP at entry (→ the return address), the return address */
    uint32_t eax, ecx, edx;              /* registers at entry (thiscall: ecx = this) */
    uint32_t a[16];                      /* stack arguments at entry (callees may overwrite their own) */
    uint32_t r_eax, r_edx;               /* the results */
    double r_st0;                        /* … and st0 (fret hooks) */
    int cmp;                             /* this call is compared */
    void *buf; size_t n; uint32_t aux[8];   /* per-hook scratch (pre → post) */
};

static hook_t H[];
enum { H_NNK_HASH, H_NNK_DECRYPT, H_NNK_FIND, H_NNK_OPEN, H_NNK_READ, H_PACER_MEASURE, H_PACER_SUBSTEP, H_PACER_INIT, H_INI_INT, H_INI_FLOAT, H_INI_STR,
       H_RND_INIT, H_RND_RELOAD, H_RND_U32, H_RND_U15, H_RND_DISCARD,
       H_DRAW_ALLOC, H_DRAW_ALLOC_N, H_DRAW_SORT_DEPTH, H_DRAW_SORT_BATCH,
       H_VB_CREATE, H_VB_LOCK_RING, H_VB_UNLOCK, H_VB_RELEASE, H_IB_CREATE, H_IB_LOCK, H_IB_LOCK_RING, H_IB_UNLOCK, H_IB_RELEASE,
       H_RS_TEX, H_RS_TSS, H_RS_SHADER, H_RS_INVALIDATE, H_RS_SAMPLER, H_RS_SELECT, H_RS_SELECT_CACHED, H_RS_DEFAULTS,
       H_RS_LOAD_SHADERS, H_RS_RELEASE_SHADERS, H_RS_UP_WORLD, H_RS_UP_LIGHTS, H_RS_UP_CAMERA, H_RS_UP_CAMERA2,
       H_RS_MAT_SHADER, H_RS_MESH_END, H_RS_DRAW_MESH, H_RS_FLUSH, H_RS_MESH_MATERIAL, H_RS_SET_STREAM,
       H_RS_DIP, H_RS_FRUSTUM, H_RS_LIGHT_WORLD, H_RS_DRAW_MODEL, H_RS_DRAW_MODEL_CULLED, H_RS_WALK, H_RS_WALK_CULLED,
       H_RS_DRAW_TREE, H_RS_DRAW_TREE_MORPHED,
       H_RS_VB_TL_DS, H_RS_VB_TL_D_T1, H_RS_VB_TL_DS_T1, H_RS_VB_TL_DS_T2, H_RS_VB_QUADS, H_RS_IB0, H_RS_IB1, H_RS_IB2, H_RS_IB3,
       H_RS_SCREEN_SCALE, H_RS_ASPECT_X, H_RS_ASPECT_Y, H_RS_FIT, H_RS_FIT_X, H_RS_FIT_Y, H_RS_CHANNEL_DRAW,
       H_VB_PUT, H_RT_SNAP, H_RT_DRAW,
       H_CRT_QSORT, H_STR_PREFIX, H_STR_PARSE, H_RECT_CLIP, H_RT_TAG, H_RT_GLYPH_FIND, H_RT_GLYPH_SLOT, H_RT_GLYPH_COMPACT,
       H_RT_GLYPH, H_RT_SPACES, H_RT_SET_FONT, H_RT_BLIT, H_RT_LAYOUT, H_RT_MEASURE,
       H_STR_HEXDIGIT, H_RF_BUILD, H_RF_MEASURE, H_RF_DRAW, H_RF_SYS_MEASURE, H_RF_SYS_DRAW, H_RS_COLOR_MUL, H_STR_SUBST_FIND, H_STR_SUBST_APPLY,
       H_RS_CH_COLORS, H_RS_CH_FADE, H_RM_PANEL2, H_RM_PANEL3A, H_RM_PANEL3B, H_RM_GRID20, H_RM_GRID9, H_RM_GRID8, H_RM_GRID15,
       H_RM_GAUGE, H_RM_PAIR, H_RM_STATUS, H_RM_TABS, H_RM_INFOBAR, H_RM_CGRID12, H_RM_CGRID32, H_RM_CGRID24, H_RS_CH_RECT, H_RM_FLAG_GROUP, H_RM_FLAGS_PANEL, H_RM_SAVE_LIST, H_RM_STATS, H_RM_STATS_PREVIEW, H_RM_STATS_PREVIEW_EQ,
       H_PS_EQUIP_FX, H_PS_STATS_WITH, H_RS_CH_UV, H_RM_MENU,
       H_RS_QUAD, H_RS_CH_RESET, H_RS_CH_TEX, H_RS_CH_MODE, H_HUD_TEXT, H_HUD_TIME, H_HUD_DRAW, H_RM_ICON15, H_RM_ICON20,
       H_PS_ITEM_PRICE, H_RS_CH_TEXT, H_SH_CGRID12, H_SH_CGRID4, H_SH_LIST, H_SH_PANEL, H_SH_PANEL2, H_SH_QTY, H_SH_UPGRADE,
       H_SH_UPANEL, H_SH_URESULT, H_SH_DRAW, H_RS_VB_QUADS_VS3, H_VB_PUT2, H_HUD_QUADS, H_HUD_GAUGE, H_HUD_BAR, H_HUD_TASK, H_CREDITS_DRAW, H_RS_CH_TEX_ID, H_PIC_DRAW, H_APPROACH, H_FMT_TIME, H_TITLE_RANK, H_TITLE_DRAW,
       H_RS_GLOW, H_RS_VB_TRIS_VS17, H_BOSS1_DRAW, H_FX_SPIN, H_FX_RIBBON, H_SKY_DRAW, H_SKY_UPDATE, H_EFFECT_UPDATE, H_POPUP_UPDATE,
       H_ANIM_POSE, H_ACTOR_DRAW, H_BOSS1_PART, H_FX_PARTICLE, H_POPUP_DRAW, H_FX_BILL, H_FX_BILL_SHADOW,
       H_RS_FIT_WIDE, H_RS_FIT_WIDE_Y, H_TITLE_PREVIEW, H_FLASH_DRAW, H_BANNER_DRAW, H_LOCUS_DRAW, H_LOCUS_TRAIL, H_DIALOG_DRAW, H_DIALOG_CUE, H_RIPPLES_DRAW,
       H_VEC3_LEN, H_VEC3_NORM, H_GOXX_TRAIL, H_GOXX_FLARE,
       H_ANI_GET, H_ANI_LOAD, H_ANI_FIND, H_ANI_FRAME, H_ANITEX_CREATE, H_ANITEX_UPLOAD, H_IMG32_CLEAR, H_IMG16_CLEAR,
       H_IMG32_RLE, H_IMG16_RLE, H_WNDTEXT_DRAW, H_RD_ENUM, H_RD_CLAMP, H_RD_CAPS, H_RD_INIT,
       H_FRAME_PRE, H_RS_SCENE_RESET, H_RS_C3_RESET, H_RS_LIGHTS_RESET,
       H_GLOAD, H_GLOAD_CKPT, H_NNK_ENCRYPT, H_FPU_SETUP, H_FOG_PARAM, H_FOG_SLOT, H_FOG_PUT, H_ANI_FREE,
       H_RV_BUILD, H_RV_PLANES, H_INV_SQRT, H_RV_LOOK, H_RV_FOLLOW,
       H_GCAMS_RESET, H_GCAMS_SLOT, H_GCAMS_FIRST, H_FOG_RESET, H_GENTRIES_RESET, H_GCAM_RESET, H_GZONE_RESET, H_GENTRY_RESET,
       H_BOX_TEST, H_BOX_TEST_ROT, H_BOX_CLAMP, H_BOX_CLAMP_ROT, H_EASE, H_EASE01, H_GCAM_SUBJECT, H_GSHAPE_XFORM, H_GCAM_SPEC_EVAL,
       H_GCAM_TERMS, H_GCAMS_PICK, H_GCAMS_UPDATE, H_FOG_COLOR, H_FOG_BLEND, H_GENTRY_EXIT, H_GENTRIES_UPDATE, H_GENV_UPDATE,
       H_GSTEP, H_FADE_UPDATE, H_FADE_DONE, H_GAME_UPDATE, H_PUMP, H_RENDER_SETUP, H_RS_CLEAR, H_RIPPLES_UPDATE, H_LIGHTS_UPLOAD, H_MESH_HOME,
       H_MESH_XFORM, H_INPUT_POLL, H_STICK_ANGLE, H_CURSOR_UPDATE, H_CURSOR_DRAW, H_CURSOR_PLACE, H_ADD_CLAMP01, H_CURSOR_STICK, H_INPUT_CLEAR, H_DEC_COUNTS, H_MESH_UPDATE, H_PARTICLE_UPDATE, H_SCRIPT_UPDATE, H_DEMO_UPDATE,
       H_ACTOR_UPDATE, H_XX_UPDATE, H_EMOTION_UPDATE, H_WNDTEXT_UPDATE, H_DIALOG_UPDATE, H_WNDZZZ_UPDATE, H_TA_START, H_TITLE_EXTRA, H_WNDZZZ_DRAW, H_TA_REC_STAGE, H_TA_REC_RUN, H_TITLE_PICK, H_WNDZZZ_NEW, H_WNDZZZ_OPEN, H_WNDZZZ_DEL, H_MAIN2_UPDATE,
       H_XX_DRIFT, H_XX_FLOOR, H_XX_BANNER, H_XX_SPIN, H_XX_ATTACK, H_XX_PUFF, H_XX_LIGHT, H_XX_SPRING, H_XX_TRAIL, H_XX_FLARE, H_XX_PIC, H_XX_CLIMB, H_RAY_TRI, H_VIEW_SEES, H_VIEW_CONE, H_PLAYER_DIE, H_PLAYER_LIVE, H_PLAYER_LIVE1, H_STEP_SE, H_ACT_DIE1, H_GSH_PUT, H_GSH_DECAL, H_GSH_BLOB, H_GSH_MESH, H_GSH_CNODE, H_GSH_CBOX, H_GSH_TO_LOCAL, H_GSH_SET, H_GSH_TRIS, H_PLS_STATE, H_PLS_ATTACK, H_PLS_STATUS, H_PLS_SKIN, H_PLS_ASO, H_PLS_ENV, H_PLS_SWORD, H_PLS_COMBO, H_PLS_FOLLOW, H_XNL_TRIS, H_XNL_AIM, H_XNL_ATK, H_XNL_PROJ, H_XNL_WADE, H_PT_STEP, H_PT_CSCALE, H_PT_CURVE, H_PT_ALPHA, H_PLI_STADD, H_PLI_CURE, H_PLI_REVIVE, H_PLI_ITEM, H_PLI_RETRY, H_PLI_TITLE, H_PLI_BANNER, H_PLI_DNEW, H_PLI_DSETUP, H_PLI_DADD, H_PLI_DLAYOUT, H_PLI_DINPUT, H_PLI_RTINIT, H_PLI_PNEW, H_PLI_PSET, H_PLI_FLASH, H_AN_NEW, H_AN_ID, H_AN_INIT, H_AN_ANIM, H_AN_CHAN, H_AN_CHANREL, H_AN_PRELOAD, H_AN_FXPRE, H_AN_RIBBON, H_AN_SPAWNC, H_AN_SPAWN, H_AN_PLPLACE, H_AN_MAPPLACE, H_AN_KIND, H_AN_PATHSET, H_AN_PATHPICK, H_AN_CURTURN, H_AN_DTOR, H_AN_DELETE, H_XN_NEW, H_XN_RANDOM_MOD, H_XN_RAND_DIR, H_XN_RAND_RING, H_XN_MAT_AXIS, H_XN_DRIFT, H_XN_ITEM, H_XN_TRAIL, H_XN_FLOOR, H_XN_PUFF, H_XN_DUST, H_XN_SPARKLE, H_XN_BOUNCE, H_XN_SPLASH, H_XN_BLOOD, H_XN_DRIP, H_XN_PRINT, H_XN_ITEMS, H_XN_PICKUPS, H_XN_PICKUPS_RGB, H_XN_PUFFS, H_XN_BLOW, H_XN_PROJ, H_XX_ITEM, H_XX_WAKES, H_XX_MIRROR, H_RIPPLE_TURNED, H_RIPPLE, H_RV_DEPTH, H_RS_LIGHT_SET, H_ASTATE1, H_ASTATE0, H_AMOVE, H_APUSH, H_ADRAW, H_ATICK, H_HIT, H_HIT_PLAYER, H_HIT_ACTOR, H_HIT_OBJECT, H_HIT_START, H_ANG_WRAP, H_ANG_DELTA, H_ANG_TURN, H_ANG_NORM, H_RAY_INIT, H_SWEEP_INIT, H_COLL_TEST, H_CONTACT_SEEN, H_CHAN_BIAS,
       H_CHAN_UPLOAD, H_CHAN_QUAD, H_CHAN_FACE, H_SCREEN_UNSCALE, H_FALL_CURVE, H_ACTOR_SQRT, H_VEC3_EQ, H_MOT_VALUE,
       H_RAY_CAST_A, H_RAY_CAST_C, H_RAY_TO_LOCAL, H_RAY_SET, H_RAY_HIT_WORLD, H_TRI_FINISH, H_PLANE_SET, H_TRI_CENTER, H_MESH_RAY_A,
       H_MESH_RAY_C, H_CNODE_RAY, H_CPAIRS_PUSH, H_CPAIRS_GROW, H_CBOX_ENDS, H_CBOX_SEG, H_CPAIRS_RAY, H_PLANE_RAY, H_TRI_HAS_POINT,
       H_SWEEP_MESHES, H_SWEEP_TO_LOCAL, H_SWEEP_TO_WORLD, H_SWEEP_SET, H_MESH_SWEEP_A, H_CNODE_SWEEP, H_CBOX_ENDS_R, H_SWEEP_SLIDE,
       H_SWEEP_CONTACTS, H_TRI_SCALE, H_SKIP_PUSH, H_HITS_PUSH, H_SEG_UNIT, H_SEG_UD, H_PLANE_DIST, H_PLANE_PROJECT, H_SEG_PLANE_RAY,
       H_SEG_PLANE_DIST, H_SEG_PLANE_PROJECT, H_SEG_INIT, H_SEG_SPHERE, H_LINE_NEAR, H_SEG_NEAR, H_TRI_EDGE_NEAR, H_SEG_WITHIN,
       H_TRI_SPHERE_NEAR,
       H_ACT_MOTION, H_ACT_IDLE, H_ACT_AI_MOVE, H_ACT_WANDER, H_ACT_HOVER, H_ACT_NEAR_GROUND, H_ANG_TOWARD, H_ACT_ROT_Y,
       H_MOT_STEP, H_MOT_START, H_MOT_FRAMES, H_MOT_FXA, H_MOT_FXB, H_MOT_SE, H_ACT_SE, H_MOT_ENTRY, H_MOT_SHIFT, H_MOT_FLAG, H_CHAN_CLEAR,
       H_ACT_BLEND, H_MOT_TAKEOFF, H_MOT_DUST, H_MOT_ATTACK, H_MOT_PUSH, H_MOT_CMP, H_PS_EQUIPPED,
       H_EN5, H_EN11, H_EN50, H_EN51, H_EN52, H_EN55, H_EN60, H_EN14, H_EN15, H_EN16, H_EN17, H_EN31, H_EN32, H_EN36, H_EN39, H_EN44,
       H_AI_PRESTEP, H_AI_EVENT, H_AI_HIT, H_AI_DIE, H_ACTORS_FELL, H_FX_SPAWN,
       H_DMG_ROLL, H_DMG_PLAYER, H_DMG_ALLY, H_HURT_PLAYER, H_HURT_ACTOR, H_BOOST_ADD, H_DMG_NUMBER, H_PAD_CUE, H_PARTICLE_HIT, H_EXP_AWARD, H_HP_ADD, H_HP_HUD, H_HIT_STOP,
       H_FX_PLACE, H_PSYS_INIT, H_PSYS_RING, H_RAND_CONE, H_VEC_TURN, H_BASIS_FROM, H_ROT_AXES, H_FX_RSCALE, H_EFFECT_NEW, H_PARTICLE_NEW,
       H_GOBASE_INIT,
       H_GS_PLAY, H_GS_PLAY_AT, H_GS_LOAD, H_GS_QUEUE, H_GS_QUEUE_AT, H_GS_SLOT, H_GS_RESTORE, H_GS_BANK_LOAD, H_GS_BANK_CREATE, H_GS_VOICE_CTOR, H_GS_VOICE_INIT, H_GS_EAX, H_GS_WAVE_LOAD, H_GS_WAVE_FREE, H_GS_WAVE_UPLOAD,
       H_EN59, H_EN68, H_EN69, H_EN70, H_EN18, H_EN28, H_EN29, H_EN38, H_EN45, H_EN49, H_EN27, H_EN20, H_EN41, H_EN37, H_EN47, H_AIM_TURN, H_AIM_THROW, H_ATAN2_F,
       H_CH_TARGET, H_CH_OFFSET, H_CH_RETARGET, H_LANTERN_DRAW, H_CH_BLINK, H_SH_URES_RESET, H_SH_ICON_RESET, H_CH_STEP, H_CH_FLASH, H_CH_HIT,
       H_MG_U9, H_MG_U8, H_MG_U15, H_MG_U20, H_MG_U12, H_MG_T9, H_MG_T8, H_MG_T15, H_MG_T15S, H_MG_T20, H_MG_T12,
       H_MG_R9, H_MG_R8, H_MG_R15, H_MG_R20, H_MG_R12, H_MG_C9, H_MG_C8, H_MG_C15, H_MG_C20, H_MG_C12,
       H_MP_TABS_U, H_MP_TABS_R, H_MP_TABS_C, H_MP_SAVE_NAME, H_MP_SAVE_C, H_MP_STATUS_C,
       H_MN_FIRST, H_MN_SAVES_U = H_MN_FIRST, H_MN_SAVES_R, H_MN_STATUS_U, H_MN_SLIDER_U, H_MN_SLIDER_D, H_MN_INFO_U, H_MN_INFO_ITEM, H_MN_PICK_U, H_MN_PICK_R, H_MN_STATUS_R, H_MN_SLIDER_SET, H_MN_FRAME, H_MN_P3A_U, H_MN_P3B_U, H_MN_P2_U, H_MN_P3A_R, H_MN_P3B_R, H_MN_P2_R, H_MN_P3A_C, H_MN_P3B_C, H_MN_P2_C, H_MN_FLAGS_U, H_MN_FLAGS_R, H_MN_FLAGS_W, H_MN_FLAGS_REL, H_MN_FLAGS_C, H_MN_CG32_U, H_MN_CG24_U, H_MN_CG32_R, H_MN_CG24_R, H_MN_CG32_C, H_MN_CG24_C, H_MN_STEP,
       H_SH_FIRST, H_SH_TOGGLE = H_SH_FIRST, H_SH_NEW, H_SH_OPEN, H_SH_STEP, H_SH_INFO, H_SH_INFO_R, H_SH_STATS_R, H_SH_QTY_T, H_SH_QTY_R, H_SH_QTY_U, H_SH_P2_C, H_SH_P2_R, H_SH_P2_U, H_SH_LIST_T, H_SH_LIST_R, H_SH_LIST_U, H_SH_C12_C, H_SH_C12_R, H_SH_C12_U, H_SH_C4_C, H_SH_C4_R, H_SH_C4_U, H_SH_PN_R, H_SH_PN_U, H_SH_PN_C, H_SH_TEXT, H_SH_SPR, H_SH_TOP_S, H_SH_TOP_U, H_SH_URF, H_SH_UFREE, H_SH_URES_R, H_SH_URES_U, H_SH_UP_U, H_SH_UP_C, H_SH_UG_R, H_SH_UG_U, H_SH_UG_C, H_SH_LAST = H_SH_UG_C,
       H_BS_FIRST, H_BS_B1UPD = H_BS_FIRST, H_BS_B1THINK, H_BS_STATS, H_BS_KSCALE, H_BS_SPIN, H_BS_RSHIFT, H_BS_RHEAD, H_BS_RCENTER, H_BS_COLL, H_BS_NODE, H_BS_B2UPD, H_BS_B2PICK, H_BS_B2SETUP, H_BS_BLUR, H_BS_FSIN, H_BS_FCOS, H_BS_AWARD, H_BS_MIRROR, H_BS_B3UPD, H_BS_B3THINK, H_BS_B3NEXT, H_BS_B3AIM, H_BS_B3CRACK, H_BS_B3TX, H_BS_B3TZ, H_BS_B3FLOOR, H_BS_B3SETUP, H_BS_B3NEW, H_BS_B3DTOR, H_BS_B3DEL, H_BS_B3CMD, H_BS_B1NEW, H_BS_B1SETUP, H_BS_B1DTOR, H_BS_B1DEL, H_BS_B2NEW, H_BS_B2DTOR, H_BS_B2DEL, H_BS_B4UPD, H_BS_B4THINK, H_BS_B4SUMS, H_BS_B4SUM, H_BS_B4ROCKS, H_BS_B4GUARD, H_BS_B4DRAW, H_BS_B4SETUP, H_BS_B4NEW, H_BS_B4DTOR, H_BS_B4DEL, H_BS_B4LOST, H_BS_B4TEXR, H_BS_B4CMD, H_BS_B3DRAW, H_BS_B5UPD, H_BS_B5THINK, H_BS_B5PICK, H_BS_B5SUMS, H_BS_B5SHELL, H_BS_B5GLOB, H_BS_B5FSIN, H_BS_B5FCOS, H_BS_B5DRAW, H_BS_B5SETUP, H_BS_B5NEW, H_BS_B5DTOR, H_BS_B5DEL, H_BS_B5TEXR, H_BS_B5CMD, H_BS_LAST = H_BS_B5CMD,
       H_GAUGE_DRAW, H_RESOLVE, H_RESOLVE_FLUSH,
       H_SV_FIRST, H_SV_DEL = H_SV_FIRST, H_SV_SAVE, H_SV_INFO, H_SV_LOAD, H_SV_RESET, H_SV_CRCT, H_SV_CRCW, H_SV_CRC, H_SV_SEED,
       H_DW_FIRST, H_DW_NEW = H_DW_FIRST, H_DW_END, H_DW_START, H_DW_TITLE, H_DW_MOVIE, H_DW_TSTEP, H_DW_STEAM, H_DW_TAUNL, H_DW_PICS, H_DW_MESH, H_DW_LAST = H_DW_MESH,
       H_GT_FIRST, H_GT_INIT = H_GT_FIRST, H_GT_EFFECTS, H_GT_PRELOAD, H_GT_SUBST, H_GT_TFONT, H_GT_MFONT, H_GT_ENTRIES, H_GT_FOG, H_GT_CAMS, H_GT_IMG, H_GT_MODEL, H_GT_LAST = H_GT_MODEL,
       H_CC_FIRST, H_CC_LOAD = H_CC_FIRST, H_CC_REL, H_CC_FIND, H_CC_RES, H_CC_TEXFREE, H_CC_TEXLOAD, H_CC_MDLGET, H_CC_ENTFREE, H_CC_MATSFLAG, H_CC_LAST = H_CC_MATSFLAG,
       H_WG_FIRST, H_WG_M2NEW = H_WG_FIRST, H_WG_M2OPEN, H_WG_SNEW, H_WG_SSETUP, H_WG_SDUMMY, H_WG_BQUEUE, H_WG_MAPGO, H_WG_XX31, H_WG_XXDTOR, H_WG_LAST = H_WG_XXDTOR,
       H_DL_FIRST, H_DL_SCN = H_DL_FIRST, H_DL_SL, H_DL_BGM, H_DL_TA, H_DL_TAC, H_DL_TA2, H_DL_TA2C, H_DL_EFTN, H_DL_EFTL, H_DL_LAST = H_DL_EFTL,
       H_GP_BUILD,
       H_GM_FIRST, H_GM_0 = H_GM_FIRST, H_GM_1, H_GM_2, H_GM_3, H_GM_4, H_GM_5, H_GM_6, H_GM_7, H_GM_8, H_GM_9, H_GM_10, H_GM_11, H_GM_12, H_GM_13, H_GM_14, H_GM_15, H_GM_16, H_GM_17, H_GM_18, H_GM_19, H_GM_20, H_GM_21, H_GM_22, H_GM_23, H_GM_24, H_GM_25, H_GM_26, H_GM_27, H_GM_28, H_GM_29, H_GM_LAST = H_GM_29,
       H_DT_FIRST, H_DT_RT_RELEASE = H_DT_FIRST, H_DT_CHAN_TEXT_FREE, H_DT_SPRITE_TEX_FREE, H_DT_INFOBAR_TEX_FREE, H_DT_EFFECT_CHECK, H_DT_EFFECT_DTOR, H_DT_EFFECT_DELETE, H_DT_LOCUS_DTOR, H_DT_LOCUS_DELETE, H_DT_MESH_DTOR, H_DT_MESH_DELETE, H_DT_PARTICLE_DTOR, H_DT_PARTICLE_DELETE, H_DT_POPUP_DTOR, H_DT_POPUP_DELETE, H_DT_SCRIPT_DTOR, H_DT_SCRIPT_DELETE, H_DT_SKY_DELETE, H_DT_DEMO_DTOR, H_DT_DEMO_DELETE, H_DT_DIALOG_DTOR, H_DT_DIALOG_DELETE, H_DT_MAIN2_DTOR, H_DT_MAIN2_DELETE, H_DT_SHOP2_DTOR, H_DT_SHOP2_DELETE, H_DT_WNDTEXT_DTOR, H_DT_WNDTEXT_DELETE, H_DT_XX_DELETE, H_DT_LAST = H_DT_XX_DELETE,
       H_GR_FIRST, H_GR_ANIM_CTL_INIT = H_GR_FIRST, H_GR_ANIM_CTL_RESET, H_GR_MIRROR_FMT_OK, H_GR_MIRROR_TARGET, H_GR_MIRROR_RELEASE, H_GR_RIBBON_MESH, H_GR_RIBBON_INIT, H_GR_COCT_FREE, H_GR_COCT_TREE_FREE, H_GR_CPART_FREE, H_GR_COCT_LOAD, H_GR_RT_TEX_CLEAR, H_GR_RT_SETUP, H_GR_LAST = H_GR_RT_SETUP,
       H_G2_FIRST, H_G2_TITLE_PICK_NEW = H_G2_FIRST, H_G2_TITLE_PICK_TA, H_G2_TITLE_PICK_LOAD, H_G2_TITLE_PICK_OPT, H_G2_TITLE_DIFF0, H_G2_TITLE_DIFF1, H_G2_TITLE_DIFF2, H_G2_TITLE_MODE_PICK2, H_G2_TITLE_PICK_STANDARD, H_G2_TA_STAGE_BEGIN, H_G2_DEMO_MAP_SET, H_G2_DIALOG_PICK, H_G2_DIALOG_MSG, H_G2_EFFECTS_SL2_LOAD, H_G2_SL2_LOAD, H_G2_TEX_REHOOK, H_G2_RC_PURGE, H_G2_PARTICLE_HIT_START, H_G2_BOSS2_DRAW, H_G2_SKYBOX_SETUP, H_G2_MAIN2_CLEAR0_A, H_G2_MAIN2_CLEAR0_B, H_G2_TITLE_PICK_CATA, H_G2_TITLE_DIFF_AGAIN, H_G2_TITLE_BACK, H_G2_LAST = H_G2_TITLE_BACK,
       H_GA_FIRST, H_GA_VOL_MB = H_GA_FIRST, H_GA_FADE_ALL, H_GA_VOL_MUSIC, H_GA_VOL_SE, H_GA_INIT_STREAMS, H_GA_CHAN_SET, H_GA_CHAN_FADE, H_GA_CMD_PLAY, H_GA_CMD_VOLUME, H_GA_COMMIT, H_GA_BANK_CTOR, H_GA_VOICE_PICK, H_GA_BANK_PLAY, H_GA_BANK_FADE, H_GA_BANK_VOLUME, H_GA_BANK_TICK, H_GA_OGG_TAG, H_GA_OGG_VOLUME, H_GA_OGG_PLAY, H_GA_OGG_STOP, H_GA_STREAM_CTOR, H_GA_OGG_CTOR, H_GA_OGG_EXT, H_GA_MUSIC_PLAY, H_GA_OGG_CLOSE, H_GA_OGG_DECODE, H_GA_OGG_REFILL, H_GA_OGG_OPEN, H_GA_CB_READ, H_GA_CB_SEEK, H_GA_CB_CLOSE, H_GA_CB_TELL, H_GA_THREAD, H_GA_THCHECK, H_GA_PAUSE, H_GA_OGG_RESUME, H_GA_LAST = H_GA_OGG_RESUME,
       H_GB_FIRST, H_GB_CMDLINE_PARSE = H_GB_FIRST, H_GB_IME_DISABLE, H_GB_IME_ATTACH, H_GB_CURSOR_SCALE, H_GB_EXE_DIR_CWD, H_GB_RD_ASPECT, H_GB_MAKE_DIRS, H_GB_SCENE_FLAG_SET, H_GB_WINDOW_ORIGIN, H_GB_DINPUT_INIT, H_GB_PAD_OPEN, H_GB_MOUSE_OPEN, H_GB_KBD_OPEN, H_GB_PAD_ENUM_DEV, H_GB_PAD_ENUM_AXIS, H_GB_INPUT_CONFIG, H_GB_STICK_DEADZONE, H_GB_RC_INIT, H_GB_RC_LIST_INIT, H_GB_RC_LIST_RESERVE, H_GB_FRAME_QUANTUM, H_GB_PACER_QUANTUM, H_GB_RENDERER_INIT, H_GB_VIEW_DEFAULTS, H_GB_RD_STRETCH_OFF, H_GB_GLYPH_INIT, H_GB_MEM_TRIM, H_GB_PAD_FX_CREATE, H_GB_PAD_FX_DESC, H_GB_LAST = H_GB_PAD_FX_DESC,
       H_GD_FIRST, H_GD_POST_INIT = H_GD_FIRST, H_GD_RESET, H_GD_BUF_CREATE, H_GD_BUF_RELEASE, H_GD_TEX_RESTORE_ALL, H_GD_TEX_LOSE_ALL, H_GD_TEX_RESTORE, H_GD_TEX_LOSE, H_GD_TEX_LOST, H_GD_B1_LOST, H_GD_B2_LOST, H_GD_B3_LOST, H_GD_B5_LOST, H_GD_B7_LOST, H_GD_XX_LOST, H_GD_MODE_SET, H_GD_SWAP_BTN, H_GD_RD_RESET, H_GD_SCR_SCALES, H_GD_VIEW_VP, H_GD_LAST = H_GD_VIEW_VP,
       H_DM_B1_RESET, H_DM_B2_RESET, H_DM_B3_RESET, H_DM_B7_RESET, H_DM_XX_RESET, H_DM_TRANS_DRAW, H_DM_FPS_DRAW, H_DM_INI_PATH, H_DM_SUKUMIZU,   /* draws-misc */
       H_GE_FIRST, H_GE_SUBSYS = H_GE_FIRST, H_GE_CAST_TABLES, H_GE_DS_INIT, H_GE_DS_ENUM_DEV, H_GE_PAD_WANT, H_GE_KEY_COUNT, H_GE_STRIP_WS, H_GE_LAST = H_GE_STRIP_WS,
       H_MV_FIRST, H_MV_INIT = H_MV_FIRST, H_MV_RELEASE, H_MV_PLAY, H_MV_DONE, H_MV_STEP, H_MV_POW2, H_MV_UPLOAD, H_MV_TEXTURE, H_MV_CF_TAKE, H_MV_FLT_TAKE, H_MV_CF_FROM, H_MV_FLT_FROM, H_MV_DLL, H_MV_OPEN, H_MV_IMG32, H_MV_IMG16, H_MV_IMG32V, H_MV_IMG32F, H_MV_IMG16F, H_MV_IMGRESET, H_MV_BLIT32, H_MV_BLIT16, H_MV_TO565, H_MV_TEXCREATE, H_MV_INFOBAR, H_MV_CURSET, H_MV_CURWARP, H_MV_FREE, H_MV_CRED, H_MV_LAST = H_MV_CRED,
       H_ZI_FIRST, H_ZI_UNPACK = H_ZI_FIRST, H_ZI_RESET, H_ZI_END, H_ZI_INIT2, H_ZI_INIT, H_ZI_INFLATE, H_ZI_BRESET, H_ZI_BNEW, H_ZI_BLOCKS, H_ZI_BFREE, H_ZI_ADLER, H_ZI_ZCALLOC, H_ZI_ZCFREE, H_ZI_CNEW, H_ZI_CODES, H_ZI_CFREE, H_ZI_TBITS, H_ZI_HUFT, H_ZI_TDYN, H_ZI_TFIXED, H_ZI_FLUSH, H_ZI_FAST, H_ZI_LAST = H_ZI_FAST,
       H_CPU_FIRST, H_CPU_DETECT = H_CPU_FIRST, H_CPU_HAS_CPUID, H_CPU_CACHES, H_CPU_BRAND, H_CPU_CPUID, H_CPU_LAST = H_CPU_CPUID,
       H_AM_FIRST, H_AM_INIT = H_AM_FIRST, H_AM_PRIO, H_AM_START, H_AM_VORBIS, H_AM_WU_LOAD, H_AM_WU_UNLOAD, H_AM_LAST = H_AM_WU_UNLOAD,
       H_GI_FIRST, H_GI_INIT = H_GI_FIRST, H_GI_LOAD, H_GI_SAVE, H_GI_FREE, H_GI_SELECT, H_GI_FIND, H_GI_ITEM, H_GI_BYTE, H_GI_GUID, H_GI_SET_STR, H_GI_SET_INT, H_GI_GAMECFG, H_GI_ENGCFG, H_GI_LAST = H_GI_ENGCFG,
       H_X21_FIRST, H_X21_UPDATE = H_X21_FIRST, H_X21_POINT, H_X21_DRAW, H_X21_LAST = H_X21_DRAW,
       H_X3_LINE, H_X3_AURA, H_X3_EXPIRE, H_X3_HOMINGDRAW,   /* xx-24-29-32: GoXx subs 24 29 32, sub 2's draw (rh_gxx3.inc) */
       H_BL_FIRST, H_BL_AIM = H_BL_FIRST, H_BL_SWEEP, H_BL_PUSH, H_BL_DRIFT, H_BL_SETUP, H_BL_UPDATE, H_BL_DRAW, H_BL_RAY, H_BL_LAST = H_BL_RAY,
       H_GF_FIRST, H_GF_VDTOR = H_GF_FIRST, H_GF_CTOR, H_GF_YIELD, H_GF_CREATE, H_GF_OPEN, H_GF_OPENW, H_GF_CLOSE, H_GF_TELL, H_GF_SEEK, H_GF_DONE, H_GF_READ, H_GF_WRITE, H_GF_FLUSH, H_GF_SIZE, H_GF_EXISTS, H_GF_MTIME, H_GF_DTOR, H_GF_MKDIRS, H_GF_LAST = H_GF_MKDIRS,
       H_VF_FIRST, H_VF_MBASE = H_VF_FIRST, H_VF_MOVER, H_VF_LINDEX, H_VF_SOPEN, H_VF_GROW, H_VF_CMP, H_VF_REL, H_VF_TAKE, H_VF_GIVE, H_VF_ULOAD, H_VF_UFREE, H_VF_PATHZ, H_VF_AOPEN, H_VF_ALOAD, H_VF_SCNF, H_VF_LAST = H_VF_SCNF,
       H_GP_FIRST, H_GP_SAVE = H_GP_FIRST, H_GP_FOLDER, H_GP_KNOWN, H_GP_LAST = H_GP_KNOWN,
       H_WP_FIRST, H_WP_PROC = H_WP_FIRST, H_WP_ACTIVE, H_WP_PAUSE, H_WP_NUMPAD, H_WP_RESETREQ, H_WP_CURCLR, H_WP_LAST = H_WP_CURCLR,
       H_SY_FIRST, H_SY_STARTUP = H_SY_FIRST, H_SY_OS, H_SY_PERIOD, H_SY_HANDLERS, H_SY_LAST = H_SY_HANDLERS,
       H_AP_PUMP, H_AP_EINI, H_AP_WINDOW, H_AP_INIT, H_AP_MAIN, H_AP_BEGIN, H_AP_END, H_AP_PRESENT, H_AP_WINMAIN, H_AP_WMTRY,
       H_SM_LAG, H_SM_TOP, H_SM_EXT, H_SM_TRIS, H_SM_NOVID, H_SM_STUB, H_SM_AST2, H_SM_XX28, H_SM_XX30, H_SM_XX30D, H_SM_PATHC, H_SM_COLL, H_SM_COLP,
       H_MC_FIRST, H_MC_LAST = H_MC_FIRST + MC_N - 1, H_GMAX_FIRST, H_GMAX_LAST = H_GMAX_FIRST + GM_ATEXIT_N - 1, H_GMCT_FIRST, H_GMCT_LAST = H_GMCT_FIRST + GM_CTOR_N - 1,
       H_GQUIT_FIRST, H_GQUIT_LAST = H_GQUIT_FIRST + GQUIT_N - 1, H_GQUITDEV_FIRST, H_GQUITDEV_LAST = H_GQUITDEV_FIRST + GQUITDEV_N - 1,
       H_GTEARDOWN_FIRST, H_GTEARDOWN_LAST = H_GTEARDOWN_FIRST + GTEARDOWN_N - 1, H_GSHOT_FIRST, H_GSHOT_LAST = H_GSHOT_FIRST + GSHOT_N - 1,
       H_GB7U_FIRST, H_GB7U_LAST = H_GB7U_FIRST + GB7U_N - 1, H_GB7S_FIRST, H_GB7S_LAST = H_GB7S_FIRST + GB7S_N - 1, H_GB8A_FIRST, H_GB8A_LAST = H_GB8A_FIRST + GB8A_N - 1, H_GB8M_FIRST, H_GB8M_LAST = H_GB8M_FIRST + GB8M_N - 1, H_GB8U_FIRST, H_GB8U_LAST = H_GB8U_FIRST + GB8U_N - 1, H_GB8S_FIRST, H_GB8S_LAST = H_GB8S_FIRST + GB8S_N - 1,
       H_GMS_TFONT, H_GMS_MFONT, H_GMS_VFS, H_GMS_THREAD, H_GMS_EAXL, H_GI2_FIRST, H_GI2_LAST = H_GI2_FIRST + 24,
       H_PL_START, H_PL_OS, H_PL_STATS, H_PL_ACH, H_MDL_MDTOR, H_MDL_TDTOR, H_CTL_RESET_J, H_TR_SAVE, H_TR_CSAVE, H_TR_KEY,
       H_CR_FIRST, H_CR_START = H_CR_FIRST, H_CR_END, H_CR_TICK, H_CR_INI, H_CR_TA2, H_CR_PACER, H_CR_LAST = H_CR_PACER,   /* endgame (rh_gcredits.inc) */

       H_EN4, H_EN8, H_EN22, H_EN23, H_EN33, H_EN48, H_EN64, H_EN65, H_EN66, H_EN67,
       H_EN61, H_XN_HSHOTS,
       H_EN3, H_EN7, H_EN9, H_EN10, H_EN21, H_EN26, H_EN30, H_EN35, H_EN42, H_EN12, H_EN13, H_EN19, H_EN24, H_EN25, H_EN40, H_EN62, H_EN63, H_EN71, H_EN72,
       H_RAY_CAST_B, H_MESH_RAY_B, H_AI_TAKE_OFF, H_AI_CHILDREN, H_ANG_FROM_DEG, H_ESTATS, H_EMEL_ADD, H_GOLD_ADD, H_FX_END_OWNED, H_VEC_XZ_UNIT, H_ACTOR_PLACE, H_FX_ATTACH,
       H_AI_RESET, H_AI_RESET2, H_AI_STOP, H_AI_MOVEP, H_AI_HOVERP, H_AI_INIT, H_AI_FACE, H_AI_HOVER, H_AI_FLOAT, H_AI_ATTACK, H_AI_AIM,
       H_AI_PROBE, H_AI_WALK, H_AI_WANDER, H_AI_IDLE, H_AI_SEES, H_AI_CHASE, H_AI_STEP, H_CHAN_SET, H_CHAN_MOTION, H_RANDOM_RANGE,
       H_ASHELL, H_ASHELL_END = H_ASHELL + AS_N - 1,
       H_EN46, H_ASTATE73,   /* actor-46-73 */
       H_SHOP2_UPDATE,
       H_HUD_UPDATE, H_HUD_COLOR, H_MAP_LOAD, H_MAP_DIR, H_FLASH_RESET, H_FLASH_LAYOUT, H_FLASH_UNIT, H_RV_CLIP,
       H_HUD_SET, H_ITEM_CAP, H_PS_UPDATE, H_SCRIPT_START, H_PAUSE, H_PS_AURAS, H_BGM_PLAY, H_BGM_FIND, H_HUD_GAUGE_SET,
       H_MO_OBJECT, H_MO_LOCUS, H_MO_EFFECT, H_MO_SHOT, H_LOCUS_NEW, H_LOCUS_SETUP, H_ANIM_SET, H_ANIM_SNAP, H_ANIM_STEP, H_ANIM_CPOSE,
       H_ANIM_COPY, H_ANIM_PTS, H_ANIM_PTS_OUT, H_MESH_DRAW, H_LISTENER, H_GL_UPDATE, H_GL_KEY, H_GL_SPARK, H_GL_CHORD, H_GL_AIM, H_GL_GROUND, H_GL_RANK, H_SVM_RUN, H_X3_HOMING, H_X3_SPRITE, H_X3_GLOW, H_X3_BLOW, H_X3_WADE, H_X3_SHADE, H_X3_SHADEDRAW, H_X3_GLOB, H_X3_RIPPLES, H_X3_OWNER, H_X17_PROJ, H_SA_LOOKOBJ, H_SA_LOOKAT, H_SA_LOOKYAW, H_SA_HEADING, H_SA_HEADTO, H_SA_PLACE, H_SA_SHADOW, H_SA_WALK, H_SA_WALK3, H_SA_ALIVE, H_SA_EXITS, H_SA_MOTION, H_SA_EMOTION, H_SA_STEPS, H_SA_NOHIT, H_SA_WANDER, H_SA_SOLID, H_SA_SHOT, H_SA_FADE, H_SA_U394, H_SA_TINT, H_SA_NEW, H_SA_NEAR, H_SA_NEARCYL, H_SA_EFFECT, H_SA_SE, H_PL_AURASOFF, H_PL_REVIVEALL, H_STATS_TINT, H_EMO_NEW, H_EMO_CTOR, H_EMO_EXPIRE, H_EMO_SET, H_EMO_DELETE, H_SM_COLLIDES, H_SM_ANIM, H_SM_NODEFX, H_ANIM_SEEK, H_SX_FADEOUT, H_SX_COLORS, H_SX_FADESPD, H_SX_PICTURE, H_PIC_SETUP, H_IMG_KIND, H_IMG_V2, H_IMG_BIND, H_SX_SUB9, H_XX_SUB9, H_XX_WAKESSET, H_SB_CMD, H_SB_IDLE, H_BOSS7_MOVING, H_SCENE_CHAIN, H_MAP_GOTO, H_LABEL_SET, H_SET_57A118, H_BGM_STOP, H_MUSIC_FADE, H_MUSIC_CMD, H_SE_CMD7, H_SE_DONE, H_SE_PLAYING, H_BANK_BUSY, H_MAP_SFO, H_FOG_ZONE, H_MAP_SCM, H_GCAM_SPAWN, H_RD_ASPECTW, H_RD_ASPECT0, H_MAP_SBE, H_SET_5797B0, H_SWORD_LEVEL, H_ACHV_0, H_ACHV_2, H_ACHV_4, H_ACHV_6, H_ACHV_7, H_ACHV_RANK, H_GAME_CLEARED, H_SCR_LOCK, H_WND_DROP, H_WND_CHOICE, H_WND_MSG, H_WND_WAIT, H_WND_TEXT, H_WND_DIALOG, H_MENU_OPEN, H_DLG_ENTRY, H_STR_ESCAPES, H_WT_NEW, H_WT_INIT, H_WT_SET, H_RT_FORMAT, H_RT_ERROR, H_RT_TEXT, H_SCB_XSO_PTR, H_SCB_SCR_VAR, H_SCB_SCR_UNLOCK, H_SCB_SCR_NAME_FREE, H_SCB_BOSS_IDLE, H_SCB_NO_WINDOW, H_SCB_FLASH_AT_TARGET, H_SCB_CAMS_LERP_SET, H_SCB_CAM_LERP_TO, H_SCB_CAM_LERP_BACK, H_SCB_CAM_FORCE_BLEND, H_SCB_LANTERN_SET, H_SCB_CLIP_SET, H_SCB_RGBA_UNPACK, H_SCB_LIGHT_AMB_SET, H_SCB_LIGHT_DIR_SET, H_SCB_GS_FADE_OUT, H_SCB_ACH_HP, H_SCB_ACH_1, H_SCB_ACH_3, H_SCB_ACH_5, H_SCB_ACTOR_BY_SID, H_SCB_SCR_ACTOR_KILL, H_SCB_SCR_ACTOR_TALK, H_SCB_SCR_ACTOR_JUMP, H_SCB_SCR_ACTOR_WALKING, H_SCB_SCR_ACTOR_FLAG10, H_SCB_SCR_ACTOR_FLAG40, H_SCB_SCR_ACTOR_POSE, H_SCB_SCR_ACTOR_ATTACK, H_SCB_SCR_ACTOR_TURN, H_SCB_SCR_ACTOR_MODE400, H_SCB_SCR_ACTOR_PLAIN, H_SCB_SCR_KIND_PRELOAD, H_SCB_SCR_ACTOR_NEW, H_SCB_SCR_ACTOR_IN_BOX, H_SCB_SCR_ACTOR_POPUP, H_SCB_PL_RESET, H_SCB_PL_LEVEL_SET, H_SCB_SCR_MESH_KILL, H_SCB_SCR_MESH_FADE, H_SCB_SCR_MESH_ALPHA, H_SCB_SCR_MESH_HOME, H_SCB_SCR_MESH_MOVE, H_SCB_SCR_MESH_DROP, H_SCB_SCR_MESH_COLL, H_SCB_SCR_MESH_STILL, H_SCB_PATH_SLASHES, H_SCB_PATH_DIR, H_SCB_BOX_ORDER, H_SCB_DEG_WRAP_RAD, H_SCB_MAP_FIND, H_SCB_ANIM_CTL_NEW, H_SCB_SKY_NEW, H_SCB_MESH_NEW, H_SCB_MESH_COLL_SET, H_SCB_MAP_OBJS_LOAD, H_SCB_MAP_FX_LOAD, H_SCB_REGION_BOUNDS, H_SCB_GENTRY_SETUP, H_SCB_GENTRIES_ADD, H_SCB_MAP_EXITS_LOAD, H_SCB_SCR_WARP, H_SCB_XX_BANNER_BY_NAME, H_SCB_FX_MOVE_SET, H_SCB_FX_MOVING, H_SCB_FX_AT, H_SCB_MODEL_NODE, H_SCB_MESH_NODE, H_SCB_XX_SPRITE_SETUP, H_SCB_XX_NODE_SPRITE, H_SCB_XX_ITEM_DROP, H_SCB_XX_FLARE_SETUP, H_SCB_XX_S24_SETUP, H_SCB_XX_SHADE_SETUP, H_SCB_XX_CLIMB_SETUP, H_SCB_XX_MIRROR_SETUP, H_SCB_PIC_FIND, H_SCB_PIC_MOVE, H_SCB_PIC_ORDER, H_SCB_SCR_WND_OPENING, H_SCB_SCR_WND_PICK, H_SCB_DIALOG_CANCEL_LABEL, H_SCB_SCR_WND_CANCEL, H_SCB_DIALOG_PROMPT, H_SCB_SCR_MSG, H_SCB_SCR_ASK, H_SCB_SCR_SHOP, H_SCB_SCR_MENU,
       H_ACTOR_KILL, H_OBJS_SWEEP, H_OBJS_RESET, H_POOL_ALLOC, H_POOL_FREE = H_POOL_ALLOC + 25, H_N = H_POOL_FREE + 25 };

static void diverged(hook_t *h, const char *fmt, ...)
{
    h->diverge++;
    if (h->diverge == 1) {
        va_list ap; va_start(ap, fmt); vsnprintf(h->first, sizeof h->first, fmt, ap); va_end(ap);
        rh_log("DIVERGE %s frame %u: %s\n", h->name, g_frame, h->first);
    }
}

/* ---- the trampoline ---- */
#define HOOK_TOP 0x587f0000u             /* the hook stack grows down from here (>= 0x58710000 is free) */
#define RETAIL_STACK_LO 0x58800000u      /* retail's own stack [0x58800000, 0x59000000) (rh_scrub.c) */
#define A(x) ((uint32_t)(uintptr_t)(x))
static hframe g_hf[64]; static int g_hd;
static volatile uint32_t g_hook_top = HOOK_TOP;   /* where a hook entered from retail's stack switches to: lowered
                                                   while a port function on the hook stack calls into retail */
static volatile uint32_t g_e_idx, g_e_eax, g_e_ecx, g_e_edx, g_e_esp, g_e_pops, g_p_eax, g_p_ecx, g_p_edx, g_p_esp, g_jmp, g_r_ret;
static volatile uint32_t g_post_sel;      /* the post stub retail returns to: g_post, or g_post_fp (fret) */
static volatile uint8_t g_e_fret, g_l_fret; /* the replaced / the returning hook loads st0 */
static volatile double g_p_st0;
#define TCODE_SZ 0x40000u
static uint8_t *g_tcode, *g_tcode_lo, *g_common, *g_post, *g_post_fp;

static uint32_t __cdecl __attribute__((used)) hook_enter(void)
{
    hook_t *h = &H[g_e_idx];
    if (g_hd >= 64) rh_fatal("hooks: nesting deeper than 64");
    hframe *f = &g_hf[g_hd++];
    memset(f, 0, sizeof *f);
    f->h = h; f->esp = g_e_esp; f->ret = G32(g_e_esp);
    f->eax = g_e_eax; f->ecx = g_e_ecx; f->edx = g_e_edx;
    memcpy(f->a, (const void *)(uintptr_t)(g_e_esp + 4), sizeof f->a);
    h->calls++;
    if (h->mode == 2) {
        /* ECX / EDX come back as the caller passed them unless the port returns EDX: retail's callers (LTCG)
         * keep values in them across leaves that never touch them (0x41172b: EDX across 0x4107e0) */
        f->r_edx = f->edx;
        h->rep(f);   /* may call retail code that enters other hooks (nested: they reuse the g_e_ / g_p_ slots) */
        g_p_eax = f->r_eax; g_p_edx = f->r_edx; g_e_pops = h->pops; g_e_esp = f->esp; g_e_ecx = f->ecx;
        g_p_st0 = f->r_st0; g_e_fret = h->fret;
        g_hd--;
        return 1;
    }
    f->cmp = h->every <= 1 || h->calls % h->every == 0;
    if (f->cmp && h->pre) h->pre(f);
    g_post_sel = A(h->fret ? g_post_fp : g_post);
    g_jmp = h->va;
    return 0;
}
static uint32_t __cdecl __attribute__((used)) hook_leave(void)
{
    hframe *f = &g_hf[--g_hd];
    uint32_t peax = g_p_eax, pecx = g_p_ecx, pedx = g_p_edx, pesp = g_p_esp;
    double pst0 = g_p_st0;
    f->r_eax = peax; f->r_edx = pedx; f->r_st0 = pst0;
    G32(f->esp) = f->ret;                /* the dead slot holds what a direct call leaves there */
    if (f->cmp) f->h->post(f);           /* a port run may enter other hooks: put this frame's slots back */
    free(f->buf); f->buf = NULL;
    g_p_eax = peax; g_p_ecx = pecx; g_p_edx = pedx; g_p_esp = pesp; g_p_st0 = pst0;
    g_l_fret = f->h->fret;
    return f->ret;
}
static uint8_t *e8(uint8_t *p, uint8_t b) { *p = b; return p + 1; }
static uint8_t *e32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return p + 4; }
#define REL(p, t) e32(p, A(t) - (A(p) + 4))
static void build_common(void)
{
    /* one 32-byte entry stub per hook (20 bytes, 16-aligned): 64 KB held 2,040 (2026-11-29: the 2,043rd ran past the page
     * into whatever the OS had mapped next, a crash or a silent overwrite by run) — room for 8 K now, and a check */
    uint8_t *p = g_tcode = g_tcode_lo = VirtualAlloc(NULL, TCODE_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!p) rh_fatal("hooks: no code page");
    g_common = p;                                                           /* entry: eax, idx saved by the stub */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov [e_ecx],ecx */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_e_edx));                     /* mov [e_edx],edx */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_e_esp));                     /* mov [e_esp],esp */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, RETAIL_STACK_LO);                 /* cmp esp,RETAIL_STACK_LO */
    p = e8(e8(p, 0x72), 0x06);                                              /* jb +6 (nested: stay) */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_hook_top));                  /* mov esp,[g_hook_top] */
    p = e8(p, 0xE8); p = REL(p, hook_enter);                                /* call hook_enter */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_e_esp));                     /* mov esp,[e_esp] */
    p = e8(e8(p, 0x85), 0xC0);                                              /* test eax,eax */
    p = e8(p, 0x75); uint8_t *jrep = p++;                                   /* jnz replaced */
    p = e8(p, 0xA1); p = e32(p, A(&g_post_sel));                            /* mov eax,[post_sel] */
    p = e8(e8(e8(p, 0x89), 0x04), 0x24);                                    /* mov [esp],eax */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_e_edx));                     /* mov edx,[e_edx] */
    p = e8(p, 0xA1); p = e32(p, A(&g_e_eax));                               /* mov eax,[e_eax] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    *jrep = (uint8_t)(p - (jrep + 1));                                      /* replaced: */
    p = e8(e8(e8(p, 0x8B), 0x0C), 0x24);                                    /* mov ecx,[esp] (the caller's ret) */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_r_ret));                     /* mov [r_ret],ecx */
    p = e8(e8(p, 0x03), 0x25); p = e32(p, A(&g_e_pops));                    /* add esp,[e_pops] */
    p = e8(e8(e8(p, 0x83), 0xC4), 0x04);                                    /* add esp,4 */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] (the caller's) */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_e_fret)); p = e8(p, 0);      /* cmp byte [e_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_r_ret));                     /* jmp [r_ret] */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post_fp = p;                                                          /* post, fret: pop retail's st0 first */
    p = e8(e8(p, 0xDD), 0x1D); p = e32(p, A(&g_p_st0));                     /* fstp qword [p_st0] */
    p = e8(e8(p, 0xEB), 0x08);                                              /* jmp post (the next 16-byte slot) */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post = p;                                                             /* post: retail returned */
    p = e8(p, 0xA3); p = e32(p, A(&g_p_eax));                               /* mov [p_eax],eax */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov [p_ecx],ecx (retail's callers (LTCG) may */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_p_edx));                     /*  keep ECX across a leaf: 0x401120 / 0x4010e0) */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_p_esp));                     /* mov [p_esp],esp */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, RETAIL_STACK_LO);                 /* cmp esp,RETAIL_STACK_LO */
    p = e8(e8(p, 0x72), 0x06);                                              /* jb +6 (nested: stay) */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_hook_top));                  /* mov esp,[g_hook_top] */
    p = e8(p, 0xE8); p = REL(p, hook_leave);                                /* call hook_leave → eax = ret */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_p_esp));                     /* mov esp,[p_esp] */
    p = e8(p, 0xA3); p = e32(p, A(&g_jmp));                                 /* mov [g_jmp],eax */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov ecx,[p_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_l_fret)); p = e8(p, 0);      /* cmp byte [l_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    if (g_post - g_post_fp != 16) rh_fatal("hooks: post stub layout");
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}
static void *entry_stub(int idx)
{
    uint8_t *s = g_tcode, *p = s;
    if (s + 32 > g_tcode_lo + TCODE_SZ) rh_fatal("hooks: the entry stubs' code page (%u KB) is full at hook %d", TCODE_SZ >> 10, idx);
    p = e8(p, 0xA3); p = e32(p, A(&g_e_eax));                               /* mov [e_eax],eax */
    p = e8(e8(p, 0xC7), 0x05); p = e32(p, A(&g_e_idx)); p = e32(p, (uint32_t)idx);   /* mov dword [e_idx],idx */
    p = e8(p, 0xE9); p = REL(p, g_common);                                  /* jmp common */
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    return s;
}

/* ---- FUN_004d2d30 name hash (cdecl, pure) vs src/nnk.c nnk_hash ---- */
static void post_nnk_hash(hframe *f)
{
    uint32_t p = nnk_hash((const char *)(uintptr_t)f->a[0]);
    f->h->compared++;
    if (p != f->r_eax) diverged(f->h, "'%s' retail %x port %x", (const char *)(uintptr_t)f->a[0], f->r_eax, p);
}
static void rep_nnk_hash(hframe *f) { f->r_eax = nnk_hash((const char *)(uintptr_t)f->a[0]); }

/* ---- FUN_004e5b00 index cipher (cdecl, in place) vs nnk_decrypt: the port decrypts a copy of the
 * input; the bytes must match retail's output ---- */
static void pre_nnk_decrypt(hframe *f)
{
    uint8_t *b = (uint8_t *)(uintptr_t)f->a[1], *e = (uint8_t *)(uintptr_t)f->a[2];
    if (e > b && e - b < (64 << 20) && (f->buf = malloc((size_t)(e - b)))) { memcpy(f->buf, b, (size_t)(e - b)); f->n = (size_t)(e - b); }
}
static void post_nnk_decrypt(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *b = (uint8_t *)(uintptr_t)f->a[1], *c = f->buf;
    nnk_decrypt(f->a[0], c, c + f->n);
    f->h->compared++;
    if (memcmp(c, b, f->n)) {
        size_t i = 0; while (c[i] == b[i]) i++;
        diverged(f->h, "seed %x len %u: first byte %u retail %02x port %02x", f->a[0], (unsigned)f->n, (unsigned)i, b[i], c[i]);
    }
}
static void rep_nnk_decrypt(hframe *f) { nnk_decrypt(f->a[0], (uint8_t *)(uintptr_t)f->a[1], (uint8_t *)(uintptr_t)f->a[2]); }

/* ---- FUN_004d36e0 lookup (thiscall on the VFS object 0x5dac28 — nnk_vfs is retail's layout) vs
 * nnk_find; pure (stack only) ---- */
static void post_nnk_find(hframe *f)
{
    nnk_rec *p = nnk_find((nnk_vfs *)(uintptr_t)f->ecx, (const char *)(uintptr_t)f->a[0]);
    f->h->compared++;
    if (A(p) != f->r_eax) diverged(f->h, "'%s' retail %08x port %p", (const char *)(uintptr_t)f->a[0], f->r_eax, (void *)p);
}
static void rep_nnk_find(hframe *f) { f->r_eax = A(nnk_find((nnk_vfs *)(uintptr_t)f->ecx, (const char *)(uintptr_t)f->a[0])); }

/* ---- FUN_004d3820 open / FUN_004d3240 read (thiscall on a {entry, pos} handle; g_nnk + the read
 * counter bound to retail's 0x5db118 / 0x5db110): replace ---- */
static void rep_nnk_open(hframe *f) { f->r_eax = (uint32_t)nnk_open((nnk_file *)(uintptr_t)f->ecx, (const char *)(uintptr_t)f->a[0]); }
static void rep_nnk_read(hframe *f)
{
    f->r_eax = (uint32_t)nnk_read((nnk_file *)(uintptr_t)f->ecx, (void *)(uintptr_t)f->a[0], f->a[1], (int32_t *)(uintptr_t)f->a[2]);
}

/* ---- the frame pacer (src/pacer.c bound to retail's globals 0x56a030 / 0x5e64d0 and to rhost's
 * virtual clock): full-state shadows — every state dword + the clock + the return byte ---- */
static DWORD (WINAPI *r_tgt)(void);
static BOOL (WINAPI *r_qpc)(LARGE_INTEGER *);
static BOOL (WINAPI *r_qpf)(LARGE_INTEGER *);
static uint32_t b_tgt(void) { return r_tgt(); }
static DWORD (WINAPI *r_sleepex)(DWORD, BOOL);
static BOOL (WINAPI *r_getcursorpos)(POINT *);
static int b_getcursorpos(void *pt) { return r_getcursorpos((POINT *)pt); }
static uint32_t b_sleepex(uint32_t ms, int alertable) { return r_sleepex(ms, alertable); }
static int b_qpc(int64_t *o) { LARGE_INTEGER v; int r = r_qpc(&v); *o = v.QuadPart; return r; }
static int b_qpf(int64_t *o) { LARGE_INTEGER v; int r = r_qpf(&v); *o = v.QuadPart; return r; }
/* retail's CRT operator new[] / delete[] (FLIRT: ??_U@YAPAXI@Z, ??_V@YAXPAX@Z): blocks from retail's arena */
static void *b_new_arr(uint32_t n) { return ((void *(__cdecl *)(uint32_t))(uintptr_t)0x4f5c68u)(n); }
static void b_delete_arr(void *p) { ((void (__cdecl *)(void *))(uintptr_t)0x4f5e66u)(p); }
/* ---- RETAIL CALL GATES: a port function calling retail code (an unported callee, a draw callback)
 * runs it where retail's own call would run — on retail's stack, at the ESP retail has at that
 * call site (derived from the replaced function's entry ESP and retail's frame layout there), with
 * retail's dead stack below zeroed; every run zeroes it at the retail call site too (rh_scrub.c
 * scrub-before), so the callee finds the same stack either way. Retail reads uninitialized stack,
 * and system COM code it calls directly (DirectShow) behaves by its stack. Hooks entered from the
 * gated code switch to below the port's live frames (g_hook_top). The emulated frames: a stack of
 * contexts pushed by the replace wrappers (the entry ESP of the replaced retail function). ---- */
enum { GC_FLUSH = 1, GC_TITLE, GC_WNDTEXT, GC_ANI, GC_FRAMEPRE, GC_OBJSWEEP, GC_OBJRESET, GC_GLOAD, GC_GCAMS, GC_GFIRST, GC_FOGRESET,
       GC_GENTRIES, GC_CAMUPD, GC_ENVUPD, GC_ENTUPD, GC_EXIT, GC_STEP, GC_FADE, GC_FADEDONE, GC_GUPD, GC_PUMP, GC_MAPLOAD, GC_PSUPD, GC_SSTART, GC_PAUSE, GC_BGM, GC_AURA, GC_EFFECT, GC_WND, GC_MESH, GC_PARTICLE, GC_DISP, GC_WNDTEXTU, GC_DIALOGU, GC_XXSPIN, GC_XXATK, GC_XXSPRING, GC_XXTRAIL, GC_XXFLARE, GC_ASHELL, GC_ASTATE1, GC_ASTATE0, GC_ASLIGHT, GC_ASSNAP, GC_AMOVE, GC_ADRAW, GC_ATICK, GC_HIT, GC_HITP, GC_HITO, GC_AMOTION, GC_MSTEP, GC_MSTART, GC_MFXA, GC_MFXB, GC_MSE, GC_EN, GC_ESTAT, GC_AISTEP, GC_AIHIT, GC_AIDIE, GC_FXNEW, GC_DMG, GC_PLHURT, GC_ACTHURT, GC_BOOST, GC_XX1, GC_XX23, GC_XX26, GC_CONE, GC_PDIE, GC_PLIVE, GC_PLIVE1, GC_XN_PROJ, GC_XN_PSET, GC_XN_FLOOR, GC_XN_BLOOD, GC_XN_DRIP, GC_XN_PRINT, GC_DIE1, GC_SHADOW, GC_DECAL, GC_MDECAL, GC_PSTEP, GC_FXCHILD, GC_PLSTATE, GC_PLSTATUS, GC_PLATK, GC_PLTALK, GC_SNDENV, GC_PLSKIN, GC_ASO, GC_STADD, GC_REVIVE, GC_ITEM, GC_GAMEOVER, GC_BANNER, GC_DLGLAYOUT, GC_ACTINIT, GC_ACTANIM, GC_CHANINIT, GC_PRELOAD, GC_SPAWNC, GC_SPAWN, GC_PLPLACE, GC_CURTURN, GC_MAPPLACE, GC_MO_CREATE, GC_MO_EFFECT, GC_MO_SPAWN, GC_GL_UPDATE, GC_GL_AIM, GC_SC_SOB, GC_SC_SEF, GC_SC_SEN, GC_SC_WARP, GC_SC_PRELOAD, GC_SC_ANEW, GC_SC_LEVEL, GC_SC_BANNER, GC_SC_FXMV, GC_SC_FXAT,
       GC_AS73,   /* actor-46-73 */
       GC_SC_NODE, GC_SC_SPR7, GC_SC_SHADE, GC_SC_MIRROR, GC_SC_MSG, GC_SC_ASK, GC_SC_SHOP, GC_SC_MENU, GC_SC_ACH,
       GC_SA_FX, GC_SA_NEW, GC_SA_SHOT, GC_SA_MOTION, GC_SO_NODEFX, GC_SO_IMG, GC_SO_PICTURE, GC_SO_PIC, GC_SB_CMD, GC_SS_GOTO, GC_SS_SFO, GC_SS_SCM, GC_SS_SBE, GC_SS_ACHV, GC_SS_CLEAR, GC_SS_SWORD, GC_SW_MSG, GC_SW_DIALOG, GC_SW_MENU, GC_SW_TEXT, GC_SW_WTINIT, GC_XX2, GC_XX10, GC_XX27, GC_XX17, GC_SVM, GC_WNDZZZU, GC_TASTART, GC_TPICK,
       GC_MSAVES, GC_MSRESET, GC_MSTATUS, GC_MSLIDER, GC_MSLDEF, GC_MINFO, GC_MIITEM, GC_MFRAME, GC_MP3A, GC_MP3B, GC_MP2, GC_MFLAGS, GC_MFREL, GC_MCG32, GC_MCG24, GC_MFWARP, GC_MNSTEP,
       GC_SHTOGGLE, GC_SHOPEN, GC_SHSTEP, GC_SHLIST, GC_SHURU, GC_SHTOP, GC_SHINFO, GC_SHURF, GC_SHUFREE, GC_SHURES, GC_SHTEXT, GC_SHSPR,
       GC_B1UPD, GC_B1THINK, GC_BAWARD, GC_B2UPD, GC_B2SETUP, GC_B3UPD, GC_B3THINK, GC_B3CRACK, GC_B3FLOOR, GC_B3SETUP, GC_B3DTOR, GC_B3DEL, GC_B3CMD, GC_B1SETUP, GC_B1DTOR, GC_B1DEL, GC_B2DTOR, GC_B2DEL, GC_B4UPD, GC_B4THINK, GC_B4SUM, GC_B4ROCKS, GC_B4GUARD, GC_B4SETUP, GC_B4DTOR, GC_B4DEL, GC_B4LOST, GC_B4TEXR, GC_B4CMD, GC_B5UPD, GC_B5THINK, GC_B5SHELL, GC_B5GLOB, GC_B5SUM, GC_B5SETUP, GC_B5TEXR, GC_B5DTOR, GC_B5DEL, GC_B5CMD,
       GC_GB7U, GC_GB7U_END = GC_GB7U + 15, GC_GB7S, GC_GB7S_END = GC_GB7S + 15, GC_GB8A, GC_GB8A_END = GC_GB8A + 15, GC_GB8M, GC_GB8M_END = GC_GB8M + 15, GC_GB8U, GC_GB8U_END = GC_GB8U + 15, GC_GB8S, GC_GB8S_END = GC_GB8S + 15,   /* the finale bosses: 16 each (rh_gb*.inc) */
       GC_RESOLVE, GC_RESOLVE2,
       GC_SVDEL, GC_SVSAVE, GC_SVINFO, GC_SVLOAD, GC_SVRESET,
       GC_DWNEW, GC_DWSTART, GC_DWTITLE, GC_DWMOVIE, GC_DWTSTEP, GC_DWMESH, GC_DWPICS, GC_DWTAUNL,
       GC_GTINIT, GC_GTSUBST, GC_GTIMG, GC_GTMODEL, GC_GTFOG, GC_GTCAMS, GC_GTEFFECTS,
       GC_RCLOAD, GC_RCREL, GC_RCTEXLOAD, GC_RCTEX, GC_RCPUSH, GC_RCINS, GC_RCINSN, GC_RCALLOC, GC_MDLGET, GC_MDLENTRY, GC_MDLENTFREE, GC_MDLFILE, GC_MDLPARSE, GC_MDLFREE, GC_MDLTRACK, GC_MDLMATTEX,
       GC_WGOPEN, GC_WGSSETUP, GC_WGMAPGO, GC_WGXXDTOR,
       GC_DLSCN, GC_DLSL, GC_DLBGM, GC_DLTA, GC_DLTAC, GC_DLTA2, GC_DLTA2C, GC_DLEFTN, GC_DLEFTL, GC_DLEF2,
       GC_POOLS, GC_DT_EFFCHK, GC_DT_EFF, GC_DT_MESH, GC_DT_SCRIPT, GC_DT_DEMO, GC_DT_MAIN2, GC_DT_SHOP2, GC_DT_BAR, GC_DT_SPR, GC_GR_CTLINIT, GC_GR_CTLRESET, GC_GR_CPART, GC_GR_TREE, GC_GR_NODE, GC_GR_LOAD,
       GC_G2_LOAD, GC_G2_OPT, GC_G2_DIFF, GC_G2_MP2, GC_G2_STD, GC_G2_TA, GC_G2_DPICK, GC_G2_MSG, GC_G2_REHOOK, GC_G2_PURGE, GC_G2_PHIT, GC_G2_SKY, GC_GA_VOLM, GC_GA_INIT, GC_GA_PC, GC_GA_PLAY, GC_GA_OPEN, GC_GB_CMD, GC_GB_EXE, GC_GB_DIRS, GC_GB_VIEW, GC_GB_REND, GC_GB_RCINIT, GC_GB_RCL, GC_GB_RCR, GC_GB_PAD, GC_GB_MEM, GC_GD_POST, GC_GD_RESET, GC_GD_TEXALL, GC_GD_TEXRES, GC_GE_SUB, GC_GE_DS, GC_MV_OPEN,
       GC_ZI_FIRST, GC_ZI_UNPACK = GC_ZI_FIRST, GC_ZI_INIT, GC_ZI_INIT2, GC_ZI_RESET, GC_ZI_END, GC_ZI_INFLATE, GC_ZI_BRESET, GC_ZI_BNEW, GC_ZI_BLOCKS, GC_ZI_BFREE, GC_ZI_CNEW, GC_ZI_CFREE, GC_ZI_TBITS, GC_ZI_TDYN, GC_ZI_HUFT, GC_ZI_ZCALLOC, GC_ZI_ZCFREE, GC_ZI_LAST = GC_ZI_ZCFREE,
       GC_CPU_DETECT, GC_CPU_CACHES, GC_CPU_BRAND, GC_AM_INIT, GC_AM_START,
       GC_GI_FIRST, GC_GI_LAST = GC_GI_FIRST + GI_N - 1, GC_GI_GAMECFG, GC_GI_ENGCFG,
       GC_BL_AIM, GC_BL_SWEEP,
       GC_G2_CATA, GC_G2_AGAIN,   /* the title's Catastrophe Mode 0x499250 / the mode picker's Cancel 0x499410 (rh_gmisc2.inc) */
       GC_XX21, GC_SPRPT, GC_GF_VDTOR, GC_UL, GC_ANIL, GC_SCNF, GC_AOPEN, GC_ALOAD, GC_USP, GC_ADD, GC_MVCRED, GC_WNDPROC, GC_SETACT, GC_APAUSE, GC_APUMP, GC_EINI, GC_AWIN, GC_AINIT, GC_AMAIN, GC_WINMAIN, GC_WMTRY, GC_COLL, GC_COLP, GC_CRTENTRY, GC_TASAVE };
static uint32_t g_gc_kind[32], g_gc_esp[32]; static int g_gc_n;   /* zlib under a deep load: 5..7 of its own */
static void gc_push(int kind, uint32_t esp) { if (g_gc_n >= 32) rh_fatal("gates: contexts deeper than 32"); g_gc_kind[g_gc_n] = kind; g_gc_esp[g_gc_n++] = esp; }
static void gc_pop(void) { g_gc_n--; }
/* FUN_004dd9b0's body ESP: push ebp; and esp,~7; sub esp,400h; 4 pushes */
static uint32_t flush_esp(uint32_t entry) { return ((entry - 4) & ~7u) - 0x410; }
static uint32_t __attribute__((noinline)) gate_call(uint32_t fn, uint32_t sp, uint32_t ecx, const uint32_t *a, int n)
{
    RH_GATE_NOTE(fn);
    rh_scrub_gate(sp);                          /* zero retail's dead stack below the call */
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    uint32_t here, old = g_hook_top, r;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    g_hook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        : "=a"(r), "+c"(ecx) : [top] "r"(top), [fn] "r"(fn) : "esi", "edx", "memory", "cc");
    g_hook_top = old;
    return r;
}
/* the port's effect spawner FUN_00429a20 (geffect.c) for a gated call site: its context at the entry a retail call would have
 * (sp − 12 arguments − the return address) */
static uint32_t fx_spawn_at(uint32_t sp, const uint32_t *v)
{
    float h, i; memcpy(&h, &v[7], 4); memcpy(&i, &v[8], 4);
    gc_push(GC_FXNEW, sp - 0x34u);
    void *r = fx_spawn((int32_t)v[0], (const float *)(uintptr_t)v[1], (const float *)(uintptr_t)v[2], (const float *)(uintptr_t)v[3],
                       (int32_t)v[4], (int32_t)v[5], (const void *)(uintptr_t)v[6], h, i, (int32_t)v[9], (int32_t)v[10], (int32_t)v[11]);
    gc_pop();
    return A(r);
}
/* the flush's call sites 0x4ddce5 (callback) and 0x4dd9dc (resolve): retail's body ESP */
static uint32_t gate_sp_flush(void)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_FLUSH) rh_fatal("gates: a flush call site outside the flush");
    return flush_esp(g_gc_esp[g_gc_n - 1]);
}
static void b_draw_cb(void (*fn)(drawrec *, uint32_t), drawrec *r, uint32_t arg)
{
    uint32_t a[2] = { A(r), arg };
    gate_call(A(fn), gate_sp_flush(), 0, a, 2);
}
static void b_resolve(void) { gate_call(0x4f17f0u, gate_sp_flush(), 0, NULL, 0); }
/* the resolve pass FUN_004f17f0 (push esi, edi) → FUN_004f1330 (sub esp, 18h; 4 pushes): its type-0 callbacks 0x4f16d0 at
 * the second's entry − 0x28 (rs_resolve calls it directly: the first's entry − 0xc − 0x28) */
static void b_draw_cb2(void (*fn)(drawrec *, uint32_t), drawrec *r, uint32_t arg)
{
    if (!g_gc_n || (g_gc_kind[g_gc_n - 1] != GC_RESOLVE && g_gc_kind[g_gc_n - 1] != GC_RESOLVE2)) rh_fatal("gates: a resolve callback outside the pass");
    const uint32_t e = g_gc_esp[g_gc_n - 1] - (g_gc_kind[g_gc_n - 1] == GC_RESOLVE ? 0xcu : 0u);
    uint32_t a[2] = { A(r), arg };
    gate_call(A(fn), e - 0x28u, 0, a, 2);
}
static void rep_resolve(hframe *f)
{
    if (f->h == &H[H_RESOLVE]) { gc_push(GC_RESOLVE, f->esp); rs_resolve(); gc_pop(); return; }
    gc_push(GC_RESOLVE2, f->esp); rs_resolve_flush(); gc_pop();
}
static void rep_gauge(hframe *f) { actor_gauge_draw((drawrec *)(uintptr_t)f->a[0], (gplayer *)(uintptr_t)f->a[1]); }
/* the title's call site 0x498d75 (→ 0x49f300, ECX = the window): FUN_00498a20's body ESP (sub esp,88h; push ebp) */
static void b_title_extra(const void *wnd)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_TITLE) rh_fatal("gates: the title's call site outside the title");
    gate_call(0x49f300u, g_gc_esp[g_gc_n - 1] - 0x8c, A(wnd), NULL, 0);
}
/* FUN_004461d0 has no frame: its call sites 0x4461ed (→ 0x436900) and 0x446314 (→ 0x4405c0) run at its entry ESP */
static uint32_t gate_sp_framepre(void)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_FRAMEPRE) rh_fatal("gates: a frame-pre call site outside 0x4461d0");
    return g_gc_esp[g_gc_n - 1];
}
static void b_objs_reset(void) { gate_call(0x436900u, gate_sp_framepre(), 0, NULL, 0); }   /* objs_reset replaced: its entry hook */
/* the sweeps' virtual deletes `push 1; call [vt+4]` (thiscall, retn 4): FUN_00436500 pushes 4 registers before its first
 * call; FUN_00436900 pushes 3, ebp at 0x43693e, pops it at 0x436e65 (its last seven deletes: 3 pushes) */
static long g_od[2];     /* the virtual deletes: the sweep's, the reset's */
static void b_destroy(gobj *o, uint32_t site)
{
    if (!g_gc_n) rh_fatal("gates: a virtual delete (%08x) outside the sweeps", site);
    const int k = g_gc_kind[g_gc_n - 1];
    const uint32_t e = g_gc_esp[g_gc_n - 1];
    uint32_t sp = 0;
    if (k == GC_OBJSWEEP && site >= 0x436500u && site < 0x4368f8u) sp = e - 16, g_od[0]++;
    else if (k == GC_OBJRESET && site >= 0x436900u && site < 0x436e65u) sp = e - 16, g_od[1]++;
    else if (k == GC_OBJRESET && site >= 0x436e65u && site < 0x437018u) sp = e - 12, g_od[1]++;
    else rh_fatal("gates: the virtual delete at %08x outside its function", site);
    const uint32_t a[1] = { 1 };
    gate_call(G32(G32(A(o)) + 4), sp, A(o), a, 1);
}
static int32_t b_gload(void) { return (int32_t)gate_call(0x4405c0u, gate_sp_framepre(), 0, NULL, 0); }   /* gload replaced: its entry hook */
/* the map change FUN_004405c0 (sub esp,2Ch; 3 pushes): its call sites 0x4406a7 0x4406e7 (→ 0x4d54f0, two pushed arguments)
 * 0x4408a0 (→ 0x4dc250) run at its body ESP, entry − 0x38 (the map load 0x43fac0 is the port's: no arguments, its entry
 * ESP the body's − 4) */
static long g_gl_gates[4];
static uint32_t gate_sp_gload(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_GLOAD) rh_fatal("gates: a map-change call site outside 0x4405c0");
    g_gl_gates[k]++;
    return g_gc_esp[g_gc_n - 1] - 0x38;
}
static void b_fade_load(int32_t ms, int32_t all) { const uint32_t a[2] = { (uint32_t)ms, (uint32_t)all }; gate_call(0x4d54f0u, gate_sp_gload(0), 0, a, 2); }
static void b_fade(int32_t ms, int32_t all) { const uint32_t a[2] = { (uint32_t)ms, (uint32_t)all }; gate_call(0x4d54f0u, gate_sp_gload(1), 0, a, 2); }
/* the map load FUN_0043fac0 (push −1; push handler; push fs:0; sub esp,140h; 5 pushes: its body ESP entry − 0x160, where
 * every call site runs; the script start's port is called at body − 0x10 (the sounds' fade's and the directory's arguments
 * still pushed), its 5 arguments below). Its context: the map load replaced (its entry ESP), or the map change's port
 * calling it (the change's body − 4) */
static long g_mlg[14];
static uint32_t gate_sp_mapload(int k, uint32_t extra)
{
    if (!g_gc_n) rh_fatal("gates: a map-load call site outside 0x43fac0");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    if (g_gc_kind[g_gc_n - 1] == GC_GLOAD) e = e - 0x38 - 4;
    else if (g_gc_kind[g_gc_n - 1] != GC_MAPLOAD) rh_fatal("gates: a map-load call site outside 0x43fac0 (%d)", g_gc_kind[g_gc_n - 1]);
    g_mlg[k]++;
    return e - 0x160 - extra;
}
static void *b_demo_new(void *o, int k) { (void)k; return (void *)(uintptr_t)gate_call(0x498350u, gate_sp_mapload(0, 0), A(o), NULL, 0); }
static void b_demo_start(void *o, const char *m, int32_t k) { const uint32_t a[2] = { A(m), (uint32_t)k }; gate_call(0x498da0u, gate_sp_mapload(1, 0), A(o), a, 2); }
static void b_title_start(void *o, const char *m) { const uint32_t a[1] = { A(m) }; gate_call(0x499520u, gate_sp_mapload(2, 0), A(o), a, 1); }
static void b_ml_fade(int32_t ms, int32_t all) { const uint32_t a[2] = { (uint32_t)ms, (uint32_t)all }; gate_call(0x4d54f0u, gate_sp_mapload(3, 0), 0, a, 2); }
static void *b_xx_new(void *o) { (void)gate_sp_mapload(5, 0); return xx_new(o); }   /* the port (no gates) */
static void b_xx_setup(void *o, const float *v) { const uint32_t a[1] = { A(v) }; gate_call(0x4a4070u, gate_sp_mapload(6, 0), A(o), a, 1); }
static void b_place(gvisit *v, float yaw) { uint32_t a[2] = { A(v), 0 }; memcpy(&a[1], &yaw, 4); gate_call(0x43f4a0u, gate_sp_mapload(7, 0), 0, a, 2); }
static void b_u4c03c0(void) { gate_call(0x4c03c0u, gate_sp_mapload(8, 0), 0, NULL, 0); }
static void b_u4d5d90(const void *p) { const uint32_t a[1] = { A(p) }; gate_call(0x4d5d90u, gate_sp_mapload(13, 0), 0, a, 1); }
static void b_tex_sweep(void) { gate_call(0x4dc250u, gate_sp_gload(3), 0, NULL, 0); }
/* the regions' virtual resets (thiscall, slot 0 of the object's vtable): 0x4397ff in FUN_004397e0 (sub esp,0Ch; 4 pushes:
 * entry − 0x1c), 0x4391f3 FUN_004391e0's tail call (its entry ESP: a call at entry + 4), 0x43b2a1 / 0x43aab0 in
 * FUN_0043b290 / FUN_0043aaa0 (2 pushes: entry − 8). The manager replaced (its context) or called by the map change's
 * port (no arguments pushed: the manager's entry = the map change's body ESP − 4). */
static long g_rg_gates[4];
static uint32_t gate_sp_region(int k, int kind, int32_t body)
{
    if (!g_gc_n) rh_fatal("gates: a region's virtual reset outside its manager");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    if (g_gc_kind[g_gc_n - 1] == GC_GLOAD) e = e - 0x38 - 4;
    else if (g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: a region's virtual reset outside its manager (%d)", g_gc_kind[g_gc_n - 1]);
    g_rg_gates[k]++;
    return e + (uint32_t)body;
}
static void b_cam(gcam *r) { gate_call(G32(G32(A(r))), gate_sp_region(0, GC_GCAMS, -0x1c), A(r), NULL, 0); }
static void b_cam_first(gcam *r)   /* a tail call: its return slot [entry] kept around the gate (as tail_gate) */
{
    const uint32_t sp = gate_sp_region(1, GC_GFIRST, 4), ret = G32(sp - 4);
    gate_call(G32(G32(A(r))), sp, A(r), NULL, 0);
    G32(sp - 4) = ret;
}
static void b_zone(gzone *z) { gate_call(G32(G32(A(z))), gate_sp_region(2, GC_FOGRESET, -8), A(z), NULL, 0); }
static void b_entry(gentry *e) { gate_call(G32(G32(A(e))), gate_sp_region(3, GC_GENTRIES, -8), A(e), NULL, 0); }
/* the camera regions' update FUN_0043a240: its call 0x43a8f5 (→ 0x4d67c0, the listener: ported, rh_gmotobj.inc b_listener) */
static long g_lst;
/* the exit FUN_0043acd0 (an SEH frame: 3 pushes; 2 pushes; the cookie: body ESP entry − 0x18): its calls 0x43ad6e (→ 0x490b30,
 * ECX) 0x43ad8b (→ 0x490bc0) 0x43ad94 (→ 0x491020, one pushed argument). Its entry from a replaced 0x43acd0, or from the
 * entries' update FUN_0043aeb0 (sub esp,30h; 4 pushes; one pushed argument: its entry − 0x48), or from the environment
 * frame's port (0x435a30 → 0x43aeb0 at its entry ESP: − 4) */
static long g_xg[3];
static uint32_t gate_sp_exit(int k)
{
    if (!g_gc_n) rh_fatal("gates: a call site of 0x43acd0 outside it");
    const int kind = g_gc_kind[g_gc_n - 1];
    uint32_t e = g_gc_esp[g_gc_n - 1];
    if (kind == GC_ENVUPD) e = e - 4 - 0x48;
    else if (kind == GC_ENTUPD) e = e - 0x48;
    else if (kind != GC_EXIT) rh_fatal("gates: a call site of 0x43acd0 outside it (%d)", kind);
    g_xg[k]++;
    return e - 0x18;
}
/* the step FUN_004390c0 (push ebp; mov ebp,esp; sub esp,38h; 2 pushes): its call 0x4390d9 (→ 0x438230) at entry − 0x44; the
 * fade-done FUN_0043ded0 (no frame): its call 0x43deda (→ 0x43dcb0, two pushed arguments) at its entry ESP — from a replaced
 * 0x43ded0, the fade's update FUN_00443080 (2 pushes, three pushed arguments: its entry − 0x18) or the step (0x443080's entry
 * = the step's body − 4) */
static long g_stg[2];
static void b_game_update(void)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_STEP) rh_fatal("gates: 0x4390c0's call site outside it");
    g_stg[0]++;
    gate_call(0x438230u, g_gc_esp[g_gc_n - 1] - 0x44, 0, NULL, 0);
}
static int32_t b_map_change(int32_t map, int32_t force)
{
    if (!g_gc_n) rh_fatal("gates: 0x43ded0's call site outside it");
    const int kind = g_gc_kind[g_gc_n - 1];
    uint32_t e = g_gc_esp[g_gc_n - 1];
    if (kind == GC_STEP) e = e - 0x48 - 0x18;
    else if (kind == GC_FADE) e = e - 0x18;
    else if (kind != GC_FADEDONE) rh_fatal("gates: 0x43ded0's call site outside it (%d)", kind);
    g_stg[1]++;
    const uint32_t a[2] = { (uint32_t)map, (uint32_t)force };
    return (int32_t)gate_call(0x43dcb0u, e, 0, a, 2);
}
/* the game's update FUN_00438230 (sub esp,2Ch; push ebx: entry − 0x30 — the time attack's start 0x438300 runs there; then 3
 * pushes: its body, entry − 0x3c, where every other call site runs: 0x438564 (→ 0x4dd770, one pushed argument) 0x4388f6 (→ 0x4362f0, ECX) 0x43901b
 * (→ 0x43c1e0) and the 24 virtual updates `call [vt+8]` (gupdate.c gupdate_sites) */
static long g_gug[9];
static uint32_t gate_sp_gupd(int k, uint32_t off)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_GUPD) rh_fatal("gates: a call site of 0x438230 outside it");
    g_gug[k]++;
    return g_gc_esp[g_gc_n - 1] - off;
}
static void b_ta_start(void) { gate_call(0x4a0a20u, gate_sp_gupd(0, 0x30), 0, NULL, 0); }
static void b_vupdate(gobj *o, uint32_t site) { gate_call(G32(G32(A(o)) + 8), gate_sp_gupd(8, 0x3c), A(o), NULL, 0); }
/* the frame FUN_0040ae90 (push ecx; push ebx: entry − 8 — its device reset 0x40aebb, frame_pre 0x40aec5, lag notice 0x40aedb
 * run there; then 2 pushes: the sub-step loop's entry − 0x10 — 0x40af6f (→ 0x4d3fe0) 0x40afcb (→ 0x446380, one pushed
 * argument) 0x40affe (→ 0x4390c0) 0x40b03e (→ 0x4dd9b0) 0x40b043 (→ 0x436500) 0x40b048 (→ 0x40bfc0) 0x40b04d (→ 0x40bd20)).
 * The ported callees are entered through their hooks (entry hooks), which push their own contexts. */
static long g_pfg[10];
static uint32_t gate_sp_pump(int k, uint32_t off)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_PUMP) rh_fatal("gates: a call site of 0x40ae90 outside it");
    g_pfg[k]++;
    return g_gc_esp[g_gc_n - 1] - off;
}
static void b_pf_device_reset(void) { gate_call(0x40ae30u, gate_sp_pump(0, 8), 0, NULL, 0); }
static int32_t b_pf_frame_pre(void) { return (int32_t)gate_call(0x4461d0u, gate_sp_pump(1, 8), 0, NULL, 0); }
static void b_pf_lag(void) { gate_call(0x4d3bf0u, gate_sp_pump(2, 8), 0, NULL, 0); }
static void b_pf_input_poll(void) { gate_call(0x4d3fe0u, gate_sp_pump(3, 0x10), 0, NULL, 0); }
static void b_pf_pause_open(int32_t a) { const uint32_t v[1] = { (uint32_t)a }; gate_call(0x446380u, gate_sp_pump(4, 0x10), 0, v, 1); }
static void b_pf_step(void) { gate_call(0x4390c0u, gate_sp_pump(5, 0x10), 0, NULL, 0); }
static uint8_t b_pf_flush(void) { return (uint8_t)gate_call(0x4dd9b0u, gate_sp_pump(6, 0x10), 0, NULL, 0); }
static void b_pf_sweep(void) { gate_call(0x436500u, gate_sp_pump(7, 0x10), 0, NULL, 0); }
static void b_pf_credits_update(void) { gate_call(0x40bfc0u, gate_sp_pump(8, 0x10), 0, NULL, 0); }
static void b_pf_credits_draw(void) { gate_call(0x40bd20u, gate_sp_pump(9, 0x10), 0, NULL, 0); }
static void *b_script_new(void *o) { return (void *)(uintptr_t)gate_call(0x490b30u, gate_sp_exit(0), A(o), NULL, 0); }
static void b_script_init(void *o) { gate_call(0x490bc0u, gate_sp_exit(1), A(o), NULL, 0); }
static void b_script_start(void *o, int32_t a) { const uint32_t v[1] = { (uint32_t)a }; gate_call(0x491020u, gate_sp_exit(2), A(o), v, 1); }
/* retail's CRT _control87 (FLIRT __control87; the x87 word and, SSE2 present, MXCSR) */
static uint32_t b_control87(uint32_t v, uint32_t m) { return ((uint32_t (__cdecl *)(uint32_t, uint32_t))(uintptr_t)0x4f8054u)(v, m); }
/* the archive load's call site 0x401d09 (→ 0x401540, thiscall, ECX = the table entry) in FUN_00401cd0 (push ebp;
 * and esp,~7; sub esp,53Ch; 3 pushes): its entry ESP from a replaced 0x401cd0, or from GoWndText's draw FUN_0049e040
 * (push ebp; and esp,~3Fh; sub esp,634h; 3 pushes) calling it at 0x49e2fd / 0x49e3f0 (one pushed argument each), or from the
 * map load's port (its body ESP: entry − 0x160), or from GoActor's draw step's port (FUN_00452c10: push ebp; and esp,~0Fh;
 * sub esp,84h; 3 pushes; its first ani_get is chan_bias' 0x4023c0, called at 0x452cb9: 5 pushes + the argument) */
static int32_t b_ani_load(ani_file *f, int32_t id)
{
    if (!g_gc_n) rh_fatal("gates: the archive load outside 0x401cd0's callers (no context; ani %d)", id);
    uint32_t e = g_gc_esp[g_gc_n - 1];
    if (g_gc_kind[g_gc_n - 1] == GC_WNDTEXT) e = (((e - 4) & ~0x3fu) - 0x634 - 12) - 8;
    else if (g_gc_kind[g_gc_n - 1] == GC_MAPLOAD) e = e - 0x160 - 8;              /* the map load's port: one pushed argument */
    else if (g_gc_kind[g_gc_n - 1] == GC_GLOAD) e = e - 0x38 - 4 - 0x160 - 8;     /* … called by the map change's port */
    else if (g_gc_kind[g_gc_n - 1] == GC_ADRAW)                                   /* GoActor's draw step 0x452c10's port: a */
        e = (((e - 4) & ~0xfu) - 0x84 - 12) - 32;  /* new archive loads first at chan_bias (0x452cb9 → 0x4023c0: 5 pushes, the arg) */
    else if (g_gc_kind[g_gc_n - 1] != GC_ANI)
        rh_fatal("gates: the archive load outside 0x401cd0's callers (context kind %d, depth %d; ani %d)", g_gc_kind[g_gc_n - 1], g_gc_n, id);
    const uint32_t a[1] = { (uint32_t)id };
    return (int32_t)gate_call(0x401540u, ((e - 4) & ~7u) - 0x53c - 12, A(f), a, 1);
}
/* the script start FUN_0043e070 (push ebp; mov ebp,esp; and esp,~7; push −1; push handler; push fs:0; sub esp,988h; 4 pushes:
 * its body ESP ((entry − 4) & ~7) − 0x9a4, where its 3 call sites run). Its context: it replaced (its entry ESP), or the map
 * load's port calling it (the map load's body − 0x28), under the map change's port */
static long g_ssg[4];
static uint32_t gate_sp_sstart(int k)
{
    if (!g_gc_n) rh_fatal("gates: a script-start call site outside 0x43e070");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    switch (g_gc_kind[g_gc_n - 1]) {
    case GC_SSTART: break;
    case GC_MAPLOAD: e = e - 0x160 - 0x28; break;
    case GC_GLOAD: e = e - 0x38 - 4 - 0x160 - 0x28; break;
    default: rh_fatal("gates: a script-start call site outside 0x43e070 (%d)", g_gc_kind[g_gc_n - 1]);
    }
    g_ssg[k]++;
    return ((e - 4) & ~7u) - 0x9a4;
}
static void *b_ss_new(void *o) { return (void *)(uintptr_t)gate_call(0x490b30u, gate_sp_sstart(0), A(o), NULL, 0); }
static void b_ss_init(void *o, const char *p, const char *n, int32_t a, int32_t b)
{
    const uint32_t v[4] = { A(p), A(n), (uint32_t)a, (uint32_t)b };
    gate_call(0x490bf0u, gate_sp_sstart(1), A(o), v, 4);
}
static void b_ss_run(void *o) { gate_call(0x491660u, gate_sp_sstart(2), A(o), NULL, 0); }
static void b_ss_missing(const char *p) { rh_fatal("script start: \"%s\" missing (retail throws: PORT-DEBT script-missing)", p); }
/* ported callees (no gates of their own) bound straight to their call-site pointers: adapters where the pointer's signature
 * differs */
static void fx_attach_v(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d)   /* AL unread */
{ fx_attach(fx, m, a, b, c, (uint8_t)d); }
static void hp_add_pl(gplayer *pl, float v) { hp_add(v); }   /* ps_update's: ECX the player (unread), AL unread */
static void ripple_spawn_i(const float *pos, float scale, int32_t flags) { ripple_spawn(pos, scale, (uint16_t)flags); }
static void ripple_spawn_turned_i(const float *pos, float scale, float angle, int32_t flags)
{ ripple_spawn_turned(pos, scale, angle, (uint16_t)flags); }
/* the stats update FUN_0042ecf0 (push −1; push handler; push fs:0; sub esp,84h; 3 pushes: its body ESP entry − 0x9c, where every
 * call site runs). Its context: it replaced (its entry ESP), or a port caller's at its call site: the game update's body
 * (entry − 0x3c) − 4, the map load's (entry − 0x160) − 4, the map load under the map change's port */
static long g_psg[8];
static uint32_t gate_sp_psupd(int k)
{
    if (!g_gc_n) rh_fatal("gates: a stats-update call site outside 0x42ecf0");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    switch (g_gc_kind[g_gc_n - 1]) {
    case GC_PSUPD: break;
    case GC_GUPD: e = e - 0x3c - 4; break;
    case GC_MAPLOAD: e = e - 0x160 - 4; break;
    case GC_WND: e = e - 4 - 4; break;                  /* a window update's port (body − 4) */
    case GC_GLOAD: e = e - 0x38 - 4 - 0x160 - 4; break;
    default: rh_fatal("gates: a stats-update call site outside 0x42ecf0 (%d)", g_gc_kind[g_gc_n - 1]);
    }
    g_psg[k]++;
    return e - 0x9c;
}
static uint32_t fb32(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
static void *b_popup_new(void *o) { return (void *)(uintptr_t)gate_call(0x490520u, gate_sp_psupd(0), A(o), NULL, 0); }
static void *b_fx_spawn(int32_t id, const float *a, const float *b, const float *c, int32_t e, int32_t f, int32_t g, float h, float i,
                        int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(a), A(b), A(c), (uint32_t)e, (uint32_t)f, (uint32_t)g, fb32(h), fb32(i), (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_psupd(1), v);
}
static void b_popup_text(void *o, int32_t a, const char *s, uint32_t rgb, float scale)
{
    const uint32_t v[4] = { (uint32_t)a, A(s), rgb, fb32(scale) };
    gate_call(0x4901f0u, gate_sp_psupd(3), A(o), v, 4);
}
/* the main menu's toggle FUN_00446380 (push −1; push handler; push fs:0; push ecx; push ebx; push cookie: its body ESP entry −
 * 0x18, where its 2 call sites run; context `GC_PAUSE`: an entry hook — the frame's gate enters it) */
static long g_pzg[3];
static uint32_t gate_sp_pause(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_PAUSE) rh_fatal("gates: a menu-toggle call site outside 0x446380");
    g_pzg[k]++;
    return g_gc_esp[g_gc_n - 1] - 0x18;
}
static void *b_menu_new(void *o) { return (void *)(uintptr_t)gate_call(0x49ba10u, gate_sp_pause(0), A(o), NULL, 0); }
static void b_menu_open(void *o, int32_t a) { const uint32_t v[1] = { (uint32_t)a }; gate_call(0x49bb60u, gate_sp_pause(1), A(o), v, 1); }
/* the music's start FUN_0043df10 (push ebp; mov ebp,esp; and esp,~7; sub esp,538h; 2 pushes: its body ESP ((entry − 4) & ~7) −
 * 0x540, where its 2 call sites run). Its context: it replaced (its entry ESP), or the map load's port calling it (two
 * pushed arguments: the map load's body − 0xc), under the map change's port */
static long g_bgg[4];
static uint32_t gate_sp_bgm(int k)
{
    if (!g_gc_n) rh_fatal("gates: a music-start call site outside 0x43df10");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    switch (g_gc_kind[g_gc_n - 1]) {
    case GC_BGM: break;
    case GC_MAPLOAD: e = e - 0x160 - 0xc; break;
    case GC_GLOAD: e = e - 0x38 - 4 - 0x160 - 0xc; break;
    default: rh_fatal("gates: a music-start call site outside 0x43df10 (%d)", g_gc_kind[g_gc_n - 1]);
    }
    g_bgg[k]++;
    return ((e - 4) & ~7u) - 0x540;
}
static void b_bgm_fade(int32_t ms) { const uint32_t v[1] = { (uint32_t)ms }; gate_call(0x4d4e30u, gate_sp_bgm(0), 0, v, 1); }
static void b_bgm_start(const gbgm *b, int32_t a, int32_t c) { const uint32_t v[3] = { A(b), (uint32_t)a, (uint32_t)c }; gate_call(0x4d50a0u, gate_sp_bgm(1), 0, v, 3); }
static void b_bgm_missing(int32_t id) { rh_fatal("music %d missing (retail throws: PORT-DEBT bgm-missing)", id); }
/* the status auras FUN_0044f1b0 (sub esp,24h; push esi: its body ESP entry − 0x28, where its 8 call sites run). Its context: it
 * replaced (its entry ESP), or the map load's port calling it (the map load's body − 4), under the map change's port */
static long g_aug[3];
static uint32_t gate_sp_aura(int k)
{
    if (!g_gc_n) rh_fatal("gates: an aura call site outside 0x44f1b0");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    switch (g_gc_kind[g_gc_n - 1]) {
    case GC_AURA: break;
    case GC_MAPLOAD: e = e - 0x160 - 4; break;
    case GC_GLOAD: e = e - 0x38 - 4 - 0x160 - 4; break;
    default: rh_fatal("gates: an aura call site outside 0x44f1b0 (%d)", g_gc_kind[g_gc_n - 1]);
    }
    g_aug[k]++;
    return e - 0x28;
}
static void *b_aura_spawn(int32_t id, const float *a, const float *b, const float *c, int32_t e, int32_t f, const void *g, float h,
                          float i, int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(a), A(b), A(c), (uint32_t)e, (uint32_t)f, A(g), fb32(h), fb32(i), (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_aura(0), v);
}
/* GoEffect's update FUN_004284b0 (push ebp; mov ebp,esp; and esp,~0Fh; sub esp,54h; 3 pushes: its body ESP ((entry − 4) &
 * ~0xf) − 0x60, where its call 0x42863c runs; context `GC_EFFECT`: an entry hook — the virtual-update gates enter it) */
static long g_efg[2];
static uint32_t gate_sp_effect(void)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EFFECT) rh_fatal("gates: an effect-update call site outside 0x4284b0");
    g_efg[0]++;
    return ((g_gc_esp[g_gc_n - 1] - 4) & ~0xfu) - 0x60;
}
static void b_check_state(geffect *e) { gate_call(0x426e10u, gate_sp_effect(), A(e), NULL, 0); }
/* the main menu's / the shop's window update FUN_0049c730 / FUN_0049d620 (push esi: their body ESP entry − 4, where their
 * step calls 0x49c755 / 0x49d674 run; context `GC_WND`: entry hooks — the virtual-update gates enter them) */
static long g_wng[4];
static uint32_t gate_sp_wnd(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_WND) rh_fatal("gates: a window-update call site outside 0x49c730 / 0x49d620");
    g_wng[k]++;
    return g_gc_esp[g_gc_n - 1] - 4;
}
static int32_t b_main2_step(void *w) { return (int32_t)gate_call(0x49bd50u, gate_sp_wnd(0), A(w), NULL, 0); }
static int32_t b_shop2_step(void *w) { return (int32_t)gate_call(0x49d0a0u, gate_sp_wnd(1), A(w), NULL, 0); }
static void rep_wnd(hframe *f)
{
    gc_push(GC_WND, f->esp);
    if (f->h == &H[H_MAIN2_UPDATE]) { g_wng[2]++; main2_update((void *)(uintptr_t)f->ecx); }
    else { g_wng[3]++; shop2_update((void *)(uintptr_t)f->ecx); }
    gc_pop();
}
/* GoMesh's update FUN_0048f8d0 (sub esp,1Ch; push esi: its body ESP entry − 0x20, where its animation step 0x48f900 runs;
 * its tail calls 0x48f800 / 0x48f720 run at its entry ESP: 0x48f800's body − 0x10 (its pose 0x48f823), 0x48f720's − 0x14 (its
 * direct draw 0x48f75c); context `GC_MESH`: an entry hook — the virtual-update gates enter it) */
static long g_msg[4];
static uint32_t gate_sp_mesh(int k, uint32_t off)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_MESH) rh_fatal("gates: a mesh-update call site outside 0x48f8d0");
    g_msg[k]++;
    return g_gc_esp[g_gc_n - 1] - off;
}
/* its animation step / pose / direct draw: ported (rh_gmotobj.inc b_anim_step, b_anim_pose, b_mesh_draw_now) */
static void rep_mesh_update(hframe *f) { g_msg[3]++; gc_push(GC_MESH, f->esp); mesh_update((gmeshobj *)(uintptr_t)f->ecx); gc_pop(); }
/* GoParticle's update FUN_0048ff70 (push ecx; push ebx; push ebp: its body ESP entry − 0xc, where its 3 call sites run;
 * context `GC_PARTICLE`: an entry hook — the virtual-update gates enter it) */
static long g_ptg[4];
static uint32_t gate_sp_particle(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_PARTICLE) rh_fatal("gates: a particle-update call site outside 0x48ff70");
    g_ptg[k]++;
    return g_gc_esp[g_gc_n - 1] - 0xc;
}
static void b_pstep(void *sys, void *p) { const uint32_t v[1] = { A(p) }; gate_call(0x42a760u, gate_sp_particle(0), A(sys), v, 1); }
/* 0x48fe50, ported (particle_sweep: no gates of its own but its hit 0x48fb20, at that call's entry: sub esp,0D0h; push esi; 3
 * argument pushes — entry − 0xe4) */
static uint32_t g_psw_e;                  /* 0x48fe50's entry ESP while its port runs */
static void b_p48fe50(void *p)
{
    const uint32_t sv = g_psw_e;
    g_psw_e = gate_sp_particle(1) - 4;
    particle_sweep(p);
    g_psw_e = sv;
}
static int32_t b_psw_hit(void *o, int32_t a, const void *b, const void *c)
{
    if (!g_psw_e) rh_fatal("gates: 0x48fe50's hit outside it");
    gc_push(GC_DMG, g_psw_e - 0xe4);
    const int32_t r = particle_hit(o, a, b, c);
    gc_pop();
    return r;
}
static void b_phit(void *a, void *p, const float *at, float r)   /* the port's hit test, its entry context */
{
    gc_push(GC_HIT, gate_sp_particle(2) - 0x14);
    hit_test((int32_t)(uintptr_t)a, p, at, r);
    gc_pop();
}
static void rep_particle_update(hframe *f) { g_ptg[3]++; gc_push(GC_PARTICLE, f->esp); particle_update((void *)(uintptr_t)f->ecx); gc_pop(); }
/* the dispatchers (gdispatch.c): their tail calls run at the dispatcher's entry ESP — a gate at entry + 4 (its return address
 * lands on the caller's); context `GC_DISP`: entry hooks (the virtual-update gates enter them) */
static long g_dsg[8];
static uint32_t gate_sp_disp(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_DISP) rh_fatal("gates: a dispatcher's tail call outside it");
    g_dsg[k]++;
    return g_gc_esp[g_gc_n - 1] + 4;
}
/* a tail call through a gate: the gate's own return address lands on the dispatcher's return slot [entry] (scrubbed first),
 * which the hook stub reads on the way back — kept and put back around it */
static void tail_gate(int k, uint32_t fn, void *o)
{
    const uint32_t sp = gate_sp_disp(k), ret = G32(sp - 4);
    gate_call(fn, sp, A(o), NULL, 0);
    G32(sp - 4) = ret;
}
static void b_script_run(void *o) { tail_gate(0, 0x491660u, o); }
static void b_demo_state(void *o, int32_t st) { tail_gate(1, st ? 0x499a80u : 0x499cb0u, o); }
static long g_actor_by[80], g_xx_by[33];   /* dispatches by state / sub (which per-state updates run: the work list) */
static void b_actor_state(void *o, uint32_t kind) { g_actor_by[kind < 80 ? kind : 79]++; tail_gate(2, G32(0x567848u + 4u * kind), o); }
/* xx_update 0x4ae610's jump table (.text 0x4ae6c8) points at 5-byte `jmp` case bodies inside 0x4ae610 itself (0x4ae624 …):
 * the gate goes to each body's target instead (the same entry ESP — a tail jump), so no retail code inside 0x4ae610 runs;
 * sub 6 (and the default) is its `retn`. The targets, from the case bodies (tools/ida/show.py --asm 0x4ae610): */
static const uint32_t XX_SUB_VA[33] = {
    0x4a7bf0u, 0x4ad530u, 0x4a90a0u, 0x4a9a20u, 0x4a32a0u, 0x4aaf70u, 0, 0x4a3980u, 0x4ab220u, 0x4ab420u, 0x4af3e0u,
    0x4b1350u, 0x4af1c0u, 0x4b00e0u, 0x4b7d00u, 0x4b7d80u, 0x4b73d0u, 0x4b2150u, 0x4a19d0u, 0x4a7250u, 0x4a3eb0u, 0x4abff0u,
    0x4a4100u, 0x4ac700u, 0x4aca30u, 0x4a7980u, 0x4a20d0u, 0x4acbb0u, 0x4acd60u, 0x4a45a0u, 0x4a7a90u, 0x4ad210u, 0x4a26e0u };
static void b_xx_state(void *o, uint32_t sub) { g_xx_by[sub]++; if (XX_SUB_VA[sub]) tail_gate(3, XX_SUB_VA[sub], o); }
static void rep_disp(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    gc_push(GC_DISP, f->esp);
    switch (f->h - H) {
    case H_SCRIPT_UPDATE: g_dsg[4]++; script_update(o); break;
    case H_DEMO_UPDATE: g_dsg[5]++; demo_update(o); break;
    case H_ACTOR_UPDATE: g_dsg[6]++; actor_update(o); break;
    default: g_dsg[7]++; xx_update(o); break;
    }
    gc_pop();
}
/* GoWndText's update FUN_0049e700 (its 3 sound calls and its tail calls to the input clear are the port's; context
 * `GC_WNDTEXTU`: an entry hook — the virtual-update gates enter it) */
static long g_wtg[4];
static void rep_wndtext_update(hframe *f) { g_wtg[3]++; gc_push(GC_WNDTEXTU, f->esp); wndtext_update((rwndtext *)(uintptr_t)f->ecx); gc_pop(); }
static long g_emo;
static void rep_emotion_update(hframe *f) { g_emo++; emotion_update((gemotion *)(uintptr_t)f->ecx); }
/* GoWndDialog's update FUN_0049b390 (sub esp,0Ch; push esi; the open path 3 more pushes: its body ESP entry − 0x1c, where
 * its 5 call sites run (the 3 sounds: the port's gs_play); context `GC_DIALOGU`: an entry hook — the virtual-update gates enter it) */
static long g_dlu[6];
static uint32_t gate_sp_dialog(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_DIALOGU) rh_fatal("gates: a dialog-update call site outside 0x49b390");
    g_dlu[k]++;
    return g_gc_esp[g_gc_n - 1] - 0x1c;
}
static void b_dlg_pick(rdialog *w, int32_t line) { const uint32_t v[1] = { (uint32_t)line }; gate_call(0x49a750u, gate_sp_dialog(3), A(w), v, 1); }
static void b_dlg_pick_cancel(rdialog *w, int32_t line) { const uint32_t v[1] = { (uint32_t)line }; gate_call(0x49a750u, gate_sp_dialog(4), A(w), v, 1); }
static void rep_dialog_update(hframe *f) { g_dlu[5]++; gc_push(GC_DIALOGU, f->esp); dialog_update((rdialog *)(uintptr_t)f->ecx); gc_pop(); }
/* GoWndZzz's update FUN_004a0ad0 (sub esp,10h; 4 pushes: its body ESP entry − 0x20, where its call sites run; the sounds:
 * the port's gs_play; Steam's (0x498650, the overlay, 0x49ebe0) never run — rhost whites Steam out, the leaderboard object
 * 0x5b955c stays 0: fatal); context `GC_WNDZZZU`: an entry hook — the virtual-update gates enter it. The time attack's
 * stage advance FUN_004a0a20 (no frame: its call sites at entry ESP; its end 0x4a0980, entered by tail jumps, at the same
 * entry ESP: sub esp,68h → its record-file calls at entry − 0x68); context `GC_TASTART` */
static long g_tzu[8];   /* updates, demo-map, begin; stage advances, records, run record, map find, map go, saves */
static uint32_t gate_sp_kind(int kind, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s call site outside its function", what);
    return g_gc_esp[g_gc_n - 1];
}
static void b_tz_demo_map(void *demo, const char *map)
{
    g_tzu[1]++;
    const uint32_t v[1] = { A(map) };
    gate_call(0x498440u, gate_sp_kind(GC_WNDZZZU, "GoWndZzz") - 0x20, A(demo), v, 1);
}
static void b_tz_begin(void) { g_tzu[2]++; gate_call(0x4989e0u, gate_sp_kind(GC_WNDZZZU, "GoWndZzz") - 0x20, 0, NULL, 0); }
static void *b_tz_friends(void) { rh_fatal("GoWndZzz: Steam's friends (0x498650) under rhost"); return NULL; }
static void b_tz_overlay(void *f, const char *d, uint32_t lo, uint32_t hi) { rh_fatal("GoWndZzz: Steam's overlay under rhost"); }
static void b_tz_find(int32_t stage) { rh_fatal("GoWndZzz: a leaderboard's find (0x49ebe0) under rhost"); }
static void rep_wndzzz_update(hframe *f) { g_tzu[0]++; gc_push(GC_WNDZZZU, f->esp); wndzzz_update((gwndzzz *)(uintptr_t)f->ecx); gc_pop(); }
static void b_ta_rec_stage(void) { g_tzu[4]++; gate_call(0x49eef0u, gate_sp_kind(GC_TASTART, "the stage advance"), 0, NULL, 0); }
static void b_ta_rec_run(void) { g_tzu[5]++; gate_call(0x49efa0u, gate_sp_kind(GC_TASTART, "the stage advance"), 0, NULL, 0); }
static const uint16_t *b_ta_map_find(const char *dir, int32_t b)
{
    g_tzu[6]++;
    const uint32_t v[2] = { A(dir), (uint32_t)b };
    return (const uint16_t *)(uintptr_t)gate_call(0x440b30u, gate_sp_kind(GC_TASTART, "the stage advance") - 4, 0, v, 2);
}
static void b_ta_map_go(int32_t map, int32_t b)
{
    g_tzu[7]++;
    const uint32_t v[2] = { (uint32_t)map, (uint32_t)b };
    gate_call(0x43dcb0u, gate_sp_kind(GC_TASTART, "the stage advance"), 0, v, 2);
}
static long g_tz_saves;
static void b_ta_save_cata(void) { g_tz_saves++; gate_call(0x441e10u, gate_sp_kind(GC_TASTART, "the time attack's end") - 0x68, 0, NULL, 0); }
static void b_ta_save(void) { g_tz_saves++; gate_call(0x441b40u, gate_sp_kind(GC_TASTART, "the time attack's end") - 0x68, 0, NULL, 0); }
static void rep_ta_start(hframe *f) { g_tzu[3]++; gc_push(GC_TASTART, f->esp); ta_start(); gc_pop(); }
/* the time attack's overlay FUN_0049f300 (title_draw's call 0x498d75, gated: its entry hook diverts it here) and GoWndZzz's
 * cursor bar FUN_0049f0b0 (a draw callback: the flush's callback gate enters it) — both src/rtitle.c, no retail callees;
 * Steam's (0x4c17b0, GetFriendPersonaName) never run: the leaderboard object 0x5b955c stays 0 under rhost (fatal) */
static long g_txd[3];   /* overlays, overlays with GoWndZzz's window, cursor bars */
static void rep_title_extra(hframe *f)
{
    g_txd[0]++;
    g_txd[1] += g_gobj.pool[GP_WNDZZZ].live[0] != NULL;
    title_extra((const void *)(uintptr_t)f->ecx);
}
static void b_ta_lb_upload(void *lb, uint32_t ms, int32_t *zero) { rh_fatal("time attack: Steam's leaderboard upload under rhost"); }
/* the records' updates FUN_0049eef0 / FUN_0049efa0 (src/gwndzzz.c; the stage advance's gates enter them: entry hooks) */
static long g_trec[2];
static void rep_ta_rec(hframe *f)
{
    if (f->h == &H[H_TA_REC_STAGE]) { g_trec[0]++; ta_rec_stage(); }
    else { g_trec[1]++; ta_rec_run(); }
}
/* the title's mode picker FUN_00499bb0 (src/gwndzzz.c; reached by calls and the difficulty picks' tail jumps: an entry hook;
 * push −1, handler, fs:0; sub esp,8; push esi, the cookie: its body ESP entry − 0x1C — the layout 0x49a500 (the port, as the game over calls it) entered at − 0x20;
 * context `GC_TPICK`) */
static long g_tpk[2];
static void b_tp_layout(rdialog *w) { g_tpk[1]++; gc_push(GC_DLGLAYOUT, gate_sp_kind(GC_TPICK, "the mode picker") - 0x20); dialog_layout(w); gc_pop(); }
static void rep_title_pick(hframe *f) { g_tpk[0]++; gc_push(GC_TPICK, f->esp); title_mode_pick(); gc_pop(); }
/* GoWndZzz's constructor / opening / deleting destructor (src/gwndzzz.c; 0x499cb0's calls and the vtable's slot 1: entry
 * hooks; no retail callees — the base constructor 0x46c310 and the pool's free are the port's) */
static long g_tzc[3];
static void rep_wndzzz_class(hframe *f)
{
    if (f->h == &H[H_WNDZZZ_NEW]) { g_tzc[0]++; f->r_eax = A(wndzzz_new((void *)(uintptr_t)f->ecx)); }
    else if (f->h == &H[H_WNDZZZ_OPEN]) { g_tzc[1]++; wndzzz_open((gwndzzz *)(uintptr_t)f->ecx); f->r_eax = 0; }
    else { g_tzc[2]++; f->r_eax = A(wndzzz_delete((gobj *)(uintptr_t)f->ecx, (int32_t)f->a[0])); }
}
static void rep_wndzzz_draw(hframe *f) { g_txd[2]++; wndzzz_draw((void *)(uintptr_t)f->a[0], (const void *)(uintptr_t)f->a[1]); }
static void b_tx_lb_request(void *lb, int32_t board, int32_t start) { rh_fatal("title overlay: Steam's leaderboard request (0x4c17b0) under rhost"); }
static const char *b_tx_persona(uint32_t lo, uint32_t hi) { rh_fatal("title overlay: Steam's persona name under rhost"); return ""; }
/* GoXx's per-sub updates (src/gxx.c; entry hooks: the dispatcher's tail gate — or retail's jmp stubs 0x4ae624.. — enters
 * them). Gated: sub 15's hit test (FUN_004b7d80: sub esp,14h; push esi — body ESP entry − 0x18, context `GC_XXSPIN`), sub
 * 16's attack start and hit test (FUN_004b73d0: push esi — entry − 4, `GC_XXATK`). The depth test 0x4c5720 (pure, AL) and
 * the light setter 0x436240 (the 0xa0 bytes 0x5e61f8.. : the terms, the 4 lights) — shadows + replace. */
static long g_xxu[12];   /* drift floor banner spin attack puff light updates; gates spin-hit attack-start attack-hit; floor hits */
static uint32_t gate_sp_xx(int kind, uint32_t body, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s call site outside its update", what);
    return g_gc_esp[g_gc_n - 1] - body;
}
static int32_t b_xx_hit(int k, int kind, uint32_t body, int32_t pl, void *o, const float *at, float r)   /* the port's, its context */
{
    g_xxu[k]++;
    gc_push(GC_HIT, gate_sp_xx(kind, body, "a GoXx hit test") - 0x14);
    const int32_t res = hit_test(pl, o, at, r);
    gc_pop();
    return res;
}
static int32_t b_xx_hit_spin(int32_t pl, void *o, const float *at, float r) { return b_xx_hit(7, GC_XXSPIN, 0x18, pl, o, at, r); }
static int32_t b_xx_hit_attack(int32_t pl, void *o, const float *at, float r) { return b_xx_hit(9, GC_XXATK, 4, pl, o, at, r); }
/* sub 18 FUN_004a19d0 (SEH frame, sub esp 3Ch, 4 pushes: its body at entry − 0x58, context `GC_XXSPRING`) */
static long g_xx18[10];  /* updates; gates enter fx heal-check heal 46c760 stats se-heal fx-heal fix */
static uint32_t gate_sp_xx18(int k) { g_xx18[k]++; return gate_sp_xx(GC_XXSPRING, 0x58, "the spring's"); }
static void *b_xs_fx(int k, int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats, float d,
                     float e, int32_t f, int32_t g, int32_t h)
{
    uint32_t w[12] = { (uint32_t)id, A(at), A(v), A(scale), (uint32_t)b, (uint32_t)c, A(stats), 0, 0, (uint32_t)f, (uint32_t)g, (uint32_t)h };
    memcpy(&w[7], &d, 4); memcpy(&w[8], &e, 4);
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_xx18(k), w);
}
static void *b_xs_fx1(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats, float d, float e,
                      int32_t f, int32_t g, int32_t h) { return b_xs_fx(2, id, at, v, scale, b, c, stats, d, e, f, g, h); }
static void *b_xs_fx2(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats, float d, float e,
                      int32_t f, int32_t g, int32_t h) { return b_xs_fx(8, id, at, v, scale, b, c, stats, d, e, f, g, h); }
static void b_xs_44e990(int32_t k) { const uint32_t v[1] = { (uint32_t)k }; gate_call(0x44e990u, gate_sp_xx18(3), 0, v, 1); }
static void b_xs_stats(void)   /* the port's ps_update, its context: the call's entry ESP (the body − 4) */
{
    const uint32_t sp = gate_sp_xx18(6);
    gc_push(GC_PSUPD, sp - 4);
    ps_update();
    gc_pop();
}
/* subs 3 / 5 FUN_004a9a20 / FUN_004aaf70 (sub esp, 0E4h + 2 pushes / sub esp, 0D4h + 1: their ray casts at entry − 0xEC /
 * − 0xD8, contexts `GC_XXTRAIL` / `GC_XXFLARE`) */
static long g_xx3[6];    /* trail flare pic climb updates; gates trail-hit flare-hit */
static void rep_xx(hframe *f)
{
    gxx *o = (gxx *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_XX_DRIFT: g_xxu[0]++; xx_drift_update(o); break;
    case H_XX_FLOOR: g_xxu[1]++; g_xxu[10] += o->u.floor.hits && !o->u.floor.delay; xx_floor_update(o); break;
    case H_XX_BANNER: g_xxu[2]++; xx_banner_update(o); break;
    case H_XX_SPIN: g_xxu[3]++; gc_push(GC_XXSPIN, f->esp); xx_spin_update(o); gc_pop(); break;
    case H_XX_ATTACK: g_xxu[4]++; gc_push(GC_XXATK, f->esp); xx_attack_update(o); gc_pop(); break;
    case H_XX_PUFF: g_xxu[5]++; xx_puff_update(o); break;
    case H_XX_LIGHT: g_xxu[6]++; xx_light_update(o); break;
    case H_XX_SPRING: g_xx18[0]++; gc_push(GC_XXSPRING, f->esp); xx_spring_update(o); gc_pop(); break;
    case H_XX_TRAIL: g_xx3[0]++; gc_push(GC_XXTRAIL, f->esp); xx_trail_update(o); gc_pop(); break;
    case H_XX_FLARE: g_xx3[1]++; gc_push(GC_XXFLARE, f->esp); xx_flare_update(o); gc_pop(); break;
    case H_XX_PIC: g_xx3[2]++; xx_pic_update(o); break;
    case H_XX_CLIMB: g_xx3[3]++; xx_climb_update(o); break;
    case H_XX_ITEM: gc_push(GC_XX1, f->esp); xx_item_update(o); gc_pop(); break;
    case H_XX_WAKES: gc_push(GC_XX23, f->esp); xx_wakes_update(o); gc_pop(); break;
    case H_XX_MIRROR: gc_push(GC_XX26, f->esp); xx_mirror_update(o); gc_pop(); break;
    case H_RIPPLE_TURNED: { float s, a; memcpy(&s, &f->a[1], 4); memcpy(&a, &f->a[2], 4);
                            ripple_spawn_turned((const float *)(uintptr_t)f->a[0], s, a, (uint16_t)f->a[3]); break; }
    case H_RIPPLE: { float s; memcpy(&s, &f->a[1], 4); ripple_spawn((const float *)(uintptr_t)f->a[0], s, (uint16_t)f->a[2]); break; }
    case H_RV_DEPTH: f->r_eax = (f->r_eax & ~0xffu) | (uint32_t)rv_depth_in((const float *)(uintptr_t)f->a[0]); break;
    case H_RS_LIGHT_SET: {
        float a, b; memcpy(&a, &f->a[3], 4); memcpy(&b, &f->a[4], 4);
        rs_light_set((int32_t)f->a[0], (const float *)(uintptr_t)f->a[1], (const float *)(uintptr_t)f->a[2], a, b);
        break;
    }
    }
}
/* GoActor's template states (src/gactor.c: one row per state, built at install from g_actor_shells; entry hooks) and state 1
 * (0x44e870). Their gates: the template's frame is `push esi` (entry − 4) and, on the live whole sub-step path, `push ebx`
 * (entry − 8: the view cone, the AI, 0x454f10, 0x453b60, 0x44e4c0); state 1's is `push esi` throughout; the draw step and
 * an AS_BF4 / AS_C10 state's hand-over to state 1 are tail jmps at the entry ESP (the gate at entry + 4, the return slot
 * kept). State 1's port is called directly for the hand-over (its context: the template's entry ESP). AS_LIGHT (state 41,
 * 0x469070; context GC_ASLIGHT): push −1 / SEH / fs:0, ebx, esi, cookie up front — every gate at entry − 0x18, its draw a
 * call (the draw's entry at entry − 0x1c); its point light 0x436240 (rs_light_set, ported) no gate. AS_SNAP8 (state 47,
 * 0x46b650; context GC_ASSNAP): the template's frame, but its draw a call (the draw's entry at entry − 8). AS_CLAMPZ
 * (state 37) and AS_ZMIN (46) are the template's frame (GC_ASHELL). State 73 (0x44e520, context GC_AS73): sub esp, 0ECh,
 * ebx, esi — every gate at entry − 0xf4 (edi / ebp pushed only around its own follow code, which calls no gate), its draw
 * a call (the draw's entry at entry − 0xf8). */
static long g_as[24];    /* template updates, state 1 updates; gates: dying sub870 cone ai 454f10 453b60 idle move push hit 44b810 draw
                          * dying1 player1; hand-overs */
static uint32_t gate_sp_as(int k, int live)
{
    if (!g_gc_n || (g_gc_kind[g_gc_n - 1] != GC_ASHELL && g_gc_kind[g_gc_n - 1] != GC_ASTATE1 && g_gc_kind[g_gc_n - 1] != GC_ASTATE0 &&
                    g_gc_kind[g_gc_n - 1] != GC_ASLIGHT && g_gc_kind[g_gc_n - 1] != GC_ASSNAP && g_gc_kind[g_gc_n - 1] != GC_AS73))
        rh_fatal("gates: a GoActor state call site outside its update");
    g_as[k]++;
    if (g_gc_kind[g_gc_n - 1] == GC_ASTATE0) return g_gc_esp[g_gc_n - 1] - 0x30;   /* SEH frame, sub esp 18h, 3 pushes */
    if (g_gc_kind[g_gc_n - 1] == GC_ASLIGHT) return g_gc_esp[g_gc_n - 1] - 0x18;  /* SEH frame, ebx, esi, cookie */
    if (g_gc_kind[g_gc_n - 1] == GC_AS73) return g_gc_esp[g_gc_n - 1] - 0xf4;     /* sub esp 0ECh, ebx, esi */
    return g_gc_esp[g_gc_n - 1] - (live && (g_gc_kind[g_gc_n - 1] == GC_ASHELL || g_gc_kind[g_gc_n - 1] == GC_ASSNAP) ? 8u : 4u);
}
static void b_as_call(int k, int live, uint32_t fn, gplayer *a) { gate_call(fn, gate_sp_as(k, live), A(a), NULL, 0); }
/* the ported callees at the entry a retail call gives them (the call's ESP − 4 × stack arguments − 4), their contexts */
static void as_port(int kind, uint32_t entry, void (*fn)(gplayer *), gplayer *a) { gc_push(kind, entry); fn(a); gc_pop(); }
static void b_as_dying(gplayer *a) { as_port(GC_AIDIE, gate_sp_as(2, 0) - 4, ai_die, a); }
static void b_as_sub870(void *o, gplayer *a) { gc_push(GC_MSTEP, gate_sp_as(3, 0) - 8); mot_step(o, a); gc_pop(); }
static int b_as_cone(const float *pos, float r) { (void)gate_sp_as(4, 1); return view_sees(pos, r); }   /* no gates */
static hook_t *g_en_row[GENEMY_N];       /* the enemy routines' hook rows by g_enemy_ais' index (bind_en_rows) */
static void rep_en(hframe *f);
static void b_as_ai(gplayer *a, uint32_t va)   /* the routine's port through its row (its counters, GC_EN at its entry) */
{
    const genemy_ent *e = enemy_ai_find(va);
    if (!e) rh_fatal("a template's AI 0x%x without a port", va);
    hook_t *h = g_en_row[e - g_enemy_ais];
    h->calls++;
    hframe fr = { .h = h, .esp = gate_sp_as(5, 1) - 4, .ecx = A(a) };
    rep_en(&fr);
}
static void b_as_454f10(gplayer *a) { as_port(GC_AISTEP, gate_sp_as(6, 1) - 4, ai_prestep, a); }
static void b_as_453b60(gplayer *a) { as_port(GC_AMOTION, gate_sp_as(7, 1) - 4, act_ai_move, a); }
static void b_as_idle(gplayer *a) { as_port(GC_AMOTION, gate_sp_as(8, 1) - 4, act_idle, a); }
static int32_t b_as_hit(int32_t pl, void *o, const float *at, float r)   /* the port's hit test, its entry context */
{
    gc_push(GC_HIT, gate_sp_as(11, 0) - 0x14);
    const int32_t res = hit_test(pl, o, at, r);
    gc_pop();
    return res;
}
static void b_as_dying0(gplayer *a) { as_port(GC_PDIE, gate_sp_as(9, 0) - 4, player_die, a); }
static void b_as_alive0(gplayer *a) { as_port(GC_PLIVE, gate_sp_as(10, 0) - 4, player_live, a); }
static void b_as_land(gplayer *a, int32_t k) { (void)gate_sp_as(13, 0); act_step_se(a, (uint32_t)k); }   /* no gates */
static void *b_as_effect(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats, float d,
                         float e, int32_t f, int32_t g, int32_t h)
{
    uint32_t w[12] = { (uint32_t)id, A(at), A(v), A(scale), (uint32_t)b, (uint32_t)c, A(stats), 0, 0, (uint32_t)f, (uint32_t)g, (uint32_t)h };
    memcpy(&w[7], &d, 4); memcpy(&w[8], &e, 4);
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_as(17, 0), w);
}
static void b_as_dying1(gplayer *a) { as_port(GC_DIE1, gate_sp_as(14, 0) - 4, actor_die1, a); }
static void b_as_player1(gplayer *a) { as_port(GC_PLIVE1, gate_sp_as(15, 0) - 4, player_live1, a); }
static void b_as_state1(gplayer *a)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_ASHELL) rh_fatal("gates: a GoActor hand-over outside a template state");
    g_as[16]++;
    gc_push(GC_ASTATE1, g_gc_esp[g_gc_n - 1]);
    actor_state1(a);
    gc_pop();
}
static void rep_actor(hframe *f)
{
    gplayer *a = (gplayer *)(uintptr_t)f->ecx;
    if (f->h == &H[H_ASTATE1]) { g_as[1]++; gc_push(GC_ASTATE1, f->esp); actor_state1(a); gc_pop(); return; }
    if (f->h == &H[H_ASTATE0]) { g_as[18]++; gc_push(GC_ASTATE0, f->esp); actor_state0(a); gc_pop(); return; }
    if (f->h == &H[H_ASTATE73]) { g_as[20]++; gc_push(GC_AS73, f->esp); actor_state73(a); gc_pop(); return; }
    g_as[0]++;
    const uint32_t k = (uint32_t)(f->h - &H[H_ASHELL]);
    gc_push(g_actor_shells[k].kind == AS_LIGHT ? GC_ASLIGHT : g_actor_shells[k].kind == AS_SNAP8 ? GC_ASSNAP : GC_ASHELL, f->esp);
    actor_shell(a, k);
    gc_pop();
}
/* GoActor's motion step 0x44a810, push-apart 0x44c4b0 and draw step 0x452c10 (src/gactmove.c, gactpush.c, gactdraw.c):
 * entry hooks (replace only), also called directly by the template states' port (their contexts: the motion's entry at the
 * template's entry − 8, the draw's — a tail jmp — at its entry). Gates: the motion's 12 sites at its entry − 0x24C (sub esp,
 * 23Ch; push ebp, edi, ebx, esi), the draw's shadow 0x426b50 at ((entry − 4) & ~15) − 0x90 (push ebp; and esp, −16; sub esp,
 * 84h; push ebx, esi, edi). Their helpers: shadows (a region + EAX / AL / st0) + replace. */
static long g_ga[24];    /* motion, push, draw updates; gates: hit-fall hit-head sweep-free sweep-back-free hit-floor tri mot-fall
                          * mot-fall-start mot-land1 mot-land2 mot-land2-run mot-land-start shadow; direct calls move push draw */
static uint32_t gate_sp_amove(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_AMOVE) rh_fatal("gates: a motion-step call site outside 0x44a810");
    g_ga[k]++;
    return g_gc_esp[g_gc_n - 1] - 0x24c;
}
static uint8_t b_am_q1(int k, uint32_t fn, const void *p) { const uint32_t v[1] = { A(p) }; return (uint8_t)gate_call(fn, gate_sp_amove(k), 0, v, 1); }
static uint8_t b_am_tri(const float *from, const float *dir, const float *v0, const float *v1, const float *v2, float *t, float *u, float *v)
{
    (void)gate_sp_amove(8);   /* the port's (gcast.c), no gates */
    return ray_tri(from, dir, v0, v1, v2, t, u, v);
}
static void b_am_start(int k, void *mot, gplayer *a, int32_t n)   /* the AniScript start's port at its entry (2 pushes) */
{
    gc_push(GC_MSTART, gate_sp_amove(k) - 12u);
    mot_start(mot, a, n);
    gc_pop();
}
static void b_am_mot_fall_start(void *mot, gplayer *a, int32_t n) { b_am_start(10, mot, a, n); }
static void b_am_mot_land_start(void *mot, gplayer *a, int32_t n) { b_am_start(14, mot, a, n); }
static void b_am_mot_land2_run(void *mot, gplayer *a) { gc_push(GC_MSTEP, gate_sp_amove(13) - 8u); mot_step(mot, a); gc_pop(); }
/* the template states' port calling the ported steps directly (gactor.c g_gactor_calls): their retail entry ESPs */
static int as_kind(void)
{
    if (!g_gc_n || (g_gc_kind[g_gc_n - 1] != GC_ASHELL && g_gc_kind[g_gc_n - 1] != GC_ASTATE1 && g_gc_kind[g_gc_n - 1] != GC_ASTATE0 &&
                    g_gc_kind[g_gc_n - 1] != GC_ASLIGHT && g_gc_kind[g_gc_n - 1] != GC_ASSNAP && g_gc_kind[g_gc_n - 1] != GC_AS73))
        rh_fatal("a GoActor step outside a GoActor state");
    return g_gc_kind[g_gc_n - 1];
}
/* a direct call's entry below the state's entry ESP (the call's ESP − 4): state 0's body, AS_LIGHT's, the template's push esi */
static uint32_t as_call_depth(int k) { return k == GC_ASTATE0 ? 0x34u : k == GC_ASLIGHT ? 0x1cu : k == GC_AS73 ? 0xf8u : 8u; }
static void b_as_move_p(gplayer *a)   /* a call at the template's entry − 4 (state 0: its body, entry − 0x30) */
{
    const int k = as_kind();
    g_ga[16]++;
    gc_push(GC_AMOVE, g_gc_esp[g_gc_n - 1] - as_call_depth(k));
    actor_move(a);
    gc_pop();
}
static void b_as_push_p(gplayer *a) { g_ga[17]++; act_push(a); }
/* the upkeep 0x44b810 (gacttick.c): a call at the template's entry − 4 (state 0: its body); its gates at its entry − 0x158
 * (sub esp, 14Ch; push esi; push ebx, edi), context `GC_ATICK` */
static long g_at[16];    /* upkeeps (direct), (hooked); gates water splash map splash-se bubble wade wade-xform ripple-ofs ripple wake step
                          * print dust */
static void b_as_tick_p(gplayer *a)
{
    const int k = as_kind();
    g_at[0]++;
    gc_push(GC_ATICK, g_gc_esp[g_gc_n - 1] - as_call_depth(k));
    act_tick(a);
    gc_pop();
}
static uint32_t gate_sp_tick(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_ATICK) rh_fatal("gates: an upkeep call site outside 0x44b810");
    g_at[k]++;
    return g_gc_esp[g_gc_n - 1] - 0x158;
}
static void *b_at_fx(int k, int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g, float h,
                     float i, int32_t j, int32_t kk, int32_t l)
{
    uint32_t w[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), 0, 0, (uint32_t)j, (uint32_t)kk, (uint32_t)l };
    memcpy(&w[7], &h, 4); memcpy(&w[8], &i, 4);
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_tick(k), w);
}
static void *b_at_splash(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g, float h,
                         float i, int32_t j, int32_t k, int32_t l) { return b_at_fx(3, id, pos, rot, scale, e, f, g, h, i, j, k, l); }
static void *b_at_bubble(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g, float h,
                         float i, int32_t j, int32_t k, int32_t l) { return b_at_fx(6, id, pos, rot, scale, e, f, g, h, i, j, k, l); }
static void *b_at_wade(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g, float h,
                       float i, int32_t j, int32_t k, int32_t l) { return b_at_fx(7, id, pos, rot, scale, e, f, g, h, i, j, k, l); }
static const void *b_at_map(const char *name, int32_t slash) { const uint32_t v[2] = { A(name), (uint32_t)slash }; return (const void *)(uintptr_t)gate_call(0x440b30u, gate_sp_tick(4), 0, v, 2); }
static void b_at_ofs(float *x, float *z, float lo, float hi) { (void)gate_sp_tick(9); rand_ring_xz(x, z, lo, hi); }   /* the port (no gates) */
static void b_at_step(gplayer *a, uint32_t kind) { (void)gate_sp_tick(12); act_step_se(a, kind); }   /* the port (no gates) */
static void b_at_print(int32_t foot, uint32_t rgba, float scale, const float *pos, float angle, int32_t g)
{   /* the port, its context at the entry a retail call would have (6 arguments) */
    gc_push(GC_XN_PRINT, gate_sp_tick(13) - 0x1cu);
    xx_footprint(foot, rgba, scale, pos, angle, g);
    gc_pop();
}
static void b_at_dust(uint32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, const float *pos, float g, float h, float i, float j, int32_t k)
{ (void)gate_sp_tick(14); xx_dust(a, b, (uint32_t)c, d, e, f, pos, g, h, i, j, k); }   /* the port (no gates) */
static void b_as_light(int32_t k, const float *pos, const float *rgba, float a, float b)   /* AS_LIGHT's point light: the port
                                                                                          * (no gates) */
{
    (void)gate_sp_as(19, 0);
    rs_light_set(k, pos, rgba, a, b);
}
static void b_as_env(void)   /* the environment's port called by a GoActor state's port: its entry context (the call's ESP − 4) */
{
    const int k = as_kind();
    gc_push(GC_ENVUPD, g_gc_esp[g_gc_n - 1] - as_call_depth(k));
    genv_update();
    gc_pop();
}
static void b_as_draw_p(gplayer *a)   /* the template's tail jmp at its entry ESP (state 0: a call at its body) */
{
    const int k = as_kind();
    g_ga[18]++;
    gc_push(GC_ADRAW, g_gc_esp[g_gc_n - 1] - (k == GC_ASTATE0 ? 0x34u : k == GC_ASLIGHT ? 0x1cu : k == GC_ASSNAP ? 8u :
                                             k == GC_AS73 ? 0xf8u : 0u));
    actor_draw_step(a);
    gc_pop();
}
static void rep_ga(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    float x; memcpy(&x, &f->a[0], 4);
    switch (f->h - H) {
    case H_AMOVE: g_ga[0]++; gc_push(GC_AMOVE, f->esp); actor_move(o); gc_pop(); break;
    case H_APUSH: g_ga[1]++; act_push(o); break;
    case H_ADRAW: g_ga[2]++; gc_push(GC_ADRAW, f->esp); actor_draw_step(o); gc_pop(); break;
    case H_ATICK: g_at[1]++; gc_push(GC_ATICK, f->esp); act_tick(o); gc_pop(); break;
    case H_RAY_INIT: f->r_eax = A(ray_init(o, (const float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1])); break;
    case H_SWEEP_INIT: { float r; memcpy(&r, &f->a[2], 4); f->r_eax = A(sweep_init(o, (const float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1], r)); break; }
    case H_COLL_TEST: f->r_eax = (uint32_t)coll_test((gcoll_hit *)(uintptr_t)f->a[0], (const gcoll *)(uintptr_t)f->a[1], (const gcoll *)(uintptr_t)f->a[2]); break;
    case H_CONTACT_SEEN: f->r_eax = (f->r_eax & ~0xffu) | contact_seen(o, (const void *)(uintptr_t)f->a[0], (const gcoll *)(uintptr_t)f->a[1]); break;
    case H_CHAN_BIAS: f->r_st0 = chan_bias(o); break;
    case H_CHAN_UPLOAD: f->r_eax = (f->r_eax & ~0xffu) | chan_upload(o); break;
    case H_CHAN_QUAD: {
        float sk, sc; memcpy(&sk, &f->a[1], 4); memcpy(&sc, &f->a[5], 4);
        f->r_eax = A(chan_quad(o, (rvert28 *)(uintptr_t)f->a[0], sk, f->a[2], f->a[3], (int32_t)f->a[4], sc));
        break;
    }
    case H_CHAN_FACE: f->r_eax = (uint32_t)chan_face(o, x); break;
    case H_SCREEN_UNSCALE: rs_screen_unscale((int32_t)f->a[0], (float *)(uintptr_t)f->a[1], (int32_t)f->a[2]); break;
    case H_FALL_CURVE: f->r_st0 = actor_fall_curve(x); break;
    case H_ACTOR_SQRT: f->r_st0 = actor_sqrt((const float *)(uintptr_t)f->a[0]); break;
    case H_VEC3_EQ: f->r_eax = (f->r_eax & ~0xffu) | actor_vec3_eq((const float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1]); break;
    case H_MOT_VALUE: f->r_eax = (uint32_t)mot_value(o); break;
    }
}
/* the bytes each helper writes (its shadow compares them and its result) */
static int ga_region(hframe *f, uint8_t **p, size_t *n)
{
    switch (f->h - H) {
    case H_RAY_INIT: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gray); return 1;
    case H_SWEEP_INIT: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gsweep); return 1;
    case H_COLL_TEST: *p = (uint8_t *)(uintptr_t)f->a[0]; *n = sizeof(gcoll_hit); return 1;
    case H_CONTACT_SEEN: *p = (uint8_t *)(uintptr_t)G32(f->ecx + 0xd0); *n = 8u * G32(f->ecx + 0xcc); return *n != 0;
    case H_CHAN_QUAD: *p = (uint8_t *)(uintptr_t)f->a[0]; *n = 4 * sizeof(rvert28); return 1;
    case H_CHAN_FACE: *p = (uint8_t *)(uintptr_t)(f->ecx + 0x98); *n = 4; return 1;
    case H_SCREEN_UNSCALE: *p = (uint8_t *)(uintptr_t)f->a[1]; *n = f->a[0] ? (f->a[0] - 1u) * f->a[2] + 8u : 0; return (int32_t)f->a[0] > 0 && f->a[0] < 64;
    }
    return 0;
}
static long g_gas[8];    /* compared: ray inits, sweep inits, coll tests (hits), contact checks, quads, faces, unscales */
static void pre_ga(hframe *f)
{
    uint8_t *p; size_t n;
    if (!ga_region(f, &p, &n)) return;
    if ((f->buf = malloc(3 * n))) { f->n = n; memcpy(f->buf, p, n); }
}
static void post_ga(hframe *f)
{
    uint8_t *p = NULL; size_t n = 0;
    const int has = ga_region(f, &p, &n);
    if (has && !f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = has ? pre + n : NULL, *port = has ? ret + n : NULL;
    if (has) { memcpy(ret, p, n); memcpy(p, pre, n); }
    const uint32_t eax = f->r_eax; const double st0 = f->r_st0;
    rep_ga(f);
    const uint32_t peax = f->r_eax; const double pst0 = f->r_st0;
    f->r_eax = eax; f->r_st0 = st0;
    if (has) { memcpy(port, p, n); memcpy(p, ret, n); }
    f->h->compared++;
    switch (f->h - H) {
    case H_RAY_INIT: g_gas[0]++; break;
    case H_SWEEP_INIT: g_gas[1]++; break;
    case H_COLL_TEST: g_gas[2]++; g_gas[3] += eax != 0; break;
    case H_CONTACT_SEEN: g_gas[4]++; break;
    case H_CHAN_QUAD: g_gas[5]++; break;
    case H_CHAN_FACE: g_gas[6]++; break;
    case H_SCREEN_UNSCALE: g_gas[7]++; break;
    }
    const int al = f->h == &H[H_CONTACT_SEEN] || f->h == &H[H_VEC3_EQ];
    if (f->h->fret ? memcmp(&st0, &pst0, 8) != 0 : al ? (uint8_t)eax != (uint8_t)peax : eax != peax)
        diverged(f->h, "result: retail %08x %.9g, port %08x %.9g", eax, st0, peax, pst0);
    else if (has && memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%08x +%x: retail %02x port %02x", A(p), (unsigned)i, ret[i], port[i]);
    }
}
/* the AI helpers (src/gai.c: FUN_00453700 … FUN_004540b0; each enemy kind's AI state calls them on its actor), the motion
 * channel's motion set / select FUN_00402930 / FUN_00403b10, the ranged draw FUN_00429130: shadows (the actor's 0x980
 * bytes, the channel's 0x108, the generator's state; EAX / AL / st0) + replace. The attack FUN_00453a50 (its id counter
 * 0x56ec80 outside the actor): replace only.
 * The walk chain — the idle FUN_00455c10, the wander FUN_004554b0, the walk FUN_00454830, the probe FUN_00454700 (its cast the
 * port's ray cast) — replace only (they draw the generator; no gate left); the sight check FUN_004541c0, the chase's crumbs
 * FUN_00454310, the step ahead FUN_00454570: shadows + replace. */
static long g_ai[24];    /* reset reset2 stop move-params hover-params init face hover float attack aim chan-set chan-motion range; (spare); (spare);
                          * probe walk wander idle (hooked); sees chase; step */
static uint32_t gate_sp_ai(int kind, uint32_t body, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s call site outside its function", what);
    return g_gc_esp[g_gc_n - 1] - body;
}
static void rep_ai(hframe *f)
{
    gplayer *a = (gplayer *)(uintptr_t)f->ecx;
    float x[10]; memcpy(x, f->a, sizeof x);
    switch (f->h - H) {
    case H_AI_RESET: g_ai[0]++; ai_reset(a); f->r_eax = 0; break;
    case H_AI_RESET2: g_ai[1]++; ai_reset2(a); f->r_eax = 0; break;
    case H_AI_STOP: g_ai[2]++; ai_stop(a, (uint8_t)f->a[0]); f->r_eax = (uint8_t)f->a[0]; break;
    case H_AI_MOVEP: g_ai[3]++; ai_move_params(a, (int32_t)f->a[0]); f->r_eax = f->a[0] * 0x108u; break;
    case H_AI_HOVERP: g_ai[4]++; ai_hover_params(a, (int32_t)f->a[0]); f->r_eax = f->a[0] * 0x108u; break;
    case H_AI_INIT: g_ai[5]++; ai_init(a); break;
    case H_AI_FACE: g_ai[6]++; ai_face(a, (const float *)(uintptr_t)f->a[0], x[1]); break;
    case H_AI_HOVER: g_ai[7]++; ai_hover(a, (int32_t)f->a[0]); break;
    case H_AI_FLOAT: g_ai[8]++; ai_float(a); break;
    case H_AI_ATTACK: g_ai[9]++; ai_attack(a, (int32_t)f->a[0], x[1], x[2], x[3], x[4], x[5], x[6], x[7], (int32_t)f->a[8], (int32_t)f->a[9]); break;
    case H_AI_AIM: g_ai[10]++; ai_aim(a, (int32_t)f->a[0]); break;
    case H_AI_PROBE: g_ai[16]++; f->r_eax = (uint32_t)ai_probe(a, x[0], x[1], x[2]); break;
    case H_AI_WALK: g_ai[17]++; ai_walk(a, (int32_t)f->a[0], (int32_t)f->a[1]); break;
    case H_AI_WANDER: g_ai[18]++; ai_wander(a); break;
    case H_AI_IDLE: g_ai[19]++; ai_idle(a); break;
    case H_AI_SEES: g_ai[14]++; f->r_eax = (f->r_eax & ~0xffu) | ai_sees(a, (const gplayer *)(uintptr_t)f->a[0], x[1], x[2], x[3]); break;
    case H_AI_CHASE: g_ai[15]++; f->r_eax = (f->r_eax & ~0xffu) | ai_chase(a, (const gplayer *)(uintptr_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2], (int32_t)f->a[3]); break;
    case H_AI_STEP: g_ai[23]++; f->r_eax = (uint32_t)ai_step_ahead(a, x[0], x[1]); break;
    case H_CHAN_SET: g_ai[11]++; chan_set((gchan *)(uintptr_t)f->ecx, (int32_t)f->a[0]); f->r_eax = 0; break;
    case H_CHAN_MOTION: g_ai[12]++; f->r_eax = (f->r_eax & ~0xffu) | chan_motion((gchan *)(uintptr_t)f->ecx, (int32_t)f->a[0], (int32_t)f->a[1]); break;
    case H_RANDOM_RANGE: g_ai[13]++; f->r_st0 = random_range(x[0], x[1]); break;
    }
}
static void ai_region(hframe *f, uint8_t **p, size_t *n)
{
    switch (f->h - H) {
    case H_CHAN_SET: case H_CHAN_MOTION: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gchan); return;
    case H_RANDOM_RANGE: *p = (uint8_t *)g_crandom; *n = sizeof(crandom); return;
    default: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gplayer); return;
    }
}
static void pre_ai(hframe *f)
{
    uint8_t *p; size_t n;
    ai_region(f, &p, &n);
    if ((f->buf = malloc(3 * n))) { f->n = n; memcpy(f->buf, p, n); }
}
static void post_ai(hframe *f)
{
    uint8_t *p; size_t n;
    ai_region(f, &p, &n);
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + n, *port = ret + n;
    memcpy(ret, p, n); memcpy(p, pre, n);
    const uint32_t eax = f->r_eax; const double st0 = f->r_st0;
    rep_ai(f);
    const uint32_t peax = f->r_eax; const double pst0 = f->r_st0;
    f->r_eax = eax; f->r_st0 = st0;
    memcpy(port, p, n); memcpy(p, ret, n);
    f->h->compared++;
    const int k = (int)(f->h - H);
    const int full = k == H_AI_RESET || k == H_AI_RESET2 || k == H_AI_STOP || k == H_AI_MOVEP || k == H_AI_HOVERP || k == H_CHAN_SET || k == H_AI_STEP;
    const int al = k == H_CHAN_MOTION || k == H_AI_SEES || k == H_AI_CHASE;
    if (f->h->fret ? memcmp(&st0, &pst0, 8) != 0 : al ? (uint8_t)eax != (uint8_t)peax : full && eax != peax)
        diverged(f->h, "result: retail %08x %.9g, port %08x %.9g", eax, st0, peax, pst0);
    else if (memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%08x +%x: retail %02x port %02x", A(p), (unsigned)i, ret[i], port[i]);
    }
}
/* the ray casts at the meshes' collision (src/gcast.c: FUN_00437aa0 / FUN_00437bd0 and their leaves; the octree, the pair
 * list 0x5dab74, the triangle tests). Shadows: the ray (0xC0 bytes) for the casts, the transforms and the triangle cast; the
 * plane (0x20) / triangle (0x60) for their builders; AL for the tests; the pair list's count for the octree walk. The pair
 * list's push / grow (new[] / delete[] through g_sys): replace only. */
static long g_gcs[20];   /* … [18] cast b, [19] mesh b */
static void cast_region(hframe *f, uint8_t **p, size_t *n)
{
    *p = NULL; *n = 0;
    switch (f->h - H) {
    case H_RAY_CAST_A: case H_RAY_CAST_C: case H_RAY_CAST_B: *p = (uint8_t *)(uintptr_t)f->a[0]; *n = sizeof(gray); break;
    case H_RAY_TO_LOCAL: case H_RAY_SET: case H_RAY_HIT_WORLD: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gray); break;
    case H_MESH_RAY_A: case H_MESH_RAY_C: case H_MESH_RAY_B: case H_CNODE_RAY: case H_PLANE_RAY: *p = (uint8_t *)(uintptr_t)f->a[0]; *n = sizeof(gray); break;
    case H_CPAIRS_RAY: *p = (uint8_t *)(uintptr_t)f->a[3]; *n = sizeof(gray); break;
    case H_TRI_FINISH: case H_TRI_CENTER: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gtri); break;
    case H_PLANE_SET: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gplane); break;
    }
}
static void rep_cast(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    switch (f->h - H) {
    case H_RAY_CAST_A: g_gcs[0]++; f->r_eax = ray_cast_a((gray *)(uintptr_t)a[0]); break;
    case H_RAY_CAST_C: g_gcs[1]++; f->r_eax = ray_cast_c((gray *)(uintptr_t)a[0]); break;
    case H_RAY_CAST_B: g_gcs[18]++; f->r_eax = ray_cast_b((gray *)(uintptr_t)a[0]); break;
    case H_MESH_RAY_B: g_gcs[19]++; mesh_ray_b(o, (gray *)(uintptr_t)a[0]); break;
    case H_RAY_TO_LOCAL: g_gcs[2]++; ray_to_local(o, (const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], (const D3DMATRIX *)(uintptr_t)a[2]); break;
    case H_RAY_SET: g_gcs[3]++; ray_set(o, (const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1]); break;
    case H_RAY_HIT_WORLD: g_gcs[4]++; ray_hit_to_world(o, (const D3DMATRIX *)(uintptr_t)a[0]); break;
    case H_TRI_FINISH: g_gcs[5]++; tri_finish(o); break;
    case H_PLANE_SET: g_gcs[6]++; plane_set(o, (const float *)(uintptr_t)a[0]); break;
    case H_TRI_CENTER: g_gcs[7]++; tri_center(o); break;
    case H_MESH_RAY_A: g_gcs[8]++; mesh_ray_a(o, (gray *)(uintptr_t)a[0]); break;
    case H_MESH_RAY_C: g_gcs[9]++; mesh_ray_c(o, (gray *)(uintptr_t)a[0]); break;
    case H_CNODE_RAY: g_gcs[10]++; cnode_ray(o, (gray *)(uintptr_t)a[0]); break;
    case H_CPAIRS_PUSH: g_gcs[11]++; cpairs_push((gtri **)(uintptr_t)a[0], a[1]); break;
    case H_CPAIRS_GROW: g_gcs[12]++; cpairs_grow(); break;
    case H_CBOX_ENDS: g_gcs[13]++; f->r_eax = (f->r_eax & ~0xffu) | cbox_ends_in(o, (const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1]); break;
    case H_CBOX_SEG: g_gcs[14]++; f->r_eax = (f->r_eax & ~0xffu) | cbox_seg((const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], (const float *)(uintptr_t)a[2]); break;
    case H_CPAIRS_RAY: g_gcs[15]++; cpairs_ray((float *)(uintptr_t)a[0], (float *)(uintptr_t)a[1], (const void **)(uintptr_t)a[2], (gray *)(uintptr_t)a[3]); break;
    case H_PLANE_RAY: g_gcs[16]++; f->r_eax = (f->r_eax & ~0xffu) | plane_ray(o, (gray *)(uintptr_t)a[0], (float *)(uintptr_t)a[1]); break;
    case H_TRI_HAS_POINT: { float e; memcpy(&e, &a[1], 4); g_gcs[17]++; f->r_eax = (f->r_eax & ~0xffu) | tri_has_point(o, (const float *)(uintptr_t)a[0], e); break; }
    case H_RAY_TRI: f->r_eax = (f->r_eax & ~0xffu) | ray_tri((const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], (const float *)(uintptr_t)a[2],
                                                             (const float *)(uintptr_t)a[3], (const float *)(uintptr_t)a[4], (float *)(uintptr_t)a[5],
                                                             (float *)(uintptr_t)a[6], (float *)(uintptr_t)a[7]); break;
    }
}
static void pre_cast(hframe *f)
{
    uint8_t *p; size_t n;
    cast_region(f, &p, &n);
    const size_t m = n + 16;                     /* + the extra outputs: *t (plane_ray, cpairs_ray), hit / rec (cpairs_ray), the list count */
    if ((f->buf = malloc(3 * m))) { f->n = m; if (n) memcpy(f->buf, p, n); }
    uint8_t *x = (uint8_t *)f->buf + n;
    if (!f->buf) return;
    memset(x, 0, 16);
    if (f->h == &H[H_PLANE_RAY]) memcpy(x, (void *)(uintptr_t)f->a[1], 4);
    if (f->h == &H[H_RAY_TRI]) for (int i = 0; i < 3; i++) memcpy(x + 4 * i, (void *)(uintptr_t)f->a[5 + i], 4);
    if (f->h == &H[H_CPAIRS_RAY]) { memcpy(x, (void *)(uintptr_t)f->a[1], 4); memcpy(x + 4, (void *)(uintptr_t)f->a[2], 4); memcpy(x + 8, (void *)(uintptr_t)f->a[0], 4); }
    if (f->h == &H[H_CNODE_RAY] || f->h == &H[H_RAY_CAST_A] || f->h == &H[H_RAY_CAST_C] || f->h == &H[H_RAY_CAST_B]) memcpy(x + 12, g_gcast.n, 4);
}
static void cast_extra(hframe *f, uint8_t *x, int put)   /* the extra outputs: read into x, or (put) written back from x */
{
    void *t = NULL, *rec = NULL, *hit = NULL;
    if (f->h == &H[H_PLANE_RAY]) t = (void *)(uintptr_t)f->a[1];
    if (f->h == &H[H_CPAIRS_RAY]) { t = (void *)(uintptr_t)f->a[1]; rec = (void *)(uintptr_t)f->a[2]; hit = (void *)(uintptr_t)f->a[0]; }
    if (t) { if (put) memcpy(t, x, 4); else memcpy(x, t, 4); }
    if (rec) { if (put) memcpy(rec, x + 4, 4); else memcpy(x + 4, rec, 4); }
    if (hit) { if (put) memcpy(hit, x + 8, 4); else memcpy(x + 8, hit, 4); }   /* hit[0] (the rest lies in the ray) */
    if (f->h == &H[H_RAY_TRI])   /* *t *u *v */
        for (int i = 0; i < 3; i++) { void *q = (void *)(uintptr_t)f->a[5 + i]; if (put) memcpy(q, x + 4 * i, 4); else memcpy(x + 4 * i, q, 4); }
    if (f->h == &H[H_CNODE_RAY] || f->h == &H[H_RAY_CAST_A] || f->h == &H[H_RAY_CAST_C] || f->h == &H[H_RAY_CAST_B]) { if (put) memcpy(g_gcast.n, x + 12, 4); else memcpy(x + 12, g_gcast.n, 4); }
}
static void post_cast(hframe *f)
{
    uint8_t *p; size_t n;
    cast_region(f, &p, &n);
    if (!f->buf) { f->h->skipped++; return; }
    const size_t m = f->n;
    uint8_t *pre = f->buf, *ret = pre + m, *port = ret + m;
    memset(ret + n, 0, 16);
    memset(port + n, 0, 16);
    if (n) memcpy(ret, p, n);
    cast_extra(f, ret + n, 0);
    if (n) memcpy(p, pre, n);
    cast_extra(f, pre + n, 1);
    const uint32_t eax = f->r_eax;
    rep_cast(f);
    const uint32_t peax = f->r_eax;
    f->r_eax = eax;
    if (n) memcpy(port, p, n);
    cast_extra(f, port + n, 0);
    if (n) memcpy(p, ret, n);
    cast_extra(f, ret + n, 1);
    f->h->compared++;
    const int al = f->h == &H[H_RAY_CAST_A] || f->h == &H[H_RAY_CAST_C] || f->h == &H[H_RAY_CAST_B] || f->h == &H[H_CBOX_ENDS] || f->h == &H[H_CBOX_SEG] ||
                   f->h == &H[H_PLANE_RAY] || f->h == &H[H_TRI_HAS_POINT] || f->h == &H[H_RAY_TRI];
    if (al && (uint8_t)eax != (uint8_t)peax)
        diverged(f->h, "AL: retail %02x port %02x", eax & 0xff, peax & 0xff);
    else if (memcmp(port, ret, m)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%s +%x: retail %02x port %02x", i < n ? "region" : "extra", (unsigned)(i < n ? i : i - n), ret[i], port[i]);
    }
}
/* GoActor's motion select FUN_0044d380 (sub esp, 4Ch; 3 pushes: its channel calls at entry − 0x5C with edi pushed, context
 * `GC_AMOTION`), reached by the idle FUN_0044e4c0 and the AI's move FUN_00453b60 (tail jumps: the caller's entry ESP) —
 * entry hooks (the template's gates call those two); the wander FUN_0044e320, hover FUN_0044cfd0, near-ground test
 * FUN_0044fdb0, the yaw's turn FUN_004e5f10 and rotation FUN_0044ec80: shadows (the actor's 0x980 bytes and the generator's
 * state; AL / st0 / EAX) + replace. */
static long g_am2[16];   /* motion idle ai-move (hooked); via the port idle ai-move; gates frames rise land run; wander hover near toward rot */
static uint32_t gate_sp_amotion(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_AMOTION) rh_fatal("gates: a motion-select call site outside it (%d)", k);
    g_am2[k]++;
    return g_gc_esp[g_gc_n - 1] - 0x5c;
}
static void b_am2_start(int k, gchan *c, gplayer *a, int32_t n) { gc_push(GC_MSTART, gate_sp_amotion(k) - 12u); mot_start(c, a, n); gc_pop(); }
static void b_am2_rise(gchan *c, gplayer *a, int32_t n) { b_am2_start(6, c, a, n); }
static void b_am2_land(gchan *c, gplayer *a, int32_t n) { b_am2_start(7, c, a, n); }
static void b_am2_run(gchan *c, gplayer *a) { gc_push(GC_MSTEP, gate_sp_amotion(8) - 8u); mot_step(c, a); gc_pop(); }
static void b_am2_motion(int k, gplayer *a)   /* a tail jump: the caller's entry ESP */
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_AMOTION) rh_fatal("gates: the motion select's tail call outside its caller");
    g_am2[k]++;
    gc_push(GC_AMOTION, g_gc_esp[g_gc_n - 1]);
    act_motion(a);
    gc_pop();
}
static void b_am2_idle_m(gplayer *a) { b_am2_motion(3, a); }
static void b_am2_ai_m(gplayer *a) { b_am2_motion(4, a); }
static void rep_am2(hframe *f)
{
    gplayer *a = (gplayer *)(uintptr_t)f->ecx;
    float x; memcpy(&x, &f->a[0], 4);
    switch (f->h - H) {
    case H_ACT_MOTION: g_am2[0]++; gc_push(GC_AMOTION, f->esp); act_motion(a); gc_pop(); break;
    case H_ACT_IDLE: g_am2[1]++; gc_push(GC_AMOTION, f->esp); act_idle(a); gc_pop(); break;       /* its tail call's context */
    case H_ACT_AI_MOVE: g_am2[2]++; gc_push(GC_AMOTION, f->esp); act_ai_move(a); gc_pop(); break;
    case H_ACT_WANDER: g_am2[9]++; act_wander(a); break;
    case H_ACT_HOVER: g_am2[10]++; act_hover(a); break;
    case H_ACT_NEAR_GROUND: g_am2[11]++; f->r_eax = (f->r_eax & ~0xffu) | act_near_ground(a); break;
    case H_ANG_TOWARD: { float r, c, t; memcpy(&r, &f->a[0], 4); memcpy(&c, &f->a[1], 4); memcpy(&t, &f->a[2], 4); g_am2[12]++;
                         f->r_st0 = ang_toward(r, c, t, (uint8_t)f->a[3]); break; }
    case H_ACT_ROT_Y: g_am2[13]++; f->r_eax = act_rot_y(a, x); break;
    }
}
#define AM2_N (sizeof(gplayer) + sizeof(crandom))   /* the actor + the generator (the wander draws) */
static void am2_get(hframe *f, uint8_t *b) { memcpy(b, (void *)(uintptr_t)f->ecx, sizeof(gplayer)); memcpy(b + sizeof(gplayer), g_crandom, sizeof(crandom)); }
static void am2_put(hframe *f, const uint8_t *b) { memcpy((void *)(uintptr_t)f->ecx, b, sizeof(gplayer)); memcpy(g_crandom, b + sizeof(gplayer), sizeof(crandom)); }
static void pre_am2(hframe *f)
{
    if (f->h == &H[H_ANG_TOWARD]) return;
    if ((f->buf = malloc(3 * AM2_N))) { f->n = AM2_N; am2_get(f, f->buf); }
}
static void post_am2(hframe *f)
{
    const int pure = f->h == &H[H_ANG_TOWARD];
    uint8_t *p = (uint8_t *)(uintptr_t)f->ecx;
    const size_t n = AM2_N;
    if (!pure && !f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pure ? NULL : pre + n, *port = pure ? NULL : ret + n;
    if (!pure) { am2_get(f, ret); am2_put(f, pre); }
    const uint32_t eax = f->r_eax; const double st0 = f->r_st0;
    rep_am2(f);
    const uint32_t peax = f->r_eax; const double pst0 = f->r_st0;
    f->r_eax = eax; f->r_st0 = st0;
    if (!pure) { am2_get(f, port); am2_put(f, ret); }
    f->h->compared++;
    const int k = (int)(f->h - H);
    if (pure ? memcmp(&st0, &pst0, 8) != 0 : k == H_ACT_NEAR_GROUND ? (uint8_t)eax != (uint8_t)peax : k == H_ACT_ROT_Y && eax != peax)
        diverged(f->h, "result: retail %08x %.9g, port %08x %.9g", eax, st0, peax, pst0);
    else if (!pure && memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%s +%x: retail %02x port %02x", i < sizeof(gplayer) ? "actor" : "generator", (unsigned)(i < sizeof(gplayer) ? i : i - sizeof(gplayer)), ret[i], port[i]);
    }
    (void)p;
}
/* the motion channel's AniScript (src/gmotion.c): the step FUN_00404790 (push ebp; and esp, ~7; 0x15AC + 3 pushes: its gates
 * at ((entry ESP − 4) & ~7) − 0x15B8, context `GC_MSTEP`), the start FUN_00405d30 (0x544 + 3: its step's entry at
 * ((entry − 4) & ~7) − 0x558, `GC_MSTART`), the point effects FUN_00403530 (gate at entry − 4, `GC_MFXA`) / FUN_004035e0
 * (− 0, `GC_MFXB`), the sounds FUN_00403ec0 / FUN_00449020 (− 0; the first tail-jumps into the second at the same ESP:
 * `GC_MSE` for both) — replace only (the step's leaf calls into them through pointers that push their entry contexts:
 * entry = the step's frame − 4 × pushes − 4). The dry run FUN_00402980 and the ungated leaves: shadows (the actor's 0x980
 * bytes and the channel's 0x108; EAX / AL) + replace. */
static long g_mo[32];    /* step start fx-a fx-b se act-se (hooked); via the port fx-a fx-b se step; gates create locus effect footstep spawn
                          * fx-a fx-b se se-at */
static uint32_t gate_sp_mo(int kind, uint32_t below, int k, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s call site outside its function", what);
    g_mo[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static uint32_t mo_step_frame(void) { return ((g_gc_esp[g_gc_n - 1] - 4u) & ~7u) - 0x15b8u; }
static uint32_t gate_sp_mstep(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_MSTEP) rh_fatal("gates: an AniScript step call site outside the step (%d)", k);
    g_mo[k]++;
    return mo_step_frame();
}
/* the object / locus / effect / spawn handlers: ported (rh_gmotobj.inc b_mo_create, b_mo_locus, b_mo_effect, b_mo_spawn) */
static void b_mo_footstep(gplayer *a, uint32_t k) { (void)gate_sp_mstep(13); act_step_se(a, k); }   /* the port (no gates) */
static void b_mo_fx_a(const int32_t *p, int32_t n, int32_t a, const float *at, int32_t b, int32_t c, int32_t d, uint32_t rgb)
{   /* the port (no gates) */
    (void)gate_sp_mo(GC_MFXA, 4, 15, "the point effect's");
    xx_pickups_rgb(p, (uint32_t)n, (uint32_t)a, at, b, c, d, rgb);
}
static void b_mo_fx_b(const int32_t *p, int32_t n, int32_t a, const float *at, int32_t b, int32_t c, int32_t d)
{   /* the port (no gates) */
    (void)gate_sp_mo(GC_MFXB, 0, 16, "the point effect's");
    xx_pickups(p, (uint32_t)n, (uint32_t)a, at, b, c, d);
}
static void mo_leaf_ctx(int kind, uint32_t pushes, int k)   /* a leaf called by the step's port: its entry below the step's frame */
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_MSTEP) rh_fatal("gates: an AniScript leaf call outside the step");
    g_mo[k]++;
    gc_push(kind, mo_step_frame() - 4u * pushes - 4u);
}
static void b_mo_fx_a_p(gchan *c, gplayer *a, const int32_t *d, uint32_t n) { mo_leaf_ctx(GC_MFXA, 3, 6); mot_fx_a(c, a, d, n); gc_pop(); }
static void b_mo_fx_b_p(gchan *c, gplayer *a, const int32_t *d, uint32_t n) { mo_leaf_ctx(GC_MFXB, 3, 7); mot_fx_b(c, a, d, n); gc_pop(); }
static void b_mo_se_p(gchan *c, gplayer *a, const int32_t *d) { mo_leaf_ctx(GC_MSE, 2, 8); mot_se(c, a, d); gc_pop(); }
static int32_t b_mo_step_p(gchan *c, gplayer *a)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_MSTART) rh_fatal("gates: the AniScript start's step outside the start");
    g_mo[9]++;
    gc_push(GC_MSTEP, ((g_gc_esp[g_gc_n - 1] - 4u) & ~7u) - 0x558u);
    const int32_t r = mot_step(c, a);
    gc_pop();
    return r;
}
static void rep_mo(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    switch (f->h - H) {
    case H_MOT_STEP: g_mo[0]++; gc_push(GC_MSTEP, f->esp); f->r_eax = (uint32_t)mot_step(o, (gplayer *)(uintptr_t)a[0]); gc_pop(); break;
    case H_MOT_START: g_mo[1]++; gc_push(GC_MSTART, f->esp); f->r_eax = (uint32_t)mot_start(o, (gplayer *)(uintptr_t)a[0], (int32_t)a[1]); gc_pop(); break;
    case H_MOT_FXA: g_mo[2]++; gc_push(GC_MFXA, f->esp); mot_fx_a(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1], a[2]); gc_pop(); break;
    case H_MOT_FXB: g_mo[3]++; gc_push(GC_MFXB, f->esp); mot_fx_b(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1], a[2]); gc_pop(); break;
    case H_MOT_SE: g_mo[4]++; gc_push(GC_MSE, f->esp); mot_se(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1]); gc_pop(); break;
    case H_ACT_SE: g_mo[5]++; gc_push(GC_MSE, f->esp); act_se(o, (int32_t)a[0], (uint8_t)a[1]); gc_pop(); break;
    case H_MOT_FRAMES: g_mo[19]++; f->r_eax = (uint32_t)mot_frames(o, (int32_t)a[0], a[1], a[2]); break;
    case H_MOT_ENTRY: g_mo[20]++; f->r_eax = A(mot_entry(o, (int32_t)a[0])); break;
    case H_MOT_SHIFT: g_mo[21]++; f->r_eax = mot_shift(a[0], (int32_t)a[1]); break;
    case H_MOT_FLAG: g_mo[22]++; f->r_eax = A(mot_flag(o, (int32_t *)(uintptr_t)a[0], a[1])); break;
    case H_CHAN_CLEAR: g_mo[23]++; chan_clear(o); break;
    case H_ACT_BLEND: { float r; memcpy(&r, &a[2], 4); g_mo[24]++; act_blend(o, (const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], r, a[3]); break; }
    case H_MOT_TAKEOFF: g_mo[25]++; mot_take_off(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1]); break;
    case H_MOT_DUST: g_mo[26]++; mot_dust(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1]); break;
    case H_MOT_ATTACK: g_mo[27]++; mot_attack(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1]); break;
    case H_MOT_PUSH: g_mo[28]++; mot_push(o, (gplayer *)(uintptr_t)a[0], (const int32_t *)(uintptr_t)a[1]); break;
    case H_MOT_CMP: g_mo[29]++; f->r_eax = (uint32_t)mot_cmp((int32_t)a[0], a[1], (int32_t)a[2]); break;
    case H_PS_EQUIPPED: g_mo[30]++; f->r_eax = (f->r_eax & ~0xffu) | ps_equipped(a[0]); break;
    }
}
/* the shadows' regions: the actor (0x980) and the channel (0x108) when it lies outside it */
static int mo_regions(hframe *f, uint8_t **p, size_t *n)
{
    switch (f->h - H) {
    case H_CHAN_CLEAR: p[0] = (uint8_t *)(uintptr_t)f->ecx; n[0] = sizeof(gchan); return 1;
    case H_ACT_BLEND: p[0] = (uint8_t *)(uintptr_t)f->ecx; n[0] = sizeof(gplayer); return 1;
    case H_MOT_TAKEOFF: case H_MOT_DUST: case H_MOT_ATTACK: case H_MOT_PUSH: {
        p[0] = (uint8_t *)(uintptr_t)f->a[0]; n[0] = sizeof(gplayer);
        const uint32_t ch = f->ecx, ac = f->a[0];
        if (ch >= ac && ch + sizeof(gchan) <= ac + sizeof(gplayer)) return 1;
        p[1] = (uint8_t *)(uintptr_t)ch; n[1] = sizeof(gchan); return 2;
    }
    }
    return 0;
}
static void pre_mo(hframe *f)
{
    uint8_t *p[2]; size_t n[2] = { 0, 0 };
    const int k = mo_regions(f, p, n);
    const size_t m = n[0] + n[1];
    if (!k) return;
    if ((f->buf = malloc(3 * m))) { f->n = m; memcpy(f->buf, p[0], n[0]); if (k > 1) memcpy((uint8_t *)f->buf + n[0], p[1], n[1]); }
}
static void mo_get(uint8_t *b, uint8_t **p, const size_t *n, int k) { memcpy(b, p[0], n[0]); if (k > 1) memcpy(b + n[0], p[1], n[1]); }
static void mo_put(const uint8_t *b, uint8_t **p, const size_t *n, int k) { memcpy(p[0], b, n[0]); if (k > 1) memcpy(p[1], b + n[0], n[1]); }
static void post_mo(hframe *f)
{
    uint8_t *p[2]; size_t n[2] = { 0, 0 };
    const int k = mo_regions(f, p, n);
    const size_t m = n[0] + n[1];
    if (k && !f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = k ? pre + m : NULL, *port = k ? ret + m : NULL;
    if (k) { mo_get(ret, p, n, k); mo_put(pre, p, n, k); }
    const uint32_t eax = f->r_eax;
    rep_mo(f);
    const uint32_t peax = f->r_eax;
    f->r_eax = eax;
    if (k) { mo_get(port, p, n, k); mo_put(ret, p, n, k); }
    f->h->compared++;
    const int h = (int)(f->h - H);
    const int res = h == H_MOT_FRAMES || h == H_MOT_ENTRY || h == H_MOT_SHIFT || h == H_MOT_FLAG || h == H_MOT_CMP;
    if (res ? eax != peax : h == H_PS_EQUIPPED && (uint8_t)eax != (uint8_t)peax)
        diverged(f->h, "result: retail %08x port %08x", eax, peax);
    else if (k && memcmp(port, ret, m)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%s +%x: retail %02x port %02x", i < n[0] ? "region" : "channel", (unsigned)(i < n[0] ? i : i - n[0]), ret[i], port[i]);
    }
}
/* the collision sweep (src/gcast.c: FUN_00437020 and its leaves — the local-space transforms, the octree walk with the grown
 * box, the slide FUN_004ce4d0 in the unit sphere's space, the contacts FUN_004cd810, the segment / plane / triangle helpers;
 * the lists 0x5dab50..0x5dab70). Shadows: the sweep (its 0x6C bytes; AL — the lists are its scratch), the pure tests (AL /
 * st0 / EAX), the segment heads' caches; the rest replace only. */
static long g_sws[32];
static float swa(const uint32_t *a, int i) { float x; memcpy(&x, &a[i], 4); return x; }
static void rep_sweep(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
#define P(i) ((void *)(uintptr_t)a[i])
    switch (f->h - H) {
    case H_SWEEP_MESHES: g_sws[0]++; f->r_eax = sweep_meshes(P(0)); break;
    case H_SWEEP_TO_LOCAL: g_sws[1]++; sweep_to_local(o, P(0), P(1), P(2)); break;
    case H_SWEEP_TO_WORLD: g_sws[2]++; sweep_to_world(o, P(0)); break;
    case H_SWEEP_SET: g_sws[3]++; sweep_set(o, P(0), P(1)); break;
    case H_MESH_SWEEP_A: g_sws[4]++; mesh_sweep_a(o, P(0)); break;
    case H_CNODE_SWEEP: g_sws[5]++; cnode_sweep(o, P(0)); break;
    case H_CBOX_ENDS_R: g_sws[6]++; f->r_eax = (f->r_eax & ~0xffu) | cbox_ends_in_r(o, P(0), P(1), swa(a, 2)); break;
    case H_SWEEP_SLIDE: g_sws[7]++; f->r_eax = A(sweep_slide(P(0), P(1), P(2), P(3))); break;
    case H_SWEEP_CONTACTS: g_sws[8]++; sweep_contacts(swa(a, 0), P(1)); break;
    case H_TRI_SCALE: g_sws[9]++; tri_scale(o, P(0), swa(a, 1)); break;
    case H_SKIP_PUSH: g_sws[10]++; skip_push(P(0)); break;
    case H_HITS_PUSH: g_sws[11]++; hits_push(P(0)); break;
    case H_SEG_UNIT: g_sws[12]++; f->r_eax = A(seg_unit(o)); break;
    case H_SEG_UD: g_sws[13]++; f->r_st0 = seg_ud(o); break;
    case H_PLANE_DIST: g_sws[14]++; f->r_st0 = plane_dist(o, P(0)); break;
    case H_PLANE_PROJECT: g_sws[15]++; plane_project(o, P(0), P(1)); break;
    case H_SEG_PLANE_RAY: g_sws[16]++; f->r_eax = (f->r_eax & ~0xffu) | seg_plane_ray(o, P(0), P(1)); break;
    case H_SEG_PLANE_DIST: g_sws[17]++; f->r_st0 = seg_plane_dist(o, P(0)); break;
    case H_SEG_PLANE_PROJECT: g_sws[18]++; f->r_eax = A(seg_plane_project(o, P(0), P(1))); break;
    case H_SEG_INIT: g_sws[19]++; seg_init(o, P(0), P(1)); break;
    case H_SEG_SPHERE: g_sws[20]++; f->r_eax = (f->r_eax & ~0xffu) | seg_sphere(swa(a, 0), P(1), P(2), P(3)); break;
    case H_LINE_NEAR: g_sws[21]++; f->r_eax = A(line_near(P(0), P(1), P(2), P(3))); break;
    case H_SEG_NEAR: g_sws[22]++; f->r_eax = (f->r_eax & ~0xffu) | seg_near(P(0), P(1), P(2), P(3)); break;
    case H_TRI_EDGE_NEAR: g_sws[23]++; f->r_eax = (f->r_eax & ~0xffu) | tri_edge_near(o, P(0), P(1), P(2), P(3)); break;
    case H_SEG_WITHIN: g_sws[24]++; f->r_eax = seg_within(P(0), P(1), P(2), swa(a, 3)); break;
    case H_TRI_SPHERE_NEAR: g_sws[25]++; f->r_eax = (f->r_eax & ~0xffu) | tri_sphere_near(swa(a, 0), P(1), P(2), P(3)); break;
    }
#undef P
}
static void sweep_region(hframe *f, uint8_t **p, size_t *n)
{
    *p = NULL; *n = 0;
    switch (f->h - H) {
    case H_SWEEP_MESHES: *p = (uint8_t *)(uintptr_t)f->a[0]; *n = sizeof(gsweep); break;
    case H_SEG_UD: case H_SEG_PLANE_DIST: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(gseg); break;
    }
}
static void pre_sweep(hframe *f)
{
    uint8_t *p; size_t n;
    sweep_region(f, &p, &n);
    if (!n) return;
    if ((f->buf = malloc(3 * n))) { f->n = n; memcpy(f->buf, p, n); }
}
static void post_sweep(hframe *f)
{
    uint8_t *p; size_t n;
    sweep_region(f, &p, &n);
    if (n && !f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = n ? pre + n : NULL, *port = n ? ret + n : NULL;
    if (n) { memcpy(ret, p, n); memcpy(p, pre, n); }
    const uint32_t eax = f->r_eax; const double st0 = f->r_st0;
    rep_sweep(f);
    const uint32_t peax = f->r_eax; const double pst0 = f->r_st0;
    f->r_eax = eax; f->r_st0 = st0;
    if (n) { memcpy(port, p, n); memcpy(p, ret, n); }
    f->h->compared++;
    const int k = (int)(f->h - H);
    const int al = k == H_SWEEP_MESHES || k == H_CBOX_ENDS_R || k == H_SEG_SPHERE || k == H_SEG_NEAR || k == H_TRI_SPHERE_NEAR;
    if (f->h->fret ? memcmp(&st0, &pst0, 8) != 0 : al ? (uint8_t)eax != (uint8_t)peax : k == H_SEG_WITHIN && eax != peax)
        diverged(f->h, "result: retail %08x %.9g, port %08x %.9g", eax, st0, peax, pst0);
    else if (n && memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "+%x: retail %02x port %02x", (unsigned)i, ret[i], port[i]);
    }
}
/* the per-enemy AI routines (src/genemy_a.c / genemy_b.c: each enemy kind's AI state, thiscall on the actor; the template
 * state's port calls them through its gate, retail's templates by `call`) — entry hooks; shadows (the actor's 0x980 bytes,
 * the generator's state, the attack id counter 0x56ec80) + replace; the boss's 0x45f270 (the fight flag 0x579c5c, the HUD)
 * replace only */
static long g_en[61];
static long g_en61;                      /* enemy_ai61 (genemy_h.c) */
static void rep_en(hframe *f)
{
    gplayer *a = (gplayer *)(uintptr_t)f->ecx;
    gc_push(GC_EN, f->esp);               /* the routines' gates (rh_enemy_d.inc) and calls into the enemy stats */
    switch (f->h - H) {
    case H_EN5: g_en[0]++; enemy5_ai(a); break;
    case H_EN11: g_en[1]++; enemy11_ai(a); break;
    case H_EN50: g_en[2]++; enemy50_ai(a); break;
    case H_EN51: g_en[3]++; enemy51_ai(a); break;
    case H_EN52: g_en[4]++; enemy52_ai(a); break;
    case H_EN55: g_en[5]++; enemy55_ai(a); break;
    case H_EN60: g_en[6]++; enemy60_ai(a); break;
    case H_EN14: g_en[7]++; enemy_ai14(a); break;
    case H_EN15: g_en[8]++; enemy_ai15(a); break;
    case H_EN16: g_en[9]++; enemy_ai16(a); break;
    case H_EN17: g_en[10]++; enemy_ai17(a); break;
    case H_EN31: g_en[11]++; enemy_ai31(a); break;
    case H_EN32: g_en[12]++; enemy_ai32(a); break;
    case H_EN36: g_en[13]++; enemy_ai36(a); break;
    case H_EN39: g_en[14]++; enemy_ai39(a); break;
    case H_EN44: g_en[15]++; enemy_ai44(a); break;
    case H_EN3: g_en[16]++; enemy_ai3(a); break;
    case H_EN7: g_en[17]++; enemy_ai7(a); break;
    case H_EN9: g_en[18]++; enemy_ai9(a); break;
    case H_EN10: g_en[19]++; enemy_ai10(a); break;
    case H_EN21: g_en[20]++; enemy_ai21(a); break;
    case H_EN26: g_en[21]++; enemy_ai26(a); break;
    case H_EN30: g_en[22]++; enemy_ai30(a); break;
    case H_EN35: g_en[23]++; enemy_ai35(a); break;
    case H_EN42: g_en[24]++; enemy_ai42(a); break;
    case H_EN12: g_en[25]++; enemy_ai12(a); break;
    case H_EN13: g_en[26]++; enemy_ai13(a); break;
    case H_EN19: g_en[27]++; enemy_ai19(a); break;
    case H_EN24: g_en[28]++; enemy_ai24(a); break;
    case H_EN25: g_en[29]++; enemy_ai25(a); break;
    case H_EN40: g_en[30]++; enemy_ai40(a); break;
    case H_EN62: g_en[31]++; enemy_ai62(a); break;
    case H_EN63: g_en[32]++; enemy_ai63(a); break;
    case H_EN71: g_en[33]++; enemy_ai71(a); break;
    case H_EN72: g_en[34]++; enemy_ai72(a); break;
    case H_EN4: g_en[35]++; enemy_ai4(a); break;
    case H_EN8: g_en[36]++; enemy_ai8(a); break;
    case H_EN22: g_en[37]++; enemy_ai22(a); break;
    case H_EN23: g_en[38]++; enemy_ai23(a); break;
    case H_EN33: g_en[39]++; enemy_ai33(a); break;
    case H_EN48: g_en[40]++; enemy_ai48(a); break;
    case H_EN64: g_en[41]++; enemy_ai64(a); break;
    case H_EN65: g_en[42]++; enemy_ai65(a); break;
    case H_EN66: g_en[43]++; enemy_ai66(a); break;
    case H_EN67: g_en[44]++; enemy_ai67(a); break;
    case H_EN59: g_en[45]++; enemy_ai59(a); break;
    case H_EN68: g_en[46]++; enemy_ai68(a); break;
    case H_EN69: g_en[47]++; enemy_ai69(a); break;
    case H_EN70: g_en[48]++; enemy_ai70(a); break;
    case H_EN18: g_en[49]++; enemy_ai18(a); break;
    case H_EN28: g_en[50]++; enemy_ai28(a); break;
    case H_EN29: g_en[51]++; enemy_ai29(a); break;
    case H_EN38: g_en[52]++; enemy_ai38(a); break;
    case H_EN45: g_en[53]++; enemy_ai45(a); break;
    case H_EN49: g_en[54]++; enemy_ai49(a); break;
    case H_EN27: g_en[55]++; enemy_ai27(a); break;
    case H_EN20: g_en[56]++; enemy_ai20(a); break;
    case H_EN41: g_en[57]++; enemy_ai41(a); break;
    case H_EN37: g_en[58]++; enemy_ai37(a); break;
    case H_EN47: g_en[59]++; enemy_ai47(a); break;
    case H_EN46: g_en[60]++; enemy_ai46(a); break;
    case H_EN61: g_en61++; enemy_ai61(a); break;
    }
    gc_pop();
}
#define EN_N (sizeof(gplayer) + sizeof(crandom) + 4)
static void en_get(hframe *f, uint8_t *b) { memcpy(b, (void *)(uintptr_t)f->ecx, sizeof(gplayer)); memcpy(b + sizeof(gplayer), g_crandom, sizeof(crandom)); memcpy(b + sizeof(gplayer) + sizeof(crandom), g_gai.atk_seq, 4); }
static void en_put(hframe *f, const uint8_t *b) { memcpy((void *)(uintptr_t)f->ecx, b, sizeof(gplayer)); memcpy(g_crandom, b + sizeof(gplayer), sizeof(crandom)); memcpy(g_gai.atk_seq, b + sizeof(gplayer) + sizeof(crandom), 4); }
static void pre_en(hframe *f) { if ((f->buf = malloc(3 * EN_N))) { f->n = EN_N; en_get(f, f->buf); } }
static void post_en(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + EN_N, *port = ret + EN_N;
    en_get(f, ret); en_put(f, pre);
    rep_en(f);
    en_get(f, port); en_put(f, ret);
    f->h->compared++;
    if (memcmp(port, ret, EN_N)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        const char *w = i < sizeof(gplayer) ? "actor" : i < sizeof(gplayer) + sizeof(crandom) ? "generator" : "attack id";
        const size_t o = i < sizeof(gplayer) ? i : i < sizeof(gplayer) + sizeof(crandom) ? i - sizeof(gplayer) : i - sizeof(gplayer) - sizeof(crandom);
        diverged(f->h, "%s +%x: retail %02x port %02x", w, (unsigned)o, ret[i], port[i]);
    }
}
#include "rh_enemy_d.inc"
/* genemy_c.c's helpers: the enemy stats FUN_0042f5e0 (push ebp; and esp, ~3Fh; sub esp, 34h; 3 pushes: its __CIpow gates at
 * ((entry ESP − 4) & ~0x3F) − 0x40, context `GC_ESTAT`; __CIpow 0x4fa9e0 a usercall: st1 the base, st0 the exponent, st0
 * the result), reached by the twins / 62 / 63 through pointers that push its entry (their entry − 0x30 / 0x24 / 0x1C) —
 * replace only, like the rest (they write the purse, the effects, the actor's placement); the third ray cast FUN_00437970
 * and its dispatch FUN_0048ed00: the casts' shadows */
static long g_ec[24];
/* the view cone FUN_00456210 / FUN_00456380 (src/rview.c; its __CIacos / __CIatan the port's, crtm.c) — shadows (AL) +
 * replace */
static long g_vc[4];     /* -, -, sees, cone (hooked) */
static void rep_vc(hframe *f)
{
    const uint32_t *a = f->a;
    float x[6]; memcpy(x, a, sizeof x);
    uint8_t r;
    if (f->h == &H[H_VIEW_SEES]) { g_vc[2]++; r = view_sees((const float *)(uintptr_t)a[0], x[1]); }
    else { g_vc[3]++; r = view_cone((const float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1], x[2], x[3], (const float *)(uintptr_t)a[4], x[5]); }
    f->r_eax = (f->r_eax & ~0xffu) | r;
}
static void post_vc(hframe *f)
{
    const uint32_t eax = f->r_eax;
    rep_vc(f);
    const uint32_t p = f->r_eax;
    f->r_eax = eax;
    f->h->compared++;
    if ((uint8_t)eax != (uint8_t)p) diverged(f->h, "AL: retail %02x port %02x", eax & 0xff, p & 0xff);
}
/* the player's death FUN_0044ecf0 / life FUN_00452550 / state 1's FUN_00452680 (src/gactpl.c): contexts `GC_PDIE` /
 * `GC_PLIVE` / `GC_PLIVE1` (their entries): the game over 0x437790 at 0x44ecf0's entry − 4 (push esi), the stats update's
 * and the sprite step's ports at their entries (− 8, − 0xC); the player state 0x450ad0 at 0x452550's − 0x18 (sub esp, 0Ch; 3
 * pushes) / 0x452680's − 8 (2 pushes) — replace only (the HUD, pstate, the sounds) */
static long g_plc[12];    /* die live live1 (hooked); gates game-over stats mot-first mot state; die1: fx fx blood; hooked */
static uint32_t gate_sp_pl(int k, int kind)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: a player callee's call site outside it (%d)", k);
    g_plc[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static void b_pl_game_over(void) { gate_call(0x437790u, gate_sp_pl(3, GC_PDIE) - 4, 0, NULL, 0); }
static void b_pl_stats(void) { gc_push(GC_PSUPD, gate_sp_pl(4, GC_PDIE) - 8); ps_update(); gc_pop(); }
static int32_t b_pl_mot(int k, gchan *c, gplayer *a) { gc_push(GC_MSTEP, gate_sp_pl(k, GC_PDIE) - 0xc); const int32_t r = mot_step(c, a); gc_pop(); return r; }
static int32_t b_pl_mot_first(gchan *c, gplayer *a) { return b_pl_mot(5, c, a); }
static int32_t b_pl_mot_b(gchan *c, gplayer *a) { return b_pl_mot(6, c, a); }
static void *b_d1_fx(int k, int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, const void *stats,
                     float d, float e, int32_t f, int32_t g, int32_t h)   /* 0x44d0e0's effects: fx_spawn at its entry − 0x30 − 0x34 */
{
    uint32_t w[12] = { (uint32_t)id, A(at), A(v), A(scale), (uint32_t)b, (uint32_t)c, A(stats), 0, 0, (uint32_t)f, (uint32_t)g, (uint32_t)h };
    memcpy(&w[7], &d, 4); memcpy(&w[8], &e, 4);
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_pl(k, GC_DIE1) - 0x30, w);
}
static void *b_d1_fx_a(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, const void *stats, float d,
                       float e, int32_t f, int32_t g, int32_t h) { return b_d1_fx(8, id, at, v, scale, b, c, stats, d, e, f, g, h); }
static void *b_d1_fx_b(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, const void *stats, float d,
                       float e, int32_t f, int32_t g, int32_t h) { return b_d1_fx(9, id, at, v, scale, b, c, stats, d, e, f, g, h); }
static uint8_t b_d1_blood(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r, int32_t keep,
                          int32_t white)   /* xx_blood's context: its entry = 0x44d0e0's − 0x30 − 0x2C */
{
    gc_push(GC_XN_BLOOD, gate_sp_pl(10, GC_DIE1) - 0x30 - 0x2c);
    const uint8_t res = xx_blood(n, rgb, step, life, lo, hi, at, r, keep, white);
    gc_pop();
    return res;
}
static void rep_pl(hframe *f)
{
    gplayer *a = (gplayer *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_PLAYER_DIE: g_plc[0]++; gc_push(GC_PDIE, f->esp); player_die(a); gc_pop(); break;
    case H_PLAYER_LIVE: g_plc[1]++; gc_push(GC_PLIVE, f->esp); player_live(a); gc_pop(); break;
    case H_PLAYER_LIVE1: g_plc[2]++; gc_push(GC_PLIVE1, f->esp); player_live1(a); gc_pop(); break;
    case H_STEP_SE: act_step_se(a, f->a[0]); break;
    case H_ACT_DIE1: g_plc[11]++; gc_push(GC_DIE1, f->esp); actor_die1(a); gc_pop(); break;
    }
}
static uint32_t gate_sp_estat(int k)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_ESTAT) rh_fatal("gates: an enemy stats call site outside it (%d)", k);
    g_ec[k]++;
    return ((g_gc_esp[g_gc_n - 1] - 4u) & ~0x3fu) - 0x40u;
}
static double b_ec_pow_hp(double x, double y) { (void)gate_sp_estat(0); return crt_ci_pow(x, y); }
static double b_ec_pow_str(double x, double y) { (void)gate_sp_estat(1); return crt_ci_pow(x, y); }
static double b_ec_pow_def(double x, double y) { (void)gate_sp_estat(2); return crt_ci_pow(x, y); }
static double b_ec_pow_exp(double x, double y) { (void)gate_sp_estat(3); return crt_ci_pow(x, y); }
static double b_ec_pow_lv(double x, double y) { (void)gate_sp_estat(4); return crt_ci_pow(x, y); }
static double b_ec_pow_gold(double x, double y) { (void)gate_sp_estat(5); return crt_ci_pow(x, y); }
static void ec_stats(int k, uint32_t below, gplayer *a, uint32_t rec, uint32_t lv)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_EN) rh_fatal("gates: the enemy stats called outside an enemy routine (%d)", k);
    g_ec[k]++;
    gc_push(GC_ESTAT, g_gc_esp[g_gc_n - 1] - below);
    enemy_stats(a, rec, lv);
    gc_pop();
}
static void b_ec_stats_twin(gplayer *a, uint32_t rec, uint32_t lv) { ec_stats(6, 0x30, a, rec, lv); }
static void b_ec_stats_62(gplayer *a, uint32_t rec, uint32_t lv) { ec_stats(7, 0x24, a, rec, lv); }
static void b_ec_stats_63(gplayer *a, uint32_t rec, uint32_t lv) { ec_stats(8, 0x1c, a, rec, lv); }
static void rep_ec(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    float x0; memcpy(&x0, &a[0], 4);
    switch (f->h - H) {
    case H_AI_TAKE_OFF: g_ec[9]++; ai_take_off(o, x0); break;
    case H_AI_CHILDREN: g_ec[10]++; f->r_eax = (uint32_t)ai_children(o); break;
    case H_ANG_FROM_DEG: g_ec[11]++; f->r_st0 = ang_from_deg((int32_t)a[0]); break;
    case H_ESTATS: g_ec[12]++; gc_push(GC_ESTAT, f->esp); enemy_stats((gplayer *)(uintptr_t)a[0], a[1], a[2]); gc_pop(); break;
    case H_EMEL_ADD: g_ec[13]++; f->r_eax = (f->r_eax & ~0xffu) | emel_add((int32_t)a[0]); break;
    case H_GOLD_ADD: g_ec[14]++; f->r_eax = (f->r_eax & ~0xffu) | gold_add((int32_t)a[0]); break;
    case H_FX_END_OWNED: g_ec[15]++; fx_end_owned((const void *)(uintptr_t)a[0]); break;
    case H_VEC_XZ_UNIT: g_ec[16]++; vec_xz_unit((float *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1]); break;
    case H_ACTOR_PLACE: { float yaw; memcpy(&yaw, &a[1], 4); g_ec[17]++; f->r_eax = actor_place(o, (const float *)(uintptr_t)a[0], yaw); break; }
    case H_FX_ATTACH: g_ec[18]++; f->r_eax = (f->r_eax & ~0xffu) | fx_attach(o, (const void *)(uintptr_t)a[0], (const float *)(uintptr_t)a[1],
                                                                         (const float *)(uintptr_t)a[2], (const float *)(uintptr_t)a[3],
                                                                         (uint8_t)a[4]); break;   /* thiscall on the effect */
    }
}
#include "rh_gaistep.inc"
#include "rh_enemy_f.inc"
#include "rh_enemy_e.inc"
#include "rh_enemy_h.inc"
/* the enemies' AI pre-step FUN_00454f10 (GC_AISTEP), its event dispatch FUN_00454e90, the hit reaction FUN_00454a00
 * (GC_AIHIT), the death FUN_004556d0 (GC_AIDIE), the all-fall FUN_0042e590 — entry hooks (the template's gates call the
 * pre-step and the death), replace only (effects, drops, the purse, other actors) */
static long g_gst[5];
static void rep_gst(hframe *f)
{
    gplayer *a = (gplayer *)(uintptr_t)f->ecx;
    float x0, x1; memcpy(&x0, &f->a[0], 4); memcpy(&x1, &f->a[1], 4);
    switch (f->h - H) {
    case H_AI_PRESTEP: g_gst[0]++; gc_push(GC_AISTEP, f->esp); ai_prestep(a); gc_pop(); break;
    case H_AI_EVENT: g_gst[1]++; ai_event(a, (int32_t)f->a[0]); break;
    case H_AI_HIT: g_gst[2]++; gc_push(GC_AIHIT, f->esp); ai_hit(a, x0, x1); gc_pop(); break;
    case H_AI_DIE: g_gst[3]++; gc_push(GC_AIDIE, f->esp); ai_die(a); gc_pop(); break;
    case H_ACTORS_FELL: g_gst[4]++; actors_fell(); break;
    }
}
/* the sound-effect playback (src/gsound.c): the play FUN_004432a0 / FUN_004432f0 (55 / 34 callers), the load FUN_004431a0,
 * the queue FUN_004d5370 / FUN_004d53f0 / FUN_004d4ce0, the banks FUN_004d5eb0 / FUN_004d5610 / FUN_004d69b0, the voices,
 * the waves (the riff walk FUN_004ef040 is a usercall: called by the port only) — replace only (DirectSound COM calls on
 * retail's interfaces — rhost's fake —, the queue's lock, the heap) */
static long g_gsd[16];
static void rep_gsd(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
#define P(i) ((void *)(uintptr_t)a[i])
    switch (f->h - H) {
    case H_GS_PLAY: g_gsd[0]++; gs_play((int32_t)a[0], (int32_t)a[1]); break;
    case H_GS_PLAY_AT: g_gsd[1]++; gs_play_at((int32_t)a[0], P(1)); break;
    case H_GS_LOAD: g_gsd[2]++; f->r_eax = (uint32_t)gs_effect_load((int32_t)a[0]); break;
    case H_GS_QUEUE: g_gsd[3]++; gs_queue_play((int32_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    case H_GS_QUEUE_AT: g_gsd[4]++; gs_queue_play_at((int32_t)a[0], (int32_t)a[1], P(2)); break;
    case H_GS_SLOT: g_gsd[5]++; f->r_eax = A(gs_slot_alloc(a[0], a[1], (int32_t)a[2])); break;
    case H_GS_RESTORE: g_gsd[6]++; f->r_eax = (uint32_t)gs_bank_restore(o); break;
    case H_GS_BANK_LOAD: g_gsd[7]++; f->r_eax = (uint32_t)gs_bank_load(P(0)); break;
    case H_GS_BANK_CREATE: g_gsd[8]++; f->r_eax = (uint32_t)gs_bank_create(o, P(0), P(1)); break;
    case H_GS_VOICE_CTOR: g_gsd[9]++; gs_voice_ctor(o); f->r_eax = f->ecx; break;   /* a constructor: EAX this */
    case H_GS_VOICE_INIT: g_gsd[10]++; gs_voice_init(o); break;
    case H_GS_EAX: g_gsd[11]++; f->r_eax = (uint32_t)gs_eax_query(o, P(0), P(1)); break;
    case H_GS_WAVE_LOAD: g_gsd[12]++; f->r_eax = (uint32_t)gs_wave_load(o, P(0)); break;
    case H_GS_WAVE_FREE: g_gsd[13]++; gs_wave_free(o); break;
    case H_GS_WAVE_UPLOAD: g_gsd[14]++; f->r_eax = (uint32_t)gs_wave_upload(o, P(0), a[1]); break;
    }
#undef P
}
#include "rh_geffect.inc"
/* the effect spawner FUN_00429a20 (src/geffect.c: a GoEffect, its placement, its table's children / particle systems; the GoXx
 * branches gated in rh_geffect.inc at its body, entry − 0x4C, `GC_FXNEW`) — a call-site hook, replace only (pools, counters,
 * the generator, heap rings); its subtree runs as port under it */
static long g_fxsp[2];
static void rep_fxs(hframe *f)
{
    const uint32_t *a = f->a;
    float h, i; memcpy(&h, &a[7], 4); memcpy(&i, &a[8], 4);
    g_fxsp[0]++;
    gc_push(GC_FXNEW, f->esp);
    f->r_eax = A(fx_spawn((int32_t)a[0], (const float *)(uintptr_t)a[1], (const float *)(uintptr_t)a[2], (const float *)(uintptr_t)a[3],
                          (int32_t)a[4], (int32_t)a[5], (const void *)(uintptr_t)a[6], h, i, (int32_t)a[9], (int32_t)a[10], (int32_t)a[11]));
    gc_pop();
}
/* the spawner's inner functions (geffect.c), each replaceable alone (retail's spawner calling the port) — replace only */
static void rep_fxi(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
#define P(i) ((void *)(uintptr_t)a[i])
    float x[6]; memcpy(x, a, sizeof x);
    switch (f->h - H) {
    case H_FX_PLACE: f->r_eax = A(fx_place(o, P(0), P(1), P(2))); break;
    case H_PSYS_INIT: psys_init(o, P(0), P(1), (int32_t)a[2], P(3)); break;
    case H_PSYS_RING: psys_ring(o); break;
    case H_RAND_CONE: f->r_eax = A(rand_cone(P(0), P(1), P(2), x[3], x[4])); break;
    case H_VEC_TURN: f->r_eax = A(vec_turn(P(0), P(1))); break;
    case H_BASIS_FROM: f->r_eax = A(basis_from(P(0), P(1), P(2))); break;
    case H_ROT_AXES: f->r_eax = A(rot_axes(P(0), x[1], x[2], x[3], P(4), P(5), P(6))); break;
    case H_FX_RSCALE: f->r_st0 = fx_rscale(x[0]); break;
    case H_EFFECT_NEW: f->r_eax = A(effect_new(o)); break;
    case H_PARTICLE_NEW: f->r_eax = A(particle_new(o)); break;
    case H_GOBASE_INIT: f->r_eax = A(gobase_init(o, (uint8_t)a[0], a[1])); break;
    }
#undef P
}
#include "rh_gxx2.inc"
#include "rh_gxxnew.inc"
/* GoXx creation (src/gxxnew.c): the constructor FUN_004a12e0, the subs' set-ups, the makers — call-site hooks, replace only
 * (pools, ids, live counts, the generator); contexts for the five with gates (rh_gxxnew.inc); 0x4a8460 / 0x4b1fd0 take more
 * stack arguments than an hframe keeps: read at the entry ESP */
static long g_xnh[24];
static void rep_xn(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = (const uint32_t *)(uintptr_t)(f->esp + 4);   /* the stack arguments in place */
#define P(i) ((void *)(uintptr_t)a[i])
#define I(i) ((int32_t)a[i])
    float x[22]; memcpy(x, a, sizeof x);
    const int k = (int)(f->h - &H[H_XN_NEW]);
    if (k >= 0 && k < 24) g_xnh[k]++;
    switch (f->h - H) {
    case H_XN_NEW: f->r_eax = A(xx_new(o)); break;
    case H_XN_RANDOM_MOD: f->r_eax = random_mod(a[0]); break;
    case H_XN_RAND_DIR: rand_dir_xz(P(0), P(1), x[2]); break;
    case H_XN_RAND_RING: rand_ring_xz(P(0), P(1), x[2], x[3]); break;
    case H_XN_MAT_AXIS: mat_axis_angle(P(0), P(1), x[2]); break;
    case H_XN_DRIFT: f->r_eax = A(xx_drift_setup(o, P(0))); break;
    case H_XN_ITEM: xx_item_setup(o, P(0)); f->r_eax = 0xffffffffu; break;
    case H_XN_TRAIL: f->r_eax = xx_trail_setup(o, P(0)); break;
    case H_XN_FLOOR: gc_push(GC_XN_FLOOR, f->esp); f->r_eax = xx_floor_setup(o, P(0)); gc_pop(); break;
    case H_XN_PUFF: f->r_eax = A(xx_puff_setup(o, P(0))); break;
    case H_XN_DUST: f->r_eax = A(xx_dust(a[0], I(1), a[2], I(3), I(4), I(5), P(6), x[7], x[8], x[9], x[10], I(11))); break;
    case H_XN_SPARKLE: xx_sparkle(P(0), x[1], x[2], I(3)); break;
    case H_XN_BOUNCE: f->r_eax = A(xx_bounce_burst(a[0], I(1), I(2), I(3), x[4], P(5), x[6], x[7], x[8], x[9], x[10], x[11])); break;
    case H_XN_SPLASH: f->r_eax = (f->r_eax & ~0xffu) | xx_splash(a[0], a[1], I(2), I(3), x[4], x[5], P(6), x[7]); break;
    case H_XN_BLOOD: gc_push(GC_XN_BLOOD, f->esp);
                     f->r_eax = (f->r_eax & ~0xffu) | xx_blood(a[0], a[1], I(2), I(3), x[4], x[5], P(6), x[7], I(8), I(9)); gc_pop(); break;
    case H_XN_DRIP: gc_push(GC_XN_DRIP, f->esp); f->r_eax = (f->r_eax & ~0xffu) | xx_drip(a[0], I(1), x[2], x[3], P(4)); gc_pop(); break;
    case H_XN_PRINT: gc_push(GC_XN_PRINT, f->esp); xx_footprint(I(0), a[1], x[2], P(3), x[4], I(5)); gc_pop(); break;
    case H_XN_ITEMS: xx_items(P(0), a[1], I(2), a[3], I(4), I(5), I(6), P(7), x[8], x[9], x[10], x[11], x[12], x[13], x[14], x[15], a[16], P(17)); break;
    case H_XN_PICKUPS: xx_pickups(P(0), a[1], a[2], P(3), I(4), I(5), I(6)); break;
    case H_XN_PICKUPS_RGB: xx_pickups_rgb(P(0), a[1], a[2], P(3), I(4), I(5), I(6), a[7]); break;
    case H_XN_PUFFS: xx_puffs(I(0), a[1], I(2), I(3), I(4), I(5), P(6), x[7], x[8], x[9], x[10]); break;
    case H_XN_BLOW: f->r_eax = A(xx_blow_setup(o, P(0))); break;
    case H_XN_PROJ: gc_push(GC_XN_PROJ, f->esp);
                    f->r_eax = A(xx_projectile(P(0), I(1), I(2), x[3], x[4], x[5], x[6], x[7], x[8], x[9], x[10], x[11], x[12], x[13], I(14), I(15),
                                               I(16), x[17], x[18], x[19], x[20], x[21]));
                    gc_pop(); break;
    }
#undef P
#undef I
}
#include "rh_gdamage.inc"
#include "rh_gshadow.inc"
#include "rh_gparticle.inc"
#include "rh_gplstate.inc"
#include "rh_glocus.inc"
#include "rh_gmotobj.inc"
#include "rh_gactnew.inc"
#include "rh_gplitem.inc"
#include "rh_gscrb.inc"
#include "rh_gxx3.inc"
#include "rh_gxx17.inc"
#include "rh_gmenu.inc"
#include "rh_gshop.inc"
#include "rh_gboss.inc"
#include "rh_gsave.inc"
#include "rh_gwnddemo.inc"
#include "rh_gtables.inc"
#include "rh_gcache.inc"
#include "rh_gmisc.inc"
#include "rh_gdata.inc"
#include "rh_gpools.inc"
#include "rh_gminit.inc"
#include "rh_gdtor.inc"
#include "rh_gres.inc"
#include "rh_gmisc2.inc"
#include "rh_gaudio.inc"
#include "rh_gboot.inc"
#include "rh_gdevice.inc"
#include "rh_gengine.inc"
#include "rh_gmovie.inc"
#include "rh_zinflate.inc"
#include "rh_gcpu.inc"
#include "rh_gaudmgr.inc"
#include "rh_ginifile.inc"
#include "rh_gxx21.inc"
#include "rh_gbolt.inc"
#include "rh_gfile.inc"
#include "rh_gvfs.inc"
#include "rh_gsystem.inc"
#include "rh_gpath.inc"
#include "rh_gwndproc.inc"
#include "rh_gapp.inc"
#include "rh_gsmall.inc"
#include "rh_msvccrt.inc"
#include "rh_gquit.inc"
#include "rh_dmisc.inc"                 /* draws-misc */
#include "rh_gquitdev.inc"
#include "rh_gteardown.inc"
#include "rh_gshot.inc"
#include "rh_gb7u.inc"
#include "rh_gb7s.inc"
#include "rh_gb8a.inc"
#include "rh_gb8m.inc"
#include "rh_gb8u.inc"
#include "rh_gb8s.inc"
#include "rh_gplatform.inc"
#include "rh_gscra.inc"
#include "rh_gscript_vm.inc"
#include "rh_gcredits.inc"                 /* endgame: the credits roll, record.ta2 (src/gcredits.c, src/gtarec.c) */
/* the statuses / revival / item use / game over and the popups' / dialogs' creation (gplitem.c, gpopup.c, gwnddialognew.c) as
 * hook rows for retail's own callers (the menu's item use, GoScript, the other dialogs' creators, the picks): replace only, each
 * pushing its context (rh_gplitem.inc) */
static long g_plih[16];
static void rep_pli(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    float x[4]; memcpy(x, a, sizeof x);
    const int k = (int)(f->h - &H[H_PLI_STADD]);
    if (k >= 0 && k < 16) g_plih[k]++;
    switch (f->h - H) {
    case H_PLI_STADD: gc_push(GC_STADD, f->esp); status_add((int32_t)a[0]); gc_pop(); break;
    case H_PLI_CURE: status_cure((int32_t)a[0]); break;
    case H_PLI_REVIVE: gc_push(GC_REVIVE, f->esp); f->r_eax = (f->r_eax & ~0xffu) | pl_revive(); gc_pop(); break;
    case H_PLI_ITEM: gc_push(GC_ITEM, f->esp); item_use((int32_t)a[0], (int32_t)a[1]); gc_pop(); break;
    case H_PLI_RETRY: game_retry(); break;
    case H_PLI_TITLE: game_title(); break;
    case H_PLI_BANNER: gc_push(GC_BANNER, f->esp); banner_setup(o, (const gxx_banner_spec *)(uintptr_t)a[0]); gc_pop(); break;
    case H_PLI_DNEW: f->r_eax = A(dialog_new(o)); break;
    case H_PLI_DSETUP: f->r_eax = (f->r_eax & ~0xffu) | dialog_setup(o, (const float *)(uintptr_t)a[0], (const char *)(uintptr_t)a[1], (uint8_t)a[2]); break;
    case H_PLI_DADD: dialog_add(o, (const char *)(uintptr_t)a[0], a[1]); break;
    case H_PLI_DLAYOUT: gc_push(GC_DLGLAYOUT, f->esp); dialog_layout(o); gc_pop(); break;
    case H_PLI_DINPUT: dialog_input(o, (uint8_t)a[0]); break;
    case H_PLI_RTINIT: f->r_eax = A(rt_init(o)); break;
    case H_PLI_PNEW: f->r_eax = A(popup_new(o)); break;
    case H_PLI_PSET: popup_set(o, (int32_t)a[0], (const char *)(uintptr_t)a[1], a[2], x[3]); break;
    case H_PLI_FLASH: flash_out(o); break;
    }
}
/* the player controller's subtree (src/gplstate.c) as hook rows, replace only: each pushes its context (rh_gplstate.inc) */
static long g_plsh[10];
static void rep_pls(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    float x0; memcpy(&x0, &a[0], 4);
    const int k = (int)(f->h - &H[H_PLS_STATE]);
    if (k >= 0 && k < 10) g_plsh[k]++;
    switch (f->h - H) {
    case H_PLS_STATE: gc_push(GC_PLSTATE, f->esp); pl_state(o, x0, (int32_t)a[1], (int32_t)a[2], (int32_t)a[3]); gc_pop(); break;
    case H_PLS_ATTACK: gc_push(GC_PLATK, f->esp); pl_attack(o, (int32_t)a[0]); gc_pop(); break;
    case H_PLS_STATUS: gc_push(GC_PLSTATUS, f->esp); pl_status(); gc_pop(); break;
    case H_PLS_SKIN: gc_push(GC_PLSKIN, f->esp); f->r_eax = A(pl_skin(o)); gc_pop(); break;
    case H_PLS_ASO: gc_push(GC_ASO, f->esp); f->r_eax = A(aso_get((int32_t)a[0])); gc_pop(); break;
    case H_PLS_ENV: gc_push(GC_SNDENV, f->esp); snd_env_set((const void *)(uintptr_t)a[0]); gc_pop(); break;
    case H_PLS_SWORD: f->r_eax = (uint32_t)pl_sword_pick(o, (int32_t)a[0]); break;
    case H_PLS_COMBO: pl_combo_clear(o); f->r_eax = 0; break;
    case H_PLS_FOLLOW: xx_follow_set(o, (gplayer *)(uintptr_t)a[0]); break;
    }
}
/* the combat damage chain (src/gdamage.c): the damage rolls FUN_0046ce00 / FUN_0046cfd0 / FUN_0046d1e0 and the experience
 * FUN_0046c980 (their __CIpow gates: `GC_DMG` = the running function's entry), the hurts FUN_0046e930 / FUN_0046db80
 * (`GC_PLHURT` / `GC_ACTHURT`), the boost gauge FUN_0044fea0 (`GC_BOOST`), the popups, the rumble, the particle's hit, the
 * HP — call-site hooks pushing their context, replace only (the player's state, the HUD, pools, the generator); the usercalls
 * FUN_0046cc50 / FUN_0046cb00 port-internal */
static long g_dmgh[16];
static void rep_dmgh(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
#define P(i) ((void *)(uintptr_t)a[i])
    float x[6]; memcpy(x, a, sizeof x);
    switch (f->h - H) {
    case H_DMG_ROLL: g_dmgh[0]++; gc_push(GC_DMG, f->esp); f->r_eax = (uint32_t)dmg_roll(P(0), P(1), x[2], x[3], (int32_t)a[4], (int32_t)a[5]); gc_pop(); break;
    case H_DMG_PLAYER: g_dmgh[1]++; gc_push(GC_DMG, f->esp); f->r_eax = (uint32_t)dmg_player(P(0), x[1], x[2], (int32_t)a[3]); gc_pop(); break;
    case H_DMG_ALLY: g_dmgh[2]++; gc_push(GC_DMG, f->esp); f->r_eax = (uint32_t)dmg_ally(P(0), P(1), x[2], x[3], (int32_t)a[4]); gc_pop(); break;
    case H_HURT_PLAYER: g_dmgh[3]++; gc_push(GC_PLHURT, f->esp); f->r_eax = (uint32_t)hurt_player(P(0), P(1), P(2)); gc_pop(); break;
    case H_HURT_ACTOR: g_dmgh[4]++; gc_push(GC_ACTHURT, f->esp); f->r_eax = (uint32_t)hurt_actor(P(0), P(1), P(2)); gc_pop(); break;
    case H_BOOST_ADD: g_dmgh[5]++; gc_push(GC_BOOST, f->esp); boost_add(x[0], (int32_t)(int8_t)a[1]); gc_pop(); break;
    case H_DMG_NUMBER: g_dmgh[6]++; gc_push(GC_DMG, f->esp); dmg_number((int32_t)a[0], P(1), (int32_t)a[2]); gc_pop(); break;
    case H_PAD_CUE: g_dmgh[7]++; pad_cue((int32_t)a[0]); break;
    case H_PARTICLE_HIT: g_dmgh[8]++; gc_push(GC_DMG, f->esp); f->r_eax = (uint32_t)particle_hit(o, (int32_t)a[0], P(1), P(2)); gc_pop(); break;
    case H_EXP_AWARD: g_dmgh[9]++; gc_push(GC_DMG, f->esp); f->r_st0 = exp_award(x[0], (int32_t)a[1], (int32_t)a[2]); gc_pop(); break;
    case H_HP_ADD: g_dmgh[10]++; f->r_eax = (f->r_eax & ~0xffu) | hp_add(x[0]); break;
    case H_HP_HUD: g_dmgh[11]++; hp_hud(); break;
    case H_HIT_STOP: g_dmgh[12]++; hit_stop(o, (int32_t)a[0]); break;
    }
#undef P
}
/* the attack hit test FUN_0046f0a0 (ghit.c: sub esp, 10h; 4 pushes — its sub-tests called at entry − 0x20, their entries
 * − 0x30), the player / actor tests FUN_0046ee90 / FUN_0046efb0 (sub esp, 1Ch; 3 pushes: gates at entry − 0x28, `GC_HITP`),
 * the object test FUN_0046d370 (SEH, sub esp, 54h, 4 pushes, the cookie: gates at entry − 0x74, `GC_HITO`; the critical's
 * sound at − 0xA4 and text at − 0xAC with the earlier calls' arguments still pushed; the text is a usercall, ESI = the
 * target). Entry hooks; the callers' ports call the port with its entry context. */
static long g_hts[24];   /* [20] hit starts */    /* tests (hooked) player actor object; via the test: player actor object; gates boost hurt act-hurt damage spot-boost blood cue
                          * crit-fx crit-se crit-text spark se number particle */
static uint32_t __attribute__((noinline)) gate_call_esi(uint32_t fn, uint32_t sp, uint32_t esi, const uint32_t *a, int n)
{
    RH_GATE_NOTE(fn);
    rh_scrub_gate(sp);
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    uint32_t here, old = g_hook_top, r;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    g_hook_top = (here - 512) & ~15u;
    static uint32_t s_fn, s_top, s_esi;   /* absolute operands: nothing ESP-relative once ESP moves */
    s_fn = fn; s_top = top; s_esi = esi;
    __asm__ volatile(
        "mov %%esp, %%edi\n\t"
        "mov %[v], %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%edi, %%esp"
        : "=a"(r) : [top] "m"(s_top), [fn] "m"(s_fn), [v] "m"(s_esi) : "esi", "edi", "ecx", "edx", "memory", "cc");
    g_hook_top = old;
    return r;
}
static int32_t b_ht_test(int k, int kind, int32_t (*fn)(ghit_src *, void *, int32_t), ghit_src *a, void *t, int32_t exact)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_HIT) rh_fatal("the hit test's sub-test outside 0x46f0a0");
    g_hts[k]++;
    gc_push(kind, g_gc_esp[g_gc_n - 1] - 0x30);
    const int32_t res = fn(a, t, exact);
    gc_pop();
    return res;
}
static int32_t b_ht_player(ghit_src *a, gplayer *t, int32_t exact) { return b_ht_test(3, GC_HITP, (int32_t (*)(ghit_src *, void *, int32_t))hit_player, a, t, exact); }
static int32_t b_ht_actor(ghit_src *a, gplayer *t, int32_t exact) { return b_ht_test(4, GC_HITP, (int32_t (*)(ghit_src *, void *, int32_t))hit_actor, a, t, exact); }
static int32_t b_ht_object(ghit_src *a, ghit_tgt *t, int32_t exact) { return b_ht_test(5, GC_HITO, (int32_t (*)(ghit_src *, void *, int32_t))hit_object, a, t, exact); }
static uint32_t gate_sp_ht(int k, int kind, uint32_t below)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: a hit-test call site outside its function (%d)", k);
    g_hts[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
/* the damage chain's ports (gdamage.c) at the entry a retail call would have: the gate's sp − 4 × arguments − 4 */
static void b_ht_boost(int k, int kind, uint32_t below, float v, int32_t s) { gc_push(GC_BOOST, gate_sp_ht(k, kind, below) - 12u); boost_add(v, s); gc_pop(); }
static void b_ht_pl_boost(float v, int32_t s) { b_ht_boost(6, GC_HITP, 0x28, v, s); }
static void b_ht_spot_boost(float v, int32_t s) { b_ht_boost(10, GC_HITO, 0x74, v, s); }
static int32_t b_ht_hurt(int k, uint32_t fn, ghit_src *a, gplayer *t, gcoll_hit *h)
{
    const int pl = fn == 0x46e930u;
    gc_push(pl ? GC_PLHURT : GC_ACTHURT, gate_sp_ht(k, GC_HITP, 0x28) - 16u);
    const int32_t r = pl ? hurt_player(a, t, h) : hurt_actor(a, t, h);
    gc_pop();
    return r;
}
static int32_t b_ht_pl_hurt(ghit_src *a, gplayer *t, gcoll_hit *h) { return b_ht_hurt(7, 0x46e930u, a, t, h); }
static int32_t b_ht_act_hurt(ghit_src *a, gplayer *t, gcoll_hit *h) { return b_ht_hurt(8, 0x46db80u, a, t, h); }
static int32_t b_ht_damage(ghit_src *a, ghit_tgt *t, float add, float mn, int32_t el, int32_t crit)
{
    gc_push(GC_DMG, gate_sp_ht(9, GC_HITO, 0x74) - 0x1cu);
    const int32_t r = dmg_roll(a, t, add, mn, el, crit);
    gc_pop();
    return r;
}
static uint8_t b_ht_blood(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8, int32_t a9, int32_t a10)
{   /* the port, its context at the entry a retail call would have (10 arguments) */
    gc_push(GC_XN_BLOOD, gate_sp_ht(11, GC_HITO, 0x74) - 0x2cu);
    const uint8_t r = xx_blood(kind, rgb, a3, a4, a5, a6, at, a8, a9, a10);
    gc_pop();
    return r;
}
static int32_t b_ht_cue(int32_t k) { g_hts[12]++; pad_cue(k); return 0; }   /* no gates (EAX unread) */
static void *b_ht_fx(int k, int32_t id, const float *at, const float *a3, const float *a4, int32_t a5, int32_t a6, const void *a7, float a8, float a9,
                     int32_t a10, int32_t a11, int32_t a12)
{
    uint32_t w[12] = { (uint32_t)id, A(at), A(a3), A(a4), (uint32_t)a5, (uint32_t)a6, A(a7), 0, 0, (uint32_t)a10, (uint32_t)a11, (uint32_t)a12 };
    memcpy(&w[7], &a8, 4); memcpy(&w[8], &a9, 4);
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_ht(k, GC_HITO, 0x74), w);
}
static void *b_ht_crit_fx(int32_t id, const float *at, const float *a3, const float *a4, int32_t a5, int32_t a6, const void *a7, float a8, float a9,
                          int32_t a10, int32_t a11, int32_t a12) { return b_ht_fx(13, id, at, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12); }
static void *b_ht_spark(int32_t id, const float *at, const float *a3, const float *a4, int32_t a5, int32_t a6, const void *a7, float a8, float a9,
                        int32_t a10, int32_t a11, int32_t a12) { return b_ht_fx(16, id, at, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12); }
static void b_ht_crit_text(ghit_tgt *t, const char *s, int32_t rgb) { gc_push(GC_DMG, gate_sp_ht(15, GC_HITO, 0xac) - 12u); dmg_text(t, s, rgb); gc_pop(); }
static void b_ht_number(int32_t v, const float *at, int32_t a3) { gc_push(GC_DMG, gate_sp_ht(18, GC_HITO, 0x74) - 16u); dmg_number(v, at, a3); gc_pop(); }
static int32_t b_ht_particle(ghit_tgt *t, int32_t a, int32_t b, const float *at)
{
    gc_push(GC_DMG, gate_sp_ht(19, GC_HITO, 0x74) - 16u);
    const int32_t r = particle_hit(t, a, (const void *)(uintptr_t)b, at);
    gc_pop();
    return r;
}
static void rep_hit(hframe *f)
{
    switch (f->h - H) {
    case H_HIT: {
        float r; memcpy(&r, &f->a[3], 4);
        g_hts[0]++; gc_push(GC_HIT, f->esp);
        f->r_eax = (uint32_t)hit_test((int32_t)f->a[0], (void *)(uintptr_t)f->a[1], (const float *)(uintptr_t)f->a[2], r);
        gc_pop(); break;
    }
    case H_HIT_PLAYER: g_hts[1]++; gc_push(GC_HITP, f->esp); f->r_eax = (uint32_t)hit_player((ghit_src *)(uintptr_t)f->a[0], (gplayer *)(uintptr_t)f->a[1], (int32_t)f->a[2]); gc_pop(); break;
    case H_HIT_ACTOR: g_hts[1]++; gc_push(GC_HITP, f->esp); f->r_eax = (uint32_t)hit_actor((ghit_src *)(uintptr_t)f->a[0], (gplayer *)(uintptr_t)f->a[1], (int32_t)f->a[2]); gc_pop(); break;
    case H_HIT_START: {
        float b, c, r; memcpy(&b, &f->a[3], 4); memcpy(&c, &f->a[4], 4); memcpy(&r, &f->a[5], 4);
        g_hts[20]++;
        hit_start((void *)(uintptr_t)f->ecx, (int32_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2], b, c, r, (int32_t)f->a[6], (int32_t)f->a[7],
                  (int32_t)f->a[8], (int32_t)f->a[9]);
        break;
    }
    case H_HIT_OBJECT: g_hts[2]++; gc_push(GC_HITO, f->esp); f->r_eax = (uint32_t)hit_object((ghit_src *)(uintptr_t)f->a[0], (ghit_tgt *)(uintptr_t)f->a[1], (int32_t)f->a[2]); gc_pop(); break;
    case H_ANG_WRAP: { float x; memcpy(&x, &f->a[0], 4); f->r_st0 = ang_wrap(x); break; }
    case H_ANG_DELTA: { float a, b; memcpy(&a, &f->a[0], 4); memcpy(&b, &f->a[1], 4); f->r_st0 = ang_delta(a, b); break; }
    case H_ANG_TURN: { float r, a, b; memcpy(&r, &f->a[0], 4); memcpy(&a, &f->a[1], 4); memcpy(&b, &f->a[2], 4); f->r_st0 = ang_turn(r, a, b); break; }
    case H_ANG_NORM: { float x; memcpy(&x, &f->a[0], 4); f->r_st0 = ang_norm(x); break; }
    }
}
static long g_angs[4];
static void pre_hstart(hframe *f) { if ((f->buf = malloc(3 * sizeof(ghit_src)))) { f->n = sizeof(ghit_src); memcpy(f->buf, (void *)(uintptr_t)f->ecx, f->n); } }
static void post_hstart(hframe *f)   /* the attacker's first 0x164 bytes */
{
    uint8_t *p = (uint8_t *)(uintptr_t)f->ecx;
    const size_t n = sizeof(ghit_src);
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + n, *port = ret + n;
    memcpy(ret, p, n); memcpy(p, pre, n);
    rep_hit(f);
    memcpy(port, p, n); memcpy(p, ret, n);
    f->h->compared++;
    if (memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%08x +%x: retail %02x port %02x", A(p), (unsigned)i, ret[i], port[i]);
    }
}
static void post_ang(hframe *f)
{
    const double st0 = f->r_st0;
    rep_hit(f);
    const double p = f->r_st0;
    f->r_st0 = st0;
    f->h->compared++;
    g_angs[f->h - &H[H_ANG_WRAP]]++;
    if (memcmp(&st0, &p, 8)) diverged(f->h, "(%08x %08x %08x): retail %.9g port %.9g", f->a[0], f->a[1], f->a[2], st0, p);
}
/* each template state's bytes = its form's reference state's but for its rel32 call / jmp targets (the AI's = its table
 * entry's): what makes one port function with fixed call offsets stand for 63 retail ones */
static void check_actor_shells(void)
{
    static const uint16_t len[AS_FORMS] = { 243, 236, 258, 258, 250, 278, 409, 395, 300, 703, 275 };
    uint32_t ref[AS_FORMS] = { 0 };
    for (int k = 0; k < AS_N; k++) if (!ref[g_actor_shells[k].kind]) ref[g_actor_shells[k].kind] = g_actor_shells[k].va;
    for (int k = 0; k < AS_N; k++) {
        const gactor_shell *sh = &g_actor_shells[k];
        const uint32_t r = ref[sh->kind];
        const uint8_t *p = (const uint8_t *)(uintptr_t)sh->va, *q = (const uint8_t *)(uintptr_t)r;
        const uint16_t *site = g_actor_sites[sh->kind];
        if (G32(0x567848u + 4u * sh->state) != sh->va) rh_fatal("actor shells: state %u is %08x, not %08x", sh->state, G32(0x567848u + 4u * sh->state), sh->va);
        int si = 0;
        for (uint32_t i = 0; i < len[sh->kind]; i++) {
            if (si < 16 && site[si] && i == site[si]) {
                si++;
                if (p[i] != q[i] || (p[i] != 0xE8 && p[i] != 0xE9)) rh_fatal("actor shells: %08x+%x is no call / jmp", sh->va, i);
                const uint32_t tp = sh->va + i + 5 + G32(sh->va + i + 1), tq = r + i + 5 + G32(r + i + 1);
                const int is_ai = i == g_actor_ai_site[sh->kind];
                if (is_ai ? tp != sh->ai : tp != tq) rh_fatal("actor shells: %08x+%x reaches %08x (expected %08x)", sh->va, i, tp, is_ai ? sh->ai : tq);
                i += 4;
                continue;
            }
            if (p[i] != q[i]) rh_fatal("actor shells: %08x+%x differs from %08x", sh->va, i, r);
        }
        if (si < 16 && site[si]) rh_fatal("actor shells: %08x: sites past its end", sh->va);
    }
    rh_log("actor shells: %d template states checked\n", AS_N);
}
#define XX_LIGHTS 0x5e61f8u
static long g_xxs[3];    /* depth tests in / out; light sets */
static void pre_xx(hframe *f)
{
    if (f->h == &H[H_RS_LIGHT_SET] && (f->buf = malloc(3 * 0xa0))) { f->n = 0xa0; memcpy(f->buf, (void *)(uintptr_t)XX_LIGHTS, 0xa0); }
}
static void post_xx(hframe *f)
{
    f->h->compared++;
    if (f->h == &H[H_RV_DEPTH]) {
        const uint32_t eax = f->r_eax;
        rep_xx(f);
        const uint32_t peax = f->r_eax;
        f->r_eax = eax;
        g_xxs[(eax & 0xff) ? 0 : 1]++;
        if ((uint8_t)eax != (uint8_t)peax) diverged(f->h, "depth (%08x): retail %u port %u", f->a[0], eax & 0xff, peax & 0xff);
        return;
    }
    if (!f->buf) { f->h->skipped++; f->h->compared--; return; }
    uint8_t *p = (uint8_t *)(uintptr_t)XX_LIGHTS, *pre = f->buf, *ret = pre + 0xa0, *port = ret + 0xa0;
    memcpy(ret, p, 0xa0);
    memcpy(p, pre, 0xa0);
    rep_xx(f);
    memcpy(port, p, 0xa0);
    memcpy(p, ret, 0xa0);
    g_xxs[2]++;
    if (memcmp(port, ret, 0xa0)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "light %u: 0x%08x: retail %02x port %02x", f->a[0], XX_LIGHTS + (unsigned)i, ret[i], port[i]);
    }
}
static void bind_port(void)
{
    r_tgt = iat_lookup("timeGetTime"); r_qpc = iat_lookup("QueryPerformanceCounter"); r_qpf = iat_lookup("QueryPerformanceFrequency");
    g_sys.timeGetTime = b_tgt; g_sys.QueryPerformanceCounter = b_qpc; g_sys.QueryPerformanceFrequency = b_qpf;
    g_sys.new_arr = b_new_arr; g_sys.delete_arr = b_delete_arr;
    g_nnk = (nnk_vfs **)(uintptr_t)0x5db118u;
    g_nnk_read_since_yield = (uint32_t *)(uintptr_t)0x5db110u;
    g_pacer_cfg = (pacer_cfg *)(uintptr_t)0x56a030u;
    g_pacer = (pacer_state *)(uintptr_t)0x5e64d0u;
    g_pacer_on_lag = (void (*)(void))(uintptr_t)0x4d3bf0u;
    g_crandom = (crandom *)(uintptr_t)0x5e6520u;
    g_drawlayers = (drawlayer *)(uintptr_t)0x5e27b8u;
    g_rs = (rstate *)(uintptr_t)0x5d9568u;
    g_rd = (rdevice *)(uintptr_t)0x5da308u;
    g_vbufs = (d3dvbuf *)(uintptr_t)0x569e98u;
    g_ibufs = (d3dibuf *)(uintptr_t)0x5e289cu;
    g_vsrc = (rs_vsrc *)(uintptr_t)0x56a190u;
    g_vs_prefix = (const char *)(uintptr_t)0x5da520u;
    g_view = (rview *)(uintptr_t)0x5da630u;
    g_rview = (rview_refs){ (const float *)(uintptr_t)0x569a88u, (const int32_t *)(uintptr_t)0x579978u, (const float *)(uintptr_t)0x57996cu };
    g_scene = (rscene *)(uintptr_t)0x5e6298u;
    g_rspecial = (rspecial *)(uintptr_t)0x5e2780u;
    g_rbatch = (rbatch *)(uintptr_t)0x5dd77cu;
    g_rquads = (rquads *)(uintptr_t)0x5e2930u;
    g_rflush_calls.draw_cb = b_draw_cb;
    g_rflush_calls.draw_cb2 = b_draw_cb2;
    g_rflush_calls.resolve = b_resolve;
    g_title = (rtitle_refs){ (rtitle_fx *)(uintptr_t)0x577d00u, (IDirect3DBaseTexture9 **)(uintptr_t)0x5780ccu, (const uint32_t *)(uintptr_t)0x5777acu,
                             (const uint32_t *)(uintptr_t)0x577794u, (rtlvert1 *)(uintptr_t)0x5b8f08u, (uint32_t *)(uintptr_t)0x5b8f78u, b_title_extra };
    g_rmatfx = (rmatfx *)(uintptr_t)0x5dd770u;
    g_glow = (float *)(uintptr_t)0x569918u;
    g_dp3bump = (uint8_t *)(uintptr_t)0x5676adu;
    g_imgtex = (IDirect3DBaseTexture9 **)(uintptr_t)0x578060u;
    g_models = (rmesh_ctx **)(uintptr_t)0x577d34u;
    g_items52 = (ritem52 *)(uintptr_t)0x57ca08u;
    g_dialog_cue_tmpl = (rtlvert *)(uintptr_t)0x5687d0u;
    g_gobj = (gobj_refs){ (gpool *)(uintptr_t)0x559d38u, (uint8_t **)(uintptr_t)0x578bf0u, (int32_t *)(uintptr_t)0x579bfcu, b_destroy };
    g_map_z = (int32_t *)(uintptr_t)0x579944u;
    g_vsc = (rvsc *)(uintptr_t)0x56a090u;
    g_morph_c3 = (float *)(uintptr_t)0x5697d8u;
    g_rscreen = (rscreen *)(uintptr_t)0x569fd8u;
    g_rscreen_on = (uint8_t *)(uintptr_t)0x5e2898u;
    g_rtext_channel = (rtext *)(uintptr_t)0x573468u;
    g_rt_tabs = (rtext_tabs *)(uintptr_t)0x5e6aa0u;
    g_rglyphs = (rglyphs *)(uintptr_t)0x5e6b2cu;
    g_rt_alpha_key = (int32_t *)(uintptr_t)0x56a084u;
    g_rm_grid20 = (rm_slot40 *)(uintptr_t)0x558738u;
    g_rm_grid9 = (rm_slot36 *)(uintptr_t)0x558c08u;
    g_rm_grid8 = (rm_slot36 *)(uintptr_t)0x558d50u;
    g_rm_grid15 = (rm_slot40 *)(uintptr_t)0x558e70u;
    g_rf_sys_tex = (IDirect3DBaseTexture9 **)(uintptr_t)0x578074u;
    g_str_substs = (str_substs *)(uintptr_t)0x5a0890u;
    g_rm_text = (rtext *)(uintptr_t)0x57db48u;
    g_rm_cgrid12 = (rm_cslot *)(uintptr_t)0x558a58u;
    g_rm_cgrid32 = (rm_cslot *)(uintptr_t)0x5590c8u;
    g_rm_cgrid24 = (rm_cslot *)(uintptr_t)0x559548u;
    g_rm_active_id = (int32_t *)(uintptr_t)0x579a24u;
    g_rm_flags = (uint8_t *)(uintptr_t)0x57a16cu;
    g_rm_flag_group = (const int32_t *)(uintptr_t)0x558474u;
    g_rm_saves = (rm_saveinfo *)(uintptr_t)0x572e48u;
    g_ps = (pstate *)(uintptr_t)0x5799d0u;
    g_rm_menu = (uint8_t *)(uintptr_t)0x5a1db0u;
    g_hud = (rhud_refs){ (int32_t *)(uintptr_t)0x559ff0u, (int32_t *)(uintptr_t)0x55a014u, (uint32_t *)(uintptr_t)0x578a78u,
                         (IDirect3DBaseTexture9 **)(uintptr_t)0x57812cu, (IDirect3DBaseTexture9 **)(uintptr_t)0x578940u,
                         (int32_t *)(uintptr_t)0x579cf0u, (int32_t *)(uintptr_t)0x579d1cu, (uint8_t *)(uintptr_t)0x578c12u,
                         (uint32_t *)(uintptr_t)0x577cfcu, (uint32_t *)(uintptr_t)0x577cf8u, (int32_t *)(uintptr_t)0x579cf8u,
                         (const uint32_t *)(uintptr_t)0x577a50u, (rbmfont *)(uintptr_t)0x57cba8u,
                         (IDirect3DBaseTexture9 **)(uintptr_t)0x578124u, (IDirect3DBaseTexture9 **)(uintptr_t)0x578128u,
                         (rhud *)(uintptr_t)0x567700u, (rhud_dyn *)(uintptr_t)0x567628u, (const int32_t *)(uintptr_t)0x57a0d8u,
                         (int32_t *)(uintptr_t)0x57a128u, (int32_t *)(uintptr_t)0x57a12cu, (float *)(uintptr_t)0x57a138u,
                         (const float *)(uintptr_t)0x57a11cu, (const uint8_t *)(uintptr_t)0x578c10u, (gplayer *const *)(uintptr_t)0x578a80u };
    g_ps_items = (pitem *)(uintptr_t)0x57dc08u;
    g_ps_catastrophe = (int32_t *)(uintptr_t)0x57a014u;
    g_rm_font = (rbmfont *)(uintptr_t)0x57d378u;
    g_rs_channel_fonts = (HFONT *)(uintptr_t)0x577790u;
    g_sh = (uint8_t *)(uintptr_t)0x5b5310u;
    g_credits_on = (int32_t *)(uintptr_t)0x56ef18u;
    g_credits = (rchannel *)(uintptr_t)0x56ef20u;
    g_rs_sprite_tex = (IDirect3DBaseTexture9 **)(uintptr_t)0x573388u;
    g_sh_swords = (sh_sword *)(uintptr_t)0x558280u;
    g_sh_held12 = (const int32_t *)(uintptr_t)0x559960u;
    g_sh_held4 = (const int32_t *)(uintptr_t)0x559b10u;
    g_sh_results = (const char *const *)(uintptr_t)0x52d568u;
    g_ani = (ani_refs){ (ani_file *)(uintptr_t)0x57a1d8u, (const uint8_t *)(uintptr_t)0x5da362u, (const uint8_t *)(uintptr_t)0x5da31bu, b_ani_load };
    g_dialog_count = (uint32_t *)(uintptr_t)0x559fccu;
    g_rd_fogvs = (float *)(uintptr_t)0x5697b8u;
    g_gframe = (gframe_refs){ (uint32_t *)(uintptr_t)0x578bf4u, (uint32_t *)(uintptr_t)0x57a184u, (uint32_t *)(uintptr_t)0x578c08u,
                              (uint8_t *)(uintptr_t)0x5db114u, (uint8_t *)(uintptr_t)0x56eed0u, (uint8_t *)(uintptr_t)0x56eed1u,
                              b_objs_reset, b_gload, (ginput *)(uintptr_t)0x5db228u, (const int32_t *)(uintptr_t)0x5db224u,
                              (rflash *)(uintptr_t)0x579628u, b_game_update };
    g_gfade = (gfade_refs){ (uint32_t *)(uintptr_t)0x573590u, (const uint8_t *)(uintptr_t)0x578c00u, (const uint8_t *)(uintptr_t)0x579980u,
                            (const float *)(uintptr_t)0x579a6cu, (const uint8_t *)(uintptr_t)0x577d05u, (const uint8_t *)(uintptr_t)0x577d04u,
                            (uint8_t *)(uintptr_t)0x5798ccu, (void (*)(drawrec *, uint32_t))(uintptr_t)0x442af0u,
                            (void (*)(drawrec *, uint32_t))(uintptr_t)0x4429d0u };
    g_gfade_calls = (gfade_calls){ b_map_change };
    g_glantern = (glantern_refs){ (gplayer *const *)(uintptr_t)0x578a80u, (IDirect3DBaseTexture9 *const *)(uintptr_t)0x5780ccu,
                                  (const float *)(uintptr_t)0x579998u, (const uint8_t *)(uintptr_t)0x5da36au, (const uint32_t *)(uintptr_t)0x579a0cu };
    g_gupdate = (gupdate_refs){ (uint8_t *)(uintptr_t)0x577d07u, (uint8_t *)(uintptr_t)0x577d06u, (uint8_t *)(uintptr_t)0x578c00u,
                                (uint8_t *)(uintptr_t)0x577d02u, (const uint8_t *)(uintptr_t)0x5799b8u, (int32_t *)(uintptr_t)0x579d0cu,
                                (int32_t *)(uintptr_t)0x579cf0u, (const int32_t *)(uintptr_t)0x579cf4u, (const float *)(uintptr_t)0x579a6cu,
                                (uint32_t *)(uintptr_t)0x577cfcu, (uint32_t *)(uintptr_t)0x577cf8u, (float *)(uintptr_t)0x579950u,
                                (float *)(uintptr_t)0x579954u, (float *)(uintptr_t)0x579948u, (float *)(uintptr_t)0x57994cu,
                                (float *)(uintptr_t)0x578a74u, (uint32_t *)(uintptr_t)0x578a78u, (const float *)(uintptr_t)0x57a10cu,
                                (const int32_t *)(uintptr_t)0x579cd0u, (const uint8_t *)(uintptr_t)0x577d04u, (const uint8_t *)(uintptr_t)0x5da36au,
                                (const uint8_t *)(uintptr_t)0x5da369u, (const uint32_t *)(uintptr_t)0x579a0cu, (uint32_t *)(uintptr_t)0x578054u,
                                (const uint8_t *)(uintptr_t)0x5676aeu, (void *)(uintptr_t)0x578c18u,
                                (void (*)(drawrec *, uint32_t))(uintptr_t)0x437f50u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x437d30u,
                                (void (*)(drawrec *, uint32_t))(uintptr_t)0x437440u };
    g_gupdate_calls = (gupdate_calls){ b_ta_start, b_vupdate };
    g_rs_overlay_vp = (const D3DVIEWPORT9 *)(uintptr_t)0x569e68u;
    g_ripples_cb = (void (*)(drawrec *, uint32_t))(uintptr_t)0x43bd80u;
    g_identity = (const float *)(uintptr_t)0x569ae0u;
    g_rplights = (rplight *)(uintptr_t)0x5e6218u;
    g_rplights_vs = (rplights_vs *)(uintptr_t)0x5e6418u;
    g_vs_c0 = (const float *)(uintptr_t)0x5697a8u;
    g_gpump = (gpump_refs){ (uint32_t *)(uintptr_t)0x56ee98u, (float *)(uintptr_t)0x578c04u, (const int32_t *)(uintptr_t)0x559fa8u,
                            (const uint8_t *)(uintptr_t)0x56eeacu, (const uint8_t *)(uintptr_t)0x56eeaeu, (const uint8_t *)(uintptr_t)0x56eeadu,
                            (const uint8_t *)(uintptr_t)0x557840u, (void (**)(void))(uintptr_t)0x56ec5cu, (void *(**)(void))(uintptr_t)0x56ec38u };
    g_gpump_calls = (gpump_calls){ b_pf_device_reset, b_pf_frame_pre, b_pf_lag, b_pf_input_poll, b_pf_pause_open, b_pf_step, b_pf_flush,
                                   b_pf_sweep, b_pf_credits_update, b_pf_credits_draw };
    g_gload = (gload_refs){ (uint8_t *)(uintptr_t)0x579818u, (uint8_t *)(uintptr_t)0x578cb8u, (gvisit *)(uintptr_t)0x5798ccu,
                            (int32_t *)(uintptr_t)0x579cfcu, (float *)(uintptr_t)0x57a0e8u, (float *)(uintptr_t)0x57a0f4u,
                            (float *)(uintptr_t)0x57a144u, (int32_t *)(uintptr_t)0x579cf0u, (uint8_t *)(uintptr_t)0x577cf5u,
                            (uint32_t *)(uintptr_t)0x577cfcu, (uint32_t *)(uintptr_t)0x577cf8u, (const uint8_t *)(uintptr_t)0x577d04u,
                            (uint8_t *)(uintptr_t)0x577cf4u, (uint8_t *)(uintptr_t)0x5a1d40u, (char *)(uintptr_t)0x5a1d50u,
                            (const uint32_t *)(uintptr_t)0x5780f8u, (gcams *)(uintptr_t)0x579708u, (gfog *)(uintptr_t)0x5797b8u,
                            (gentries *)(uintptr_t)0x57980cu, (aso_file *)(uintptr_t)0x57bfb8u, (gplayer **)(uintptr_t)0x578a80u };
    g_gload_calls = (gload_calls){ b_fade_load, b_fade, b_tex_sweep };
    g_ps_update = (ps_update_refs){ (const pcurve *)(uintptr_t)0x578aa0u, (int32_t *)(uintptr_t)0x579cc4u, (int32_t *)(uintptr_t)0x57a020u,
                                    (float *)(uintptr_t)0x57a11cu, (gplayer *const *)(uintptr_t)0x578a80u };
    g_gpause_calls = (gpause_calls){ b_menu_new, b_menu_open };
    g_gwnddialog = (gwnddialog_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                                      (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u, (const int32_t *)(uintptr_t)0x578c24u,
                                      (const int32_t *)(uintptr_t)0x578c28u, (char *)(uintptr_t)0x5a1d50u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x49a9f0u };
    g_gwnddialog_calls = (gwnddialog_calls){ gs_play, b_dlg_pick, gs_play, b_dlg_pick_cancel, gs_play };
    g_gwndzzz = (gwndzzz_refs){ (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u, (const int32_t *)(uintptr_t)0x5db224u,
                                (const ginput *)(uintptr_t)0x5db228u, (const int32_t *)(uintptr_t)0x578c24u, (gleaderboard *const *)(uintptr_t)0x5b955cu,
                                (int8_t *)(uintptr_t)0x578c12u, (uint8_t *)(uintptr_t)0x577cf7u, (const char *const *)(uintptr_t)0x533d48u,
                                (const char *)(uintptr_t)0x534038u, (ta_record *)(uintptr_t)0x577a50u, (ta_record *)(uintptr_t)0x5777c8u,
                                (void (*)(drawrec *, uint32_t))(uintptr_t)0x49f0b0u };
    g_gwndzzz_calls = (gwndzzz_calls){ gs_play, b_tz_friends, b_tz_overlay, gs_play, gs_play, gs_play, gs_play, b_tz_find, gs_play,
                                       b_tz_find, gs_play, b_tz_demo_map, b_tz_begin, gs_play, gs_play, gs_play };
    g_gta = (gta_refs){ (const uint8_t *)(uintptr_t)0x577d05u, (const int32_t *)(uintptr_t)0x579c48u, (uint8_t *)(uintptr_t)0x577cf5u,
                        (int32_t *)(uintptr_t)0x579cf8u, (float *)(uintptr_t)0x57a0c8u, (float *)(uintptr_t)0x579a7cu, (float *)(uintptr_t)0x579abcu,
                        (float *)(uintptr_t)0x57a11cu, (int32_t *)(uintptr_t)0x579a94u, (int32_t *)(uintptr_t)0x579a90u,
                        (const char *const *)(uintptr_t)0x533d4cu, (rflash *)(uintptr_t)0x579628u, (const int32_t *)(uintptr_t)0x577cdcu,
                        (const int32_t *)(uintptr_t)0x57a014u, (const uint32_t *)(uintptr_t)0x577cf8u, (const int32_t *)(uintptr_t)0x579c2cu };
    g_title_extra = (rtitle_extra_refs){ (rtlvert1 *)(uintptr_t)0x5b8e90u, (uint32_t *)(uintptr_t)0x5b8f00u, (const uint8_t *)(uintptr_t)0x578c0fu,
                                         (const uint8_t *)(uintptr_t)0x577cf6u, (const int32_t *)(uintptr_t)0x57a014u,
                                         (IDirect3DBaseTexture9 *const *)(uintptr_t)0x57894cu };
    g_title_extra_calls = (rtitle_extra_calls){ b_tx_lb_request, b_tx_persona };
    g_gtpick = (gtpick_refs){ (const int32_t *)(uintptr_t)0x57a014u, 0x499200u, 0x499250u, 0x499410u };
    g_gtpick_calls = (gtpick_calls){ b_tp_layout };
    g_mp = (mp_refs){ (const rm_tab *)(uintptr_t)0x5598e8u, (const int32_t *)(uintptr_t)0x578c28u, (const int32_t *)(uintptr_t)0x578c24u,
                      (void *)(uintptr_t)0x578c18u, (uint8_t *)(uintptr_t)0x577d03u, (const int32_t (*)[2])(uintptr_t)0x52ead0u,
                      (const char *const *)(uintptr_t)0x52e78cu, (const char *const *)(uintptr_t)0x52e7a8u };
    gmenu_bind();
    gshop_bind();
    gboss_bind();
    gsave_bind();
    gwnddemo_bind();
    gtables_bind();
    gcache_bind();
    gmisc_bind();
    gdata_bind();
    gpools_bind();
    gminit_bind();
    gminit2_bind();
    gdtor_bind();
    gres_bind();
    gmisc2_bind();
    gaudio_bind();
    gboot_bind();
    gdevice_bind();
    gengine_bind();
    gmovie_bind();
    zinflate_bind();
    gcpu_bind();
    gaudmgr_bind();
    ginifile_bind();
    gxx21_bind();
    gbolt_bind();
    gfile_bind();
    gvfs_bind();
    gsystem_bind();
    gpath_bind();
    gwndproc_bind();
    gapp_bind();
    gapp_init_bind();
    gsmall_bind();
    gplatform_bind();
    g_mg = (mg_refs){ (const int32_t *)(uintptr_t)0x578c28u, (IDirect3DBaseTexture9 *const *)(uintptr_t)0x578940u };
    g_gwndzzz_class = (gwndzzz_class_refs){ (uint32_t *)(uintptr_t)0x5b8e88u, (const gobj_vt *)(uintptr_t)0x533e30u, (const uint8_t *)(uintptr_t)0x577cf6u };
    g_gta_calls = (gta_calls){ b_ta_rec_stage, b_ta_rec_run, b_ta_map_find, b_ta_map_go, b_ta_save_cata, b_ta_save, b_ta_lb_upload, b_ta_lb_upload };
    g_gxx = (gxx_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                        (gplayer *const *)(uintptr_t)0x578a80u, (uint8_t *)(uintptr_t)0x579984u, (uint32_t *)(uintptr_t)0x579988u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a47c0u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x4b7780u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x4b7b10u, (int32_t *)(uintptr_t)0x579ce8u, (uint32_t *)(uintptr_t)0x5b903cu,
                        (float *)(uintptr_t)0x5b9030u, (const float *)(uintptr_t)0x537380u, (const float *)(uintptr_t)0x537390u,
                        (const uint32_t *)(uintptr_t)0x5b8fa8u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a5410u,
                        (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a5960u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a5f50u,
                        (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu, (const int32_t *)(uintptr_t)0x5db224u,
                        (const struct ginput *)(uintptr_t)0x5db228u };
    g_gxx_calls = (gxx_calls){ b_xx_hit_spin, b_xx_hit_attack, gs_play, b_xs_fx1, b_xs_44e990, hp_add, hp_hud, b_xs_stats,
                               gs_play, b_xs_fx2, fx_attach_v };
    g_gactor = (gactor_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x577d06u, (const uint8_t *)(uintptr_t)0x578c01u,
                              (const uint8_t *)(uintptr_t)0x578c00u, (gplayer *const *)(uintptr_t)0x578a80u, (gplayer *const *)(uintptr_t)0x578a7cu,
                              (const int32_t *)(uintptr_t)0x579bf8u, (const int32_t *)(uintptr_t)0x579bf4u, (const int32_t *)(uintptr_t)0x579c10u,
                              (const float *)(uintptr_t)0x537390u, (uint32_t *)(uintptr_t)0x5a09dcu, (float *)(uintptr_t)0x5a09d0u,
                              (const int32_t *)(uintptr_t)0x579ce4u, (const float *)(uintptr_t)0x5799bcu,
                              (uint32_t *)(uintptr_t)0x5a0ab0u, (float *)(uintptr_t)0x5a0aa0u,   /* AS_LIGHT's function static */
                              (struct rhud *)(uintptr_t)0x567788u, (const int32_t *)(uintptr_t)0x579c5cu,
                              (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu,
                              (const int32_t *)(uintptr_t)0x579d14u };   /* state 73's */
    g_gactor_calls = (gactor_calls){ b_as_dying, b_as_sub870, b_as_cone, b_as_ai, b_as_454f10, b_as_453b60, b_as_idle, b_as_move_p, b_as_push_p,
                                     b_as_hit, b_as_tick_p, b_as_draw_p, b_as_state1, b_as_dying1, b_as_player1, b_as_dying0, b_as_alive0,
                                     b_as_land, b_as_effect, b_as_env, b_as_light };
    g_gactmove = (gactmove_refs){ (const uint8_t *)(uintptr_t)0x578c01u, (const float *)(uintptr_t)0x5677ccu, (const int32_t *)(uintptr_t)0x5a1d38u,
                                  (const int32_t *)(uintptr_t)0x5a1d3cu };
    g_gactmove_calls = (gactmove_calls){ b_am_tri,
                                         b_am_mot_fall_start, b_am_mot_land2_run, b_am_mot_land_start };
    g_gactpush = (gactpush_refs){ (const int32_t *)(uintptr_t)0x579c10u, (gplayer *const *)(uintptr_t)0x578a80u, (const float *)(uintptr_t)0x5377d0u };
    g_gactdraw = (gactdraw_refs){ (gplayer *const *)(uintptr_t)0x578a7cu, (gplayer *const *)(uintptr_t)0x578a80u, (float *)(uintptr_t)0x578c18u,
                                  (const int32_t *)(uintptr_t)0x579c10u, (const int32_t *)(uintptr_t)0x579bf4u, (const float *)(uintptr_t)0x531258u,
                                  (void (*)(drawrec *, uint32_t))(uintptr_t)0x452b00u };
    g_gactdraw_calls = (gactdraw_calls){ b_ad_shadow_p };   /* rh_gshadow.inc */
    g_gact_tick = (gact_tick_refs){ (const uint8_t *)(uintptr_t)0x578c01u, (gplayer *const *)(uintptr_t)0x578a80u, (const float *)(uintptr_t)0x5677d8u,
                                    (const float *)(uintptr_t)0x579628u, (const int32_t *)(uintptr_t)0x579d1cu, (const int32_t *)(uintptr_t)0x579cd0u,
                                    (const int32_t *)(uintptr_t)0x579930u, (const uint8_t *)(uintptr_t)0x579984u, (uint32_t *)(uintptr_t)0x579988u,
                                    (const gstep_se *)(uintptr_t)0x55a260u, (const int32_t *)(uintptr_t)0x579c08u };
    g_gactpl = (gactpl_refs){ (int32_t *)(uintptr_t)0x579ac8u, (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u,
                              (gplayer *const *)(uintptr_t)0x578a80u, (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu,
                              (const rcursor *)(uintptr_t)0x578c18u, (const int32_t *)(uintptr_t)0x531048u, (const int32_t *)(uintptr_t)0x53100cu };
    g_gactpl_calls = (gactpl_calls){ b_pl_game_over, b_pl_stats, b_pl_mot_first, b_pl_mot_b, b_pls_state, b_pls_state1, b_d1_fx_a, b_d1_fx_b, b_d1_blood };
    g_crtm_errno = (int *(*)(void))(uintptr_t)0x501280u;   /* retail's _errno: the CRT math's error paths write it as retail's do */
    for (int i = 0; i < GENEMY_N; i++) {   /* the enemy routines' rows by VA (b_as_ai) */
        for (int k = 0; !g_en_row[i] && k < H_N; k++)
            if (H[k].rep == rep_en && H[k].va == g_enemy_ais[i].va) g_en_row[i] = &H[k];
        if (!g_en_row[i]) rh_fatal("genemy: 0x%x without a hook row", g_enemy_ais[i].va);
    }
    g_ghit = (ghit_refs){ (gplayer *const *)(uintptr_t)0x578a80u, (gpool *)(uintptr_t)0x57356cu, (const float *)(uintptr_t)0x579a78u,
                          (const int32_t *)(uintptr_t)0x579c48u, (const uint8_t *)(uintptr_t)0x5676b3u, (uint32_t *)(uintptr_t)0x5a0ad0u,
                          (float *)(uintptr_t)0x5a0ac4u, (const char *)(uintptr_t)0x531660u };
    g_ghit_calls = (ghit_calls){ b_ht_pl_boost, b_ht_pl_hurt, b_ht_act_hurt, b_ht_damage, b_ht_spot_boost, b_ht_blood, b_ht_cue, b_ht_crit_fx,
                                 gs_play_at, b_ht_crit_text, b_ht_spark, gs_play_at, b_ht_number, b_ht_particle, b_ht_player, b_ht_actor,
                                 b_ht_object };
    g_gcast_sweep = (gcast_sweep_refs){ (gtri **)(uintptr_t)0x5dab50u, (uint32_t *)(uintptr_t)0x5dab54u, (uint32_t *)(uintptr_t)0x5dab58u,
                                        (gscontact **)(uintptr_t)0x5dab5cu, (uint32_t *)(uintptr_t)0x5dab60u, (gtri ***)(uintptr_t)0x5dab64u,
                                        (uint32_t *)(uintptr_t)0x5dab68u, (uint32_t *)(uintptr_t)0x5dab6cu, (uint32_t *)(uintptr_t)0x5dab70u };
    g_gcast = (gcast_refs){ (gcpair **)(uintptr_t)0x5dab74u, (uint32_t *)(uintptr_t)0x5dab78u, (uint32_t *)(uintptr_t)0x5dab7cu };
    g_gactidle = (gactidle_refs){ (gplayer *const *)(uintptr_t)0x578a80u, (const float *)(uintptr_t)0x537390u };
    g_gactidle_calls = (gactidle_calls){ b_am2_rise, b_am2_land, b_am2_run, b_am2_idle_m, b_am2_ai_m, b_am2_ai_m, b_am2_ai_m };
    g_gmotion = (gmotion_refs){ (int32_t *)(uintptr_t)0x579ac8u, (gplayer *const *)(uintptr_t)0x578a80u, (const int32_t *)(uintptr_t)0x579c48u,
                                (const int32_t *)(uintptr_t)0x579c4cu, (const int32_t *)(uintptr_t)0x579c50u, (const int32_t *)(uintptr_t)0x579a10u,
                                (const int32_t *)(uintptr_t)0x579c54u, (const int32_t *)(uintptr_t)0x579a24u, (const int32_t *)(uintptr_t)0x579c58u,
                                (const struct gai_rec *const *)(uintptr_t)0x578a9cu, (const uint8_t *const *)(uintptr_t)0x578a90u };
    g_gmotion_calls = (gmotion_calls){ b_mo_create, b_mo_locus, b_mo_effect, b_mo_footstep, b_mo_spawn, b_mo_fx_a, b_mo_fx_b, gs_play, gs_play_at,
                                       b_mo_fx_a_p, b_mo_fx_b_p, b_mo_se_p, b_mo_step_p };
    g_genemy_a = (genemy_a_refs){ (const uint32_t *)(uintptr_t)0x579a0cu, (int32_t *)(uintptr_t)0x579c5cu };
    g_genemy_b = (genemy_b_refs){ (const uint32_t *)(uintptr_t)0x579a0cu };
    g_genemy_c = (genemy_c_refs){ (const uint8_t *)(uintptr_t)0x577d05u, (gplayer *const *)(uintptr_t)0x578a80u, (int32_t *)(uintptr_t)0x579c14u,
                                  (int32_t *)(uintptr_t)0x579c18u, (float *)(uintptr_t)0x57a120u, (float *)(uintptr_t)0x57a124u,
                                  (int32_t *)(uintptr_t)0x579c5cu, (int32_t *)(uintptr_t)0x579c68u, (const int32_t *)(uintptr_t)0x579bf4u,
                                  (const int32_t *)(uintptr_t)0x579c2cu, (const int32_t *)(uintptr_t)0x579930u, (const int32_t *)(uintptr_t)0x579ac8u,
                                  (const gestat_curve *)(uintptr_t)0x578ac0u, (int32_t *)(uintptr_t)0x579c74u, (int32_t *)(uintptr_t)0x579a90u,
                                  (const float *)(uintptr_t)0x5677ccu, (const float *)(uintptr_t)0x5677d8u };
    g_genemy_c_calls = (genemy_c_calls){ b_ec_pow_hp, b_ec_pow_str, b_ec_pow_def, b_ec_pow_exp, b_ec_pow_lv, b_ec_pow_gold, b_ec_stats_twin,
                                         b_ec_stats_62, b_ec_stats_63 };
    bind_enemy_d();
    bind_gaistep();
    bind_geffect();
    bind_gdamage();
    bind_gxxnew();
    bind_gxx2();
    bind_gshadow();
    bind_gplstate();
    bind_gmotobj();
    bind_glocus();
    bind_gxx3();
    bind_gxx17();
    g_gsound = (gsound_refs){ (gs_effect *const *)(uintptr_t)0x578a90u, (const uint8_t *)(uintptr_t)0x5676abu, (const uint8_t *)(uintptr_t)0x5676acu,
                              (gs_bank *const *)(uintptr_t)0x5dd5a8u, (IDirectSound8 *const *)(uintptr_t)0x5dd710u, (CRITICAL_SECTION *)(uintptr_t)0x5dd6ecu,
                              (int32_t *)(uintptr_t)0x5dd704u, (uint32_t *)(uintptr_t)0x569dc8u, (gs_slot *)(uintptr_t)0x5db590u,
                              (const uint8_t *)(uintptr_t)0x5dd5d3u, (const uint8_t *)(uintptr_t)0x5dd709u, (const uint32_t *)(uintptr_t)0x5e6c50u,
                              (const void *)(uintptr_t)0x538c84u, (const GUID *)(uintptr_t)0x5483c8u, (const GUID *)(uintptr_t)0x548418u,
                              (const GUID *)(uintptr_t)0x53b41cu };
    bind_enemy_f();
    bind_enemy_e();
    bind_enemy_h();
    g_gai = (gai_refs){ (gplayer *const *)(uintptr_t)0x578a80u, (const gai_rec *const *)(uintptr_t)0x578a9cu, (uint32_t *)(uintptr_t)0x56ec80u };
    g_gact_tick_calls = (gact_tick_calls){ b_at_splash, b_at_map, gs_play_at, b_at_bubble, b_at_wade, fx_attach_v, b_at_ofs,
                                           ripple_spawn_i, ripple_spawn_turned_i, b_at_step, b_at_print, b_at_dust };
    g_gemotion = (gemotion_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u };
    g_gwndtext = (gwndtext_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                                  (const int32_t *)(uintptr_t)0x579d04u, (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u,
                                  (float *)(uintptr_t)0x57a10cu, (void (*)(drawrec *, uint32_t))(uintptr_t)0x49e040u };
    g_gwndtext_calls = (gwndtext_calls){ gs_play, gs_play, gs_play };
    g_gmesh = (gmesh_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                            (void (*)(drawrec *, uint32_t))(uintptr_t)0x48f050u };
    g_gmesh_calls = (gmesh_calls){ b_anim_step, b_anim_pose, b_mesh_draw_now };
    g_gdisp = (gdisp_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u };
    g_gdisp_calls = (gdisp_calls){ b_script_run, b_demo_state, b_actor_state, b_xx_state };
    g_gparticle_calls = (gparticle_calls){ b_pstep, b_p48fe50, b_phit, b_psw_hit };
    bind_gparticle();
    g_gwnd = (gwnd_refs){ (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                          (void (*)(drawrec *, uint32_t))(uintptr_t)0x49c450u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x49d520u };
    g_gwnd_calls = (gwnd_calls){ b_main2_step, b_shop2_step };
    g_rpopup = (rpopup_refs){ (const uint8_t *)(uintptr_t)0x577d07u, (const uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x578c00u,
                              (void (*)(drawrec *, uint32_t))(uintptr_t)0x4905b0u };
    g_rcursor = (rcursor_refs){ (const int32_t *)(uintptr_t)0x5db224u, (ginput *)(uintptr_t)0x5db228u, (const uint8_t *)(uintptr_t)0x578c01u,
                                (const uint8_t *)(uintptr_t)0x578c00u, (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu,
                                (gplayer *const *)(uintptr_t)0x578a80u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x435040u };
    g_geffect_calls = (geffect_calls){ b_check_state };
    g_geffect_player = (gplayer *const *)(uintptr_t)0x578a80u;
    g_rsky = (rsky_refs){ (const int32_t *)(uintptr_t)0x579ce0u, (const uint8_t *)(uintptr_t)0x578c00u, (const float *)(uintptr_t)0x57977cu,
                          (void (*)(drawrec *, uint32_t))(uintptr_t)0x498010u };
    g_rinput = (rinput_refs){ (int32_t *)(uintptr_t)0x5db224u, (ginput *)(uintptr_t)0x5db228u, (rin_dev *)(uintptr_t)0x5db290u,
                              (struct IDirectInputDevice8A *const *)(uintptr_t)0x5dae14u, (struct IDirectInputDevice8A *const *)(uintptr_t)0x5dae18u,
                              (struct IDirectInputDevice8A *const *)(uintptr_t)0x5dae24u, (const uint8_t *)(uintptr_t)0x569dc0u,
                              (const int32_t *)(uintptr_t)0x5daba8u, (const int32_t *)(uintptr_t)0x5dabb0u, (const int32_t *)(uintptr_t)0x569db8u,
                              (int32_t *)(uintptr_t)0x5db220u, (const uint8_t *)(uintptr_t)0x5db138u, (const int32_t *)(uintptr_t)0x5db190u,
                              (uint32_t *)(uintptr_t)0x5db18cu, (const int32_t *)(uintptr_t)0x5db130u, (const float *)(uintptr_t)0x5db12cu,
                              (const float *)(uintptr_t)0x5db128u, (const uint8_t *)(uintptr_t)0x5db550u, (float *)(uintptr_t)0x5db554u,
                              (uint32_t *)(uintptr_t)0x5db588u, (const uint8_t *)(uintptr_t)0x5db139u, (uint32_t *)(uintptr_t)0x5db188u,
                              (const uint32_t *)(uintptr_t)0x5db120u, (uint32_t *)(uintptr_t)0x5db140u, (uint32_t *)(uintptr_t)0x5db218u };
    g_gbgm = (gbgm_refs){ (const uint8_t *)(uintptr_t)0x5676aau, (const uint32_t *)(uintptr_t)0x578a8cu, (gbgm *const *)(uintptr_t)0x578a94u };
    g_gbgm_calls = (gbgm_calls){ b_bgm_fade, b_bgm_start, b_bgm_missing };
    g_hud_gauge = (rhud_gauge_refs){ (const float *)(uintptr_t)0x57a0c8u, (const int16_t *const *)(uintptr_t)0x567a70u, (const int16_t *)(uintptr_t)0x531104u };
    g_gscript_calls = (gscript_calls){ b_ss_new, b_ss_init, b_ss_run, b_ss_missing };
    g_ps_aura_calls = (ps_aura_calls){ b_aura_spawn, fx_attach_v };
    g_ps_status = (const uint32_t *)(uintptr_t)0x57a0f8u;
    g_ps_update_calls = (ps_update_calls){ b_popup_new, b_fx_spawn, fx_attach_v, b_popup_text, gs_play, hp_add_pl, hp_hud };
    g_gmapload = (gmapload_refs){ (int32_t *)(uintptr_t)0x5676f8u, (uint8_t *)(uintptr_t)0x577d05u, (uint8_t *)(uintptr_t)0x577d04u,
                                  (uint8_t *const *)(uintptr_t)0x578bfcu, (const uint32_t *)(uintptr_t)0x577cecu, (float *)(uintptr_t)0x5777c4u,
                                  (float *)(uintptr_t)0x577cd8u, (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu,
                                  (int32_t *)(uintptr_t)0x578c14u, (const uint8_t *)(uintptr_t)0x5676acu, (uint32_t *)(uintptr_t)0x578a78u,
                                  (float *)(uintptr_t)0x578a74u };
    g_gmapload_calls = (gmapload_calls){ b_demo_new, b_demo_start, b_title_start, b_ml_fade, b_xx_new, b_xx_setup,
                                         b_place, b_u4c03c0, b_u4d5d90 };
    g_gregion_calls = (gregion_calls){ b_cam, b_cam_first, b_zone, b_entry };
    g_gcams = (gcams_refs){ (gplayer **)(uintptr_t)0x578a7cu, (gplayer **)(uintptr_t)0x578a80u, (const int32_t *)(uintptr_t)0x579c5cu,
                            (const int32_t *)(uintptr_t)0x5a0ae4u, (const uint8_t *)(uintptr_t)0x578c00u, (const uint8_t *)(uintptr_t)0x5676abu };
    g_gcams_calls = (gcams_calls){ b_listener };
    g_genv = (genv_refs){ (gcams *)(uintptr_t)0x579708u, (gfog *)(uintptr_t)0x5797b8u, (gentries *)(uintptr_t)0x57980cu,
                          (const uint8_t *)(uintptr_t)0x577d07u, (uint8_t *)(uintptr_t)0x578c01u, (const uint8_t *)(uintptr_t)0x577d05u,
                          (const int32_t *)(uintptr_t)0x5a1d38u, (const int32_t *)(uintptr_t)0x5a1d3cu, (const int32_t *)(uintptr_t)0x579bf0u,
                          (int32_t *)(uintptr_t)0x579934u, (float *)(uintptr_t)0x579628u, (int32_t *)(uintptr_t)0x57969cu,
                          (uint8_t *)(uintptr_t)0x5796a0u, (const uint8_t *)(uintptr_t)0x579983u, (const uint8_t *)(uintptr_t)0x5da36au };
    g_genv_calls = (genv_calls){ b_script_new, b_script_init, b_script_start };
    bind_gactnew();                       /* after the enemy routines' and the map load's calls: it rebinds their 0x453e80 / 0x43f4a0 */
    g_sys.control87 = b_control87;
    r_sleepex = iat_lookup("SleepEx");
    r_getcursorpos = iat_lookup("GetCursorPos");
    if (!r_getcursorpos) rh_fatal("bind: retail's GetCursorPos");
    g_sys.GetCursorPos = b_getcursorpos;
    if (!r_sleepex) rh_fatal("bind: retail's SleepEx");
    g_sys.SleepEx = b_sleepex;
    static const char *const rd_names[2] = { (const char *)(uintptr_t)0x53a8a8u, (const char *)(uintptr_t)0x53a8a4u };
    g_rd_devtype_names = rd_names;
    g_rd_os.Direct3DCreate9 = iat_lookup("Direct3DCreate9");     /* rh_d3d's proxying wrapper by now */
    g_rd_os.RegOpenKeyExA = iat_lookup("RegOpenKeyExA");
    g_rd_os.RegQueryValueExA = iat_lookup("RegQueryValueExA");
    g_rd_os.RegCloseKey = iat_lookup("RegCloseKey");
    if (!g_rd_os.Direct3DCreate9 || !g_rd_os.RegOpenKeyExA || !g_rd_os.RegQueryValueExA || !g_rd_os.RegCloseKey) rh_fatal("bind: retail's D3D / registry imports");
    g_rt_gdi.SelectObject = iat_lookup("SelectObject");          /* rh_gdi's fake-handle wrappers by now */
    g_rt_gdi.GetTextMetricsA = iat_lookup("GetTextMetricsA");
    g_rt_gdi.GetGlyphOutlineA = iat_lookup("GetGlyphOutlineA");
    if (!g_rt_gdi.SelectObject || !g_rt_gdi.GetTextMetricsA || !g_rt_gdi.GetGlyphOutlineA) rh_fatal("bind: retail's GDI imports");
    bind_gplitem();                       /* last: it rebinds the ported callers' retired gates (rh_gplitem.inc) */
    bind_gscrb();                         /* after: it rebinds gacttick's 0x440b30 and the map load's 0x4a4070 (rh_gscrb.inc) */
    bind_gscra();                         /* after: the script interpreter's callees, half A; it rebinds the music fade's, the
                                           * script locks' and the effect spawner's GoXx's retired gates (rh_gscra.inc) */
    bind_gscript_vm();                    /* last: the interpreter's callees and its two retired gates (rh_gscript_vm.inc) */
    gquit_bind(); gquitdev_bind(); gteardown_bind(); gshot_bind();   /* the quit / Print Screen ports (rh_gquit*.inc, rh_gteardown.inc, rh_gshot.inc) */
    gb7u_bind(); gb7s_bind(); gb8a_bind(); gb8m_bind(); gb8u_bind(); gb8s_bind();   /* the finale bosses (rh_gb7u / gb7s / gb8a / gb8m / gb8u / gb8s .inc) */
    dmisc_bind();                         /* draws-misc: gscrini.c's edges and GetUserNameA (rh_dmisc.inc) */
    gcredits_bind();                      /* endgame: after gplatform_bind / bind_gscra — it rebinds gtarec.c's record.ta2 and the
                                           * update's / 0x40c2b0's retired gates (rh_gcredits.inc) */
    msvccrt_bind();                       /* very last: the CRT (rh_msvccrt.inc) — it rebinds g_sys' new[] / delete[] /
                                           * _control87, the CRT math's errno and mbcs.c's _mbschr / _mbsrchr to the ports */
}
/* the port's transcribed constant tables must equal retail's (bound tables hide a slip otherwise):
 * the 15 vertex declarations (0x56a150) and the shader names + declaration indices (0x56a190) */
static void check_port_tables(void)
{
    if (!O.standalone) { check_gmax(); check_gmct(); }
    if (!O.standalone)   /* xx_update's case bodies: `jmp XX_SUB_VA[sub]` (sub 6: the `retn`) */
        for (uint32_t k = 0; k < 33; k++) {
            const uint32_t body = G32(0x4ae6c8u + 4u * k);
            const uint32_t t = G8(body) == 0xE9 ? body + 5u + G32(body + 1u) : 0;
            if (t != XX_SUB_VA[k]) rh_fatal("port table: xx_update's case %u jumps to %08x, not %08x", k, t, XX_SUB_VA[k]);
        }
    for (int i = 0; i < RS_NDECL; i++) {
        const D3DVERTEXELEMENT9 *p = rs_decl_elems[i], *r = (const D3DVERTEXELEMENT9 *)(uintptr_t)G32(0x56a150u + 4 * i);
        int n = 0; while (p[n].Stream != 0xFF) n++;
        if (memcmp(p, r, (n + 1) * sizeof *p)) rh_fatal("port table: vertex declaration %d differs from retail", i);
    }
    const rs_vsrc *r = (const rs_vsrc *)(uintptr_t)0x56a190u;
    for (int k = 0; k < RS_NSHADER; k++)
        if (!r[k].name != !rs_vsrc_tab[k].name || (r[k].name && strcmp(r[k].name, rs_vsrc_tab[k].name)) || r[k].decl != rs_vsrc_tab[k].decl)
            rh_fatal("port table: shader record %d differs from retail ('%s')", k, r[k].name ? r[k].name : "");
    for (int i = 0; i < RS_VS_N; i++)
        if (G32(0x538e14u + 4 * i) != rs_vs_by_lights[i]) rh_fatal("port table: shader-by-lights entry %d differs from retail", i);
    if (memcmp(&rs_vsc_tab, (const void *)(uintptr_t)0x56a090u, sizeof rs_vsc_tab)) rh_fatal("port table: the wind / water constants differ from retail");
    if (memcmp(rs_morph_c3_tab, (const void *)(uintptr_t)0x5697d8u, 16)) rh_fatal("port table: the morph c3 differs from retail");
    for (int k = 0; k < 11; k++)
        if (strcmp(rt_tag_names[k], (const char *)(uintptr_t)G32(0x56a040u + 4 * k))) rh_fatal("port table: text tag %d differs from retail", k);
    if (memcmp(g_cos256, (const void *)(uintptr_t)0x5377d0u, sizeof g_cos256)) rh_fatal("port table: the cosine table differs from retail");
    if (memcmp(rf_sys_widths, (const void *)(uintptr_t)0x52f968u, sizeof rf_sys_widths)) rh_fatal("port table: the system font's widths differ from retail");
    if (memcmp(g_u8f, (const void *)(uintptr_t)0x5373d0u, sizeof g_u8f)) rh_fatal("port table: the byte-to-unit table differs from retail");
    for (int k = 0; k < 3; k++)
        if (strcmp(rm_difficulty[k], (const char *)(uintptr_t)G32(0x530b30u + 4 * k)) || strcmp(title_diff_names[k], (const char *)(uintptr_t)G32(0x533e20u + 4 * k)))
            rh_fatal("port table: difficulty name %d differs from retail", k);
    for (int k = 0; k < 18; k++)
        if (strcmp(title_stage_names[k], (const char *)(uintptr_t)G32(0x533d90u + 4 * k)) || strcmp(title_stage_names[k], (const char *)(uintptr_t)G32(0x533dd8u + 4 * k)))
            rh_fatal("port table: the time attack's stage name %d differs from retail", k);
    if (memcmp(title_diff_x, (const void *)(uintptr_t)0x533facu, sizeof title_diff_x)) rh_fatal("port table: the time attack's difficulty x differ from retail");
    if (memcmp(ps_price_hard, (const void *)(uintptr_t)0x530b3cu, sizeof ps_price_hard)) rh_fatal("port table: item 22's prices differ from retail");
    if (memcmp(hud_quad_tab, (const void *)(uintptr_t)0x5309d8u, sizeof hud_quad_tab) || memcmp(hud_sword_tab, (const void *)(uintptr_t)0x530920u, sizeof hud_sword_tab)
        || memcmp(hud_gold_uv, (const void *)(uintptr_t)0x530908u, 16) || memcmp(hud_emel_uv, (const void *)(uintptr_t)0x5308d0u, 16)
        || memcmp(hud_bar_uv, (const void *)(uintptr_t)0x530aa0u, 16)) rh_fatal("port table: the HUD's quads differ from retail");
    if (memcmp(goxx_flare_tab, (const void *)(uintptr_t)0x534ad8u, sizeof goxx_flare_tab)) rh_fatal("port table: the flare's sprites differ from retail");
    if (memcmp(g_sqrt_tab, (const void *)(uintptr_t)0x535f68u, sizeof g_sqrt_tab)) rh_fatal("port table: the square root's table differs from retail");
    for (int b = 0; b < g_crtm_nblocks; b++)
        if (memcmp(g_crtm_blocks[b].p, (const void *)(uintptr_t)g_crtm_blocks[b].va, g_crtm_blocks[b].n))
            rh_fatal("port table: the CRT math table at %08x differs from retail", g_crtm_blocks[b].va);
    if (memcmp(gload_diff_mul, (const void *)(uintptr_t)0x5305a0u, sizeof gload_diff_mul)) rh_fatal("port table: the difficulty multipliers differ from retail");
    if (memcmp(ps_cap_tab, (const void *)(uintptr_t)0x530b44u, sizeof ps_cap_tab)) rh_fatal("port table: the item caps differ from retail");
    if (memcmp(emotion_anim, (const void *)(uintptr_t)0x533308u, sizeof emotion_anim) || memcmp(emotion_life, (const void *)(uintptr_t)0x5332c4u, sizeof emotion_life)
        || memcmp(emotion_x, (const void *)(uintptr_t)0x5332f0u, sizeof emotion_x)) rh_fatal("port table: the emotion balloons' tables differ from retail");
    if (memcmp(input_bind_base, (const void *)(uintptr_t)0x538c40u, 3) || memcmp(input_bind_n, (const void *)(uintptr_t)0x538c44u, 3)
        || memcmp(stick_oct, (const void *)(uintptr_t)0x538c28u, 8)) rh_fatal("port table: the input tables differ from retail");
    if (memcmp(hud_charge_n, (const void *)(uintptr_t)0x531104u, sizeof hud_charge_n)) rh_fatal("port table: the charge levels' counts differ from retail");
    for (int k = 0; k < 4; k++)
        if (memcmp(hud_charge_tab[k], (const void *)(uintptr_t)G32(0x567a70u + 4u * k), sizeof hud_charge_tab[k])) rh_fatal("port table: sword %d's charge levels differ from retail", k);
    {   /* the map load's names and GoXx's setup (gload.c) */
        static const struct { uint32_t va; const char *s; } ms[] = {
            { 0x530588u, "title\\" }, { 0x530580u, "demo1\\" }, { 0x530578u, "demo2\\" }, { 0x530570u, "demo3\\" }, { 0x530568u, "demo4\\" },
            { 0x530560u, "demo5\\" }, { 0x530558u, "demo6\\" }, { 0x530548u, "s_05\\s_0551\\" }, { 0x530538u, "s_02\\s_020a\\" },
            { 0x530528u, "s_66\\s_6600\\" }, { 0x530518u, "s_40\\s_4011\\" }, { 0x530508u, "s_45\\s_4519\\" }, { 0x5304f8u, "s_05\\s_0563\\" },
            { 0x5304e8u, "s_02\\s_020c\\" } };
        for (int k = 0; k < GSCRIPT_ALIASES; k++)
            for (int j = 0; j < 2; j++)
                if (strcmp(gscript_alias[k][j], (const char *)(uintptr_t)gscript_alias_va[k][j]))
                    rh_fatal("port table: the script alias %d.%d differs from retail", k, j);
        if (strcmp("data\\map\\%s%s", (const char *)(uintptr_t)0x52dca8u) || strcmp(".xso", (const char *)(uintptr_t)0x5300ecu))
            rh_fatal("port table: the script start's path formats differ from retail");
        for (size_t k = 0; k < sizeof ms / sizeof *ms; k++)
            if (strcmp(ms[k].s, (const char *)(uintptr_t)ms[k].va)) rh_fatal("port table: the map load's name at %08x differs from retail", ms[k].va);
        static const uint32_t xv[11] = { 0x5304e4u, 0x52fee8u, 0x5304e0u, 0x5304dcu, 0x5304d8u, 0x5304e0u, 0x5304d4u, 0x5304d0u, 0x5304e0u, 0x5304ccu, 0x5304ccu };
        static const float xk[11] = { -55.5f, 0.025f, 60.9f, -55.0f, 0.225f, 60.9f, -54.5f, 3.2f, 60.9f, 90.0f, 90.0f };
        for (int k = 0; k < 11; k++)
            if (memcmp(&xk[k], (const void *)(uintptr_t)xv[k], 4)) rh_fatal("port table: GoXx's setup constant %d differs from retail", k);
    }
    if (strcmp((const char *)(uintptr_t)0x53a8a8u, "HAL") || strcmp((const char *)(uintptr_t)0x53a8a4u, "REF")) rh_fatal("port table: the device type names differ from retail");
    for (int k = 0; k < ANI_N; k++)
        if (strcmp(ani_names[k], (const char *)(uintptr_t)G32(0x557000u + 4 * k))) rh_fatal("port table: archive name %d differs from retail", k);
    if (memcmp(wndtext_band_tmpl, (const void *)(uintptr_t)0x5686f0u, sizeof wndtext_band_tmpl)
        || memcmp(wndtext_face_tmpl, (const void *)(uintptr_t)0x568680u, sizeof wndtext_face_tmpl)) rh_fatal("port table: GoWndText's quads differ from retail");
    if (memcmp(dialog_frame_idx, (const void *)(uintptr_t)0x533a08u, sizeof dialog_frame_idx)
        || memcmp(dialog_cue_tmpl0, (const void *)(uintptr_t)0x5687d0u, sizeof dialog_cue_tmpl0)) rh_fatal("port table: the dialog's frame indices / cue differ from retail");
    for (uint32_t c = 0; c < 256; c++) {
        if (!*(const uint8_t *)(uintptr_t)(0x535920u + c) != !str_numchar(c)) rh_fatal("port table: number character %02x differs from retail", c);
        if (!*(const uint8_t *)(uintptr_t)(0x569930u + c) != !str_sjis_lead((uint8_t)c)) rh_fatal("port table: SJIS lead %02x differs from retail", c);
        if (c < 0x37 && *(const int8_t *)(uintptr_t)(0x5358b4u + c) != str_hexval(c)) rh_fatal("port table: hex digit %02x differs from retail", c);
    }
    rh_log("port tables: %d vertex declarations, %d shader records, %d shaders by light count, the wind / water constants, "
           "the text tags, the cosine table, the system font's widths, the byte-to-unit table, the difficulty names, item 22's prices, the HUD's quads, the dialog's frame and cue, the flare's sprites, the square root's table, the difficulty multipliers, the archive names, GoWndText's quads, the character classes = retail\n", RS_NDECL, RS_NSHADER, RS_VS_N);
}
static void pre_full(hframe *f) { if (rh_shadow_begin()) f->aux[7] = 1; }
static void port_measure(void *c) { ((hframe *)c)->aux[0] = (uint8_t)pacer_measure(); }
static void port_substep(void *c) { ((hframe *)c)->aux[0] = (uint8_t)pacer_substep(); }
static void port_init(void *c) { hframe *f = c; f->aux[0] = (uint8_t)pacer_init(f->a[0], f->a[1]); }
static void post_full(hframe *f, void (*port)(void *))
{
    char why[256];
    if (f->aux[7]) { f->h->skipped++; return; }
    int r = rh_shadow_end(f->h->name, port, f, why, sizeof why);
    if (r < 0) { f->h->skipped++; return; }
    f->h->compared++;
    if (r) diverged(f->h, "%s", why);
    else if ((uint8_t)f->r_eax != (uint8_t)f->aux[0]) diverged(f->h, "returned retail %u port %u", (uint8_t)f->r_eax, (uint8_t)f->aux[0]);
}
static void post_measure(hframe *f) { post_full(f, port_measure); }
static void post_substep(hframe *f) { post_full(f, port_substep); }
static void post_init(hframe *f) { post_full(f, port_init); }
static void rep_measure(hframe *f) { f->r_eax = (uint8_t)pacer_measure(); }
static void rep_substep(hframe *f) { f->r_eax = (uint8_t)pacer_substep(); }
static void rep_init(hframe *f) { f->r_eax = (uint8_t)pacer_init(f->a[0], f->a[1]); }

/* ---- the ini getters (FUN_004c8f10 int, FUN_004c8f80 float, FUN_004c8ca0 string; thiscall on an
 * STL-based object): differential — the port parses the same file (path = the object's std::string
 * at +0), selects the section retail has selected (index +52 into the 52-byte section vector at
 * +40, each starting with its name std::string) and must return the same status and value ---- */
static const char *stdstr(uint32_t s) { return G32(s + 24) >= 16 ? (const char *)(uintptr_t)G32(s + 4) : (const char *)(uintptr_t)(s + 4); }
static ini g_pini; static char g_pini_path[MAX_PATH]; static FILETIME g_pini_t;
static ini *port_ini_for(uint32_t self)
{
    const char *path = stdstr(self);
    char rp[MAX_PATH];
    const char *q = rh_files_resolve(path, 0, rp, sizeof rp);
    WIN32_FILE_ATTRIBUTE_DATA fa; memset(&fa, 0, sizeof fa);
    GetFileAttributesExA(q, GetFileExInfoStandard, &fa);
    if (strcmp(g_pini_path, q) || memcmp(&fa.ftLastWriteTime, &g_pini_t, sizeof g_pini_t)) {
        if (g_pini.secs) ini_free(&g_pini);
        ini_init(&g_pini, q);
        ini_load(&g_pini);
        snprintf(g_pini_path, sizeof g_pini_path, "%s", q);
        g_pini_t = fa.ftLastWriteTime;
    }
    uint32_t idx = G32(self + 52), sec = G32(self + 40) + 52 * idx;
    ini_select(&g_pini, stdstr(sec));
    return &g_pini;
}
static void post_ini_int(hframe *f)
{
    const char *key = (const char *)(uintptr_t)f->a[0]; int32_t r = (int32_t)f->r_eax, *out = (int32_t *)(uintptr_t)f->a[1];
    int32_t pv = 0, pr = ini_get_int(port_ini_for(f->ecx), key, &pv);
    f->h->compared++;
    if (pr != r || (r >= 0 && pv != *out)) diverged(f->h, "[%s] %s: retail %08x/%d port %08x/%d", g_pini.secs[g_pini.cur].name, key, r, r >= 0 ? *out : 0, pr, pv);
}
static void post_ini_float(hframe *f)
{
    const char *key = (const char *)(uintptr_t)f->a[0]; int32_t r = (int32_t)f->r_eax; float *out = (float *)(uintptr_t)f->a[1];
    float pv = 0; int32_t pr = ini_get_float(port_ini_for(f->ecx), key, &pv);
    f->h->compared++;
    if (pr != r || (r >= 0 && memcmp(&pv, out, 4))) diverged(f->h, "%s: retail %08x port %08x", key, r, pr);
}
static void post_ini_str(hframe *f)
{
    const char *key = (const char *)(uintptr_t)f->a[0]; int32_t r = (int32_t)f->r_eax; char *out = (char *)(uintptr_t)f->a[1];
    int n = (int)f->a[2], esc = (int)f->a[3];
    char pv[1100] = { 0 }; int32_t pr = ini_get_str(port_ini_for(f->ecx), key, pv, n < (int)sizeof pv ? n : (int)sizeof pv, esc);
    f->h->compared++;
    if (pr != r || (r >= 0 && strcmp(pv, out))) diverged(f->h, "%s: retail %08x '%s' port %08x '%s'", key, r, r >= 0 ? out : "", pr, pv);
}

/* ---- the random generator (src/crandom.c bound to retail's instance 0x5e6520): its whole state is
 * the 0x580-byte block — block shadow: snapshot, (retail), restore, the port, compare block + result;
 * retail's outcome is what stays ---- */
#define RND_SZ sizeof(crandom)
static crandom *rnd_of(hframe *f) { return f->h == &H[H_RND_INIT] || f->h == &H[H_RND_RELOAD] ? (crandom *)(uintptr_t)f->ecx : g_crandom; }
static void pre_rnd(hframe *f) { if ((f->buf = malloc(2 * RND_SZ))) memcpy(f->buf, rnd_of(f), RND_SZ); }
static void port_rnd(hframe *f)
{
    crandom *r = rnd_of(f);
    switch (f->h - H) {
    case H_RND_INIT: crandom_init(r, (const uint32_t *)(uintptr_t)f->a[0]); break;
    case H_RND_RELOAD: crandom_reload(r); break;
    case H_RND_U32: f->r_eax = random_u32(); break;
    case H_RND_U15: f->r_eax = random_u15(); break;
    case H_RND_DISCARD: random_discard(f->a[0] & 0xFFFFu); break;   /* retail's parameter is a short */
    }
}
static void post_rnd(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    crandom *r = rnd_of(f), *pre = f->buf, *ret = pre + 1;
    uint32_t rv = f->r_eax;
    memcpy(ret, r, RND_SZ);
    memcpy(r, pre, RND_SZ);
    port_rnd(f);
    f->h->compared++;
    int retv = f->h == &H[H_RND_U32] || f->h == &H[H_RND_U15];
    if (retv && f->r_eax != rv) diverged(f->h, "result retail %08x port %08x (idx %u)", rv, f->r_eax, pre->idx);
    else if (memcmp(ret, r, RND_SZ)) {
        int i = 0; while (((uint32_t *)ret)[i] == ((uint32_t *)r)[i]) i++;
        diverged(f->h, "state dword %d retail %08x port %08x (idx %u)", i, ((uint32_t *)ret)[i], ((uint32_t *)r)[i], pre->idx);
    }
    memcpy(r, ret, RND_SZ);
    f->r_eax = rv;
}
static void rep_rnd(hframe *f) { port_rnd(f); }

/* ---- the draw lists (src/drawlist.c bound to retail's layer table 0x5e27b8) ----
 * sorts (cdecl, in place on the record-pointer array; retail's recursion re-enters the hook): the
 * port sorts a copy of the same input, the permutations must match. allocators: snapshot the
 * layer entry + the bytes the record headers land in, (retail), restore, the port, compare. */
static void pre_sort(hframe *f)
{
    int32_t n = (int32_t)f->a[1];
    if (n > 0 && n <= 0x10000 && (f->buf = malloc((size_t)n * 4))) { memcpy(f->buf, (void *)(uintptr_t)f->a[0], (size_t)n * 4); f->n = (size_t)n; }
}
static void post_sort(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    drawrec **a = (drawrec **)(uintptr_t)f->a[0], **c = f->buf;
    (f->h == &H[H_DRAW_SORT_DEPTH] ? draw_sort_depth : draw_sort_batch)(c, (int32_t)f->n);
    f->h->compared++;
    if (memcmp(c, a, f->n * 4)) {
        int i = 0; while (c[i] == a[i]) i++;
        diverged(f->h, "n %u: slot %d retail %p (%08x,%08x) port %p", (unsigned)f->n, i, (void *)a[i], a[i]->key0, a[i]->key1, (void *)c[i]);
    }
}
static void rep_sort(hframe *f) { (f->h == &H[H_DRAW_SORT_DEPTH] ? draw_sort_depth : draw_sort_batch)((drawrec **)(uintptr_t)f->a[0], (int32_t)f->a[1]); }

/* aux: 0..3 the layer entry, 4 *count before, 5 the window's span; buf: [pre window | ret window] */
static int is_alloc_n(hframe *f) { return f->h == &H[H_DRAW_ALLOC_N]; }
static void pre_alloc(hframe *f)
{
    uint32_t layer = f->a[0], size = f->a[2];
    if (layer >= DRAW_LAYERS) return;
    drawlayer *l = &g_drawlayers[layer];
    int32_t *count = is_alloc_n(f) ? (int32_t *)(uintptr_t)f->a[3] : NULL;
    uint32_t want = count ? (uint32_t)*count * size : size;
    uint32_t room = l->cap > l->used ? l->cap - l->used : 0;
    uint32_t span = (want < room ? want : room) + 12;
    if (span > (16u << 20) || !(f->buf = malloc(2 * (size_t)span))) return;
    memcpy(f->aux, l, sizeof *l);
    f->aux[4] = count ? (uint32_t)*count : 0;
    f->aux[5] = span;
    memcpy(f->buf, l->base + l->used, span);
}
static void *port_alloc(hframe *f)
{
    return is_alloc_n(f) ? draw_alloc_n(f->a[0], f->a[1], f->a[2], (int32_t *)(uintptr_t)f->a[3]) : draw_alloc(f->a[0], f->a[1], f->a[2]);
}
static void post_alloc(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    drawlayer *l = &g_drawlayers[f->a[0]], lpre, lret = *l;
    memcpy(&lpre, f->aux, sizeof lpre);
    uint32_t span = f->aux[5];
    uint8_t *win = lpre.base + lpre.used, *pre = f->buf, *ret = pre + span;
    int32_t *count = is_alloc_n(f) ? (int32_t *)(uintptr_t)f->a[3] : NULL, cnt_r = count ? *count : 0;
    memcpy(ret, win, span);
    *l = lpre; memcpy(win, pre, span);
    if (count) *count = (int32_t)f->aux[4];
    void *pr = port_alloc(f);
    f->h->compared++;
    if (A(pr) != f->r_eax || memcmp(&lret, l, sizeof lret) || memcmp(ret, win, span) || (count && *count != cnt_r))
        diverged(f->h, "layer %u type %u size %u: ret %08x/%p used %u/%u count %d/%d", f->a[0], f->a[1], f->a[2], f->r_eax, pr,
                 lret.used, l->used, cnt_r, count ? *count : 0);
    *l = lret; memcpy(win, ret, span);
    if (count) *count = cnt_r;
}
static void rep_alloc(hframe *f) { f->r_eax = A(port_alloc(f)); }

/* ---- the vertex / index buffer wrappers (src/d3dbuf.c on retail's own objects; thiscall). They
 * call Direct3D, which cannot run twice: replace only — the gate is a hybrid run whose state hash
 * AND D3D call stream (--d3d) equal the pure run's ---- */
#define VB(f) ((d3dvbuf *)(uintptr_t)(f)->ecx)
#define IB(f) ((d3dibuf *)(uintptr_t)(f)->ecx)
#define DEVA(f) ((IDirect3DDevice9 *)(uintptr_t)(f)->a[0])
static void rep_vb_create(hframe *f) { f->r_eax = (uint32_t)d3dvbuf_create(VB(f), DEVA(f), f->a[1], f->a[2], f->a[3], f->a[4], f->a[5]); }
static void rep_vb_lock_ring(hframe *f) { f->r_eax = A(d3dvbuf_lock_ring(VB(f), f->a[0], (uint32_t *)(uintptr_t)f->a[1], f->a[2], f->a[3])); }
static void rep_vb_unlock(hframe *f) { d3dvbuf_unlock(VB(f)); }
static void rep_vb_release(hframe *f) { d3dvbuf_release(VB(f)); }
static void rep_ib_create(hframe *f) { f->r_eax = (uint32_t)d3dibuf_create(IB(f), DEVA(f), f->a[1], f->a[2], f->a[3], f->a[4]); }
static void rep_ib_lock(hframe *f) { f->r_eax = A(d3dibuf_lock(IB(f), f->a[0], (uint32_t *)(uintptr_t)f->a[1], f->a[2], f->a[3])); }
static void rep_ib_lock_ring(hframe *f) { f->r_eax = A(d3dibuf_lock_ring(IB(f), f->a[0], (uint32_t *)(uintptr_t)f->a[1], f->a[2], f->a[3])); }
static void rep_ib_unlock(hframe *f) { d3dibuf_unlock(IB(f)); }
static void rep_ib_release(hframe *f) { d3dibuf_release(IB(f)); }

/* ---- the D3D state shadow (src/rstate.c on retail's globals; cdecl; replace only) ---- */
static void rep_rs_tex(hframe *f) { f->r_eax = rs_set_texture(f->a[0], (IDirect3DBaseTexture9 *)(uintptr_t)f->a[1]); }
static void rep_rs_tss(hframe *f) { f->r_eax = rs_set_tss(f->a[0], f->a[1], f->a[2]); }
static void rep_rs_shader(hframe *f)
{
    int bound = g_rs->vs == (uint32_t)(uintptr_t)g_rs->shader[f->a[0]].vs;   /* retail then leaves EAX untouched */
    HRESULT hr = rs_bind_shader(f->a[0]);
    f->r_eax = bound ? f->eax : (uint32_t)hr;
}
static void rep_rs_invalidate(hframe *f) { f->r_eax = (uint32_t)rs_invalidate(); }
static void rep_rs_sampler(hframe *f) { f->r_eax = rs_set_sampler(f->a[0], f->a[1], f->a[2]); }
static long g_sel_case[8];               /* rs_select calls by combiner (id & 7) + the id bits ever set / ever clear: */
static uint32_t g_sel_or, g_sel_and = ~0u; /* which paths the run exercised */
static void rep_rs_select(hframe *f)
{
    g_sel_case[f->a[0] & 7]++; g_sel_or |= f->a[0]; g_sel_and &= f->a[0];
    f->r_eax = rs_select(f->a[0]);
}
static void rep_rs_select_cached(hframe *f) { f->r_eax = rs_select_cached(f->a[0]); }
static void rep_rs_defaults(hframe *f) { f->r_eax = (uint32_t)rs_defaults(); }
static void rep_rs_load_shaders(hframe *f) { f->r_eax = (uint32_t)rs_load_shaders(); }
static void rep_rs_release_shaders(hframe *f) { f->r_eax = (uint32_t)rs_release_shaders(); }
static void rep_rs_up_world(hframe *f) { f->r_eax = (uint32_t)rs_upload_world((const D3DMATRIX *)(uintptr_t)f->a[0]); }
static void rep_rs_up_lights(hframe *f) { f->r_eax = (uint32_t)rs_upload_lights((const D3DMATRIX *)(uintptr_t)f->a[0]); }
static void rep_rs_up_camera(hframe *f) { f->r_eax = (uint32_t)rs_upload_camera(); }
static void rep_rs_up_camera2(hframe *f) { f->r_eax = (uint32_t)rs_upload_camera2(); }
static long g_mat_path[4], g_mat_lights[8];  /* rs_material_shader: _sN / cover / _lN / additive; light counts */
static void rep_rs_mat_shader(hframe *f)
{
    g_mat_path[f->a[0] & 0x80 ? 3 : g_scene->alt_lights ? 0 : g_scene->c3[2] ? 1 : 2]++;
    g_mat_lights[g_scene->lights & 7]++;
    f->r_eax = rs_material_shader(f->a[0]);
}
static void rep_rs_draw_mesh(hframe *f) { f->r_eax = (uint32_t)rs_draw_mesh_rec((drawrec_mesh *)(uintptr_t)f->a[0]); }
static long g_mm[8];   /* rs_mesh_material paths (hooked calls): flat, skinned, kind 26, kind 73, other kind; water, wind, alpha != 1 */
static void rep_rs_mesh_material(hframe *f)          /* thiscall: ecx = the draw context; the alpha as raw bits */
{
    float alpha; memcpy(&alpha, &f->a[3], 4);
    rmesh_ctx *c = (rmesh_ctx *)(uintptr_t)f->ecx; rmodel *m = (rmodel *)(uintptr_t)f->a[0]; rmaterial *mt = (rmaterial *)(uintptr_t)f->a[1];
    g_mm[!c->materials ? 0 : m->skinned ? 1 : m->kind == 26 ? 2 : m->kind == 73 ? 3 : 4]++;
    if (c->materials) { g_mm[5] += (mt->flags & 0x20) != 0; g_mm[6] += (mt->flags & 0x40) != 0; g_mm[7] += alpha != 1.0f; }
    f->r_eax = (uint32_t)rs_mesh_material((rmesh_ctx *)(uintptr_t)f->ecx, (rmodel *)(uintptr_t)f->a[0], (rmaterial *)(uintptr_t)f->a[1],
                                          f->a[2], alpha);
}
static void rep_rs_dip(hframe *f) { f->r_eax = (uint32_t)rs_draw_indexed(f->a[0], (int32_t)f->a[1], f->a[2], f->a[3], f->a[4], f->a[5]); }
static long g_fr[2];   /* rs_frustum_sphere: outside / inside */
static void rep_rs_frustum(hframe *f)          /* retail: al = result (callers test al) */
{
    float r; memcpy(&r, &f->a[1], 4);
    uint8_t in = rs_frustum_sphere((const float *)(uintptr_t)f->a[0], r);
    g_fr[in]++;
    f->r_eax = (f->eax & ~0xFFu) | in;
}
static void rep_rs_light_world(hframe *f) { f->r_eax = (uint32_t)rs_upload_light_world(); }
#define CTX(f) ((rmesh_ctx *)(uintptr_t)(f)->ecx)
static void rep_rs_draw_model(hframe *f) { rs_draw_model(CTX(f), (rmodel *)(uintptr_t)f->a[0], (const D3DMATRIX *)(uintptr_t)f->a[1], f->a[2]); }
static void rep_rs_draw_model_culled(hframe *f) { rs_draw_model_culled(CTX(f), (rmodel *)(uintptr_t)f->a[0], (const D3DMATRIX *)(uintptr_t)f->a[1], f->a[2]); }
static void rep_rs_walk(hframe *f) { rs_walk_models(CTX(f), (rnode *)(uintptr_t)f->a[0], f->a[1]); }
static void rep_rs_walk_culled(hframe *f) { rs_walk_models_culled(CTX(f), (rnode *)(uintptr_t)f->a[0], f->a[1]); }
/* model-tree coverage: [0] plain trees, [1] morphed: models, skinned, without materials, frustum-tested,
 * submeshes by material flag 4 / 9 / mode 0x40 / opaque */
static long g_tree[2][8];
static void tally_tree(int k, const rmesh_ctx *c, const rnode *n, uint32_t flags)
{
    if (n->model) {
        const rmodel *m = n->model;
        g_tree[k][0]++; g_tree[k][1] += m->skinned != 0; g_tree[k][2] += !c->materials; g_tree[k][3] += (flags & 8) != 0;
        if (c->materials && m->streams && m->ind)
            for (int32_t i = 0; i < m->nsub; i++) {
                const rmaterial *mt = &c->materials[m->subs[i].mat];
                g_tree[k][mt->flags & 4 ? 4 : mt->flags & 9 ? 5 : mt->mode & 0x40 ? 6 : 7]++;
            }
    }
    for (const rnode *ch = n->child; ch; ch = ch->next) tally_tree(k, c, ch, flags);
}
static void rep_rs_draw_tree(hframe *f) { tally_tree(0, CTX(f), CTX(f)->root, f->a[0]); rs_draw_tree(CTX(f), f->a[0]); }
static void rep_rs_draw_tree_morphed(hframe *f)
{
    tally_tree(1, CTX(f), CTX(f)->root, f->a[0]);
    f->r_eax = (uint32_t)rs_draw_tree_morphed(CTX(f), f->a[0], (const rmorph *)(uintptr_t)f->a[1]);
}
static void rep_rs_set_stream(hframe *f) { f->r_eax = rs_set_stream(f->a[0], (IDirect3DVertexBuffer9 *)(uintptr_t)f->a[1], f->a[2]); }
static long g_fl_type[5], g_fl_fx[4], g_fl_mm[8];   /* rs_flush coverage: records by type (4 = other); overlay / fade / blur */
#define FL_CBS 64
static struct { uint32_t fn; long n; } g_fl_cb[FL_CBS];   /* type-0 records by callback (the render work list) */
static long g_fl_cb_more;
static void tally_cb(uint32_t fn)
{
    for (int i = 0; i < FL_CBS; i++) {
        if (g_fl_cb[i].fn == fn) { g_fl_cb[i].n++; return; }
        if (!g_fl_cb[i].fn) { g_fl_cb[i].fn = fn; g_fl_cb[i].n = 1; return; }
    }
    g_fl_cb_more++;
}
static void rep_rs_flush(hframe *f)                     /* retail: xor eax,eax; mov al,1 */
{
    for (int i = 0; i < DRAW_LAYERS; i++)
        for (uint32_t off = 0, n = 0; off < g_drawlayers[i].used && n < RB_RECS; n++) {
            drawrec *r = (drawrec *)(g_drawlayers[i].base + off);
            g_fl_type[r->type < 4 ? r->type : 4]++;
            if (r->type == 0) tally_cb((uint32_t)(uintptr_t)((drawrec_cb *)r)->fn);
            if (r->type == 1 || r->type == 3) {                     /* the material paths these records take */
                rmesh_ctx *c = r->type == 1 ? ((drawrec_mesh *)r)->ctx : ((drawrec_tri *)r)->ctx;
                rmodel *m = r->type == 1 ? ((drawrec_mesh *)r)->model : ((drawrec_tri *)r)->model;
                rmaterial *mt = r->type == 1 ? ((drawrec_mesh *)r)->mat : ((drawrec_tri *)r)->mat;
                g_fl_mm[!c->materials ? 0 : m->skinned ? 1 : m->kind == 26 ? 2 : m->kind == 73 ? 3 : 4]++;
                if (c->materials) { g_fl_mm[5] += (mt->flags & 0x20) != 0; g_fl_mm[6] += (mt->flags & 0x40) != 0; g_fl_mm[7] += mt->alpha != 1.0f; }
            }
            off += r->size;
        }
    g_fl_fx[0] += g_scene->overlay != 0; g_fl_fx[1] += g_scene->fade != 0; g_fl_fx[2] += g_scene->blur != 0 && g_scene->blur_n; g_fl_fx[3] += g_scene->resolve != 0;
    gc_push(GC_FLUSH, f->esp);
    f->r_eax = rs_flush();
    gc_pop();
}
static void rep_rs_mesh_end(hframe *f)
{
    rmesh_ctx *m = (rmesh_ctx *)(uintptr_t)f->ecx;
    int set = m->c2_set != 0;                    /* without the reset retail leaves EAX untouched */
    HRESULT hr = rs_mesh_end(m);
    f->r_eax = set ? (uint32_t)hr : f->eax;
}
static void rep_rs_vb_tl_ds(hframe *f) { f->r_eax = A(rs_bind_vb_tl_ds()); }
static void rep_rs_vb_tl_d_t1(hframe *f) { f->r_eax = A(rs_bind_vb_tl_d_t1()); }
static void rep_rs_vb_tl_ds_t1(hframe *f) { f->r_eax = A(rs_bind_vb_tl_ds_t1()); }
static void rep_rs_vb_tl_ds_t2(hframe *f) { f->r_eax = A(rs_bind_vb_tl_ds_t2()); }
static void rep_rs_vb_quads(hframe *f) { f->r_eax = A(rs_bind_vb_quads()); }
static void rep_rs_ib0(hframe *f) { f->r_eax = A(rs_set_indices_0()); }
static void rep_rs_ib1(hframe *f) { f->r_eax = A(rs_set_indices_1()); }
static void rep_rs_ib2(hframe *f) { f->r_eax = A(rs_set_indices_2()); }
static void rep_rs_ib3(hframe *f) { f->r_eax = A(rs_set_indices_3()); }

/* ---- the 2D screen channels (src/rsprite.c; the screen scale 0x569fd8 / 0x5e2898 and the device block
 * bound): the fit and its getters are pure, st0 — shadow compares the double's bits; the screen scale
 * works in place (shadow: the vertices); the channel draw calls Direct3D: replace only ---- */
static double arg_f64(hframe *f, int i) { double d; memcpy(&d, &f->a[i], 8); return d; }
static long g_fit[3], g_fit_mode[5], g_fit_cover;   /* rs_fit: StretchAspect / aspect 1 / fitted; modes 0-3, other; cover */
static double port_fit(hframe *f)
{
    switch (f->h - H) {
    case H_RS_ASPECT_X: return rs_aspect_x((uint8_t)f->a[0]);
    case H_RS_ASPECT_Y: return rs_aspect_y((uint8_t)f->a[0]);
    case H_RS_FIT_X: return rs_fit_x(arg_f64(f, 0), (int32_t)f->a[2], (uint8_t)f->a[3]);
    case H_RS_FIT_Y: return rs_fit_y(arg_f64(f, 0), (int32_t)f->a[2], (uint8_t)f->a[3]);
    case H_RS_FIT_WIDE: return rs_fit_wide(arg_f64(f, 0), (int32_t)f->a[2], (int32_t)f->a[3], (uint8_t)f->a[4]);
    case H_RS_FIT_WIDE_Y: return rs_fit_wide_y(arg_f64(f, 0), (int32_t)f->a[2], (uint8_t)f->a[3]);
    default: return rs_fit(arg_f64(f, 0), (int32_t)f->a[2], (int32_t)f->a[3], (uint8_t)f->a[4]);
    }
}
static void tally_fit(hframe *f)
{
    if (f->h != &H[H_RS_FIT]) return;
    int32_t axis = (int32_t)f->a[2], mode = (int32_t)f->a[3];
    uint8_t cover = (uint8_t)f->a[4];
    g_fit[g_rd->cfg.stretch_aspect ? 0 : !cover && (axis == 1 ? g_rd->cfg.aspect[1] : g_rd->cfg.aspect[0]) == 1.0 ? 1 : 2]++;
    g_fit_mode[mode >= 0 && mode <= 3 ? mode : 4]++;
    g_fit_cover += cover != 0;
}
static void post_fit(hframe *f)
{
    tally_fit(f);
    double p = port_fit(f);
    f->h->compared++;
    if (memcmp(&p, &f->r_st0, 8))
        diverged(f->h, "args %08x%08x %d %d %d: retail %.9g port %.9g", f->a[1], f->a[0], (int32_t)f->a[2], (int32_t)f->a[3],
                 (int32_t)f->a[4], f->r_st0, p);
}
static void rep_fit(hframe *f) { tally_fit(f); f->r_st0 = port_fit(f); }
/* the vertices' bytes: n of `stride`, x and y of each */
static size_t scale_span(hframe *f)
{
    int32_t n = (int32_t)f->a[0], stride = (int32_t)f->a[2];
    return n > 0 && n <= 4096 && stride >= 8 && stride <= 256 ? (size_t)(n - 1) * (size_t)stride + 8 : 0;
}
static void pre_screen_scale(hframe *f)
{
    size_t n = scale_span(f);
    if (n && (f->buf = malloc(2 * n))) { memcpy(f->buf, (void *)(uintptr_t)f->a[1], n); f->n = n; }
}
static void post_screen_scale(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *v = (uint8_t *)(uintptr_t)f->a[1], *pre = f->buf, *ret = pre + f->n;
    memcpy(ret, v, f->n);
    memcpy(v, pre, f->n);
    (f->h == &H[H_RT_SNAP] ? rt_snap : rs_screen_scale)((int32_t)f->a[0], (float *)v, (int32_t)f->a[2]);
    f->h->compared++;
    if (memcmp(ret, v, f->n)) {
        size_t i = 0; while (ret[i] == v[i]) i++;
        diverged(f->h, "n %d stride %d: byte %u retail %02x port %02x", (int32_t)f->a[0], (int32_t)f->a[2], (unsigned)i, ret[i], v[i]);
    }
    memcpy(v, ret, f->n);
}
static void rep_screen_scale(hframe *f) { rs_screen_scale((int32_t)f->a[0], (float *)(uintptr_t)f->a[1], (int32_t)f->a[2]); }
static long g_ch[6];   /* rs_channel_draw: quads, text; unscaled (573), x fitted, y fitted, screen-scaled */
static void rep_rs_channel(hframe *f)
{
    rchannel *c = (rchannel *)(uintptr_t)f->ecx;
    g_ch[c->text ? 1 : 0]++;
    if (c->anchor_x == RCH_UNSCALED || c->anchor_y == RCH_UNSCALED) g_ch[2]++;
    else {
        g_ch[3] += c->anchor_x && g_rd->cfg.aspect[0] != 1.0;
        g_ch[4] += c->anchor_y && g_rd->cfg.aspect[1] != 1.0;
    }
    g_ch[5] += *g_rscreen_on != 0;
    f->r_eax = rs_channel_draw(c);
}

/* ---- the text renderer (src/rtext.c; the channels' text object 0x573468 bound): the snap works in place
 * (shadow: the vertices, as the screen scale); the VB put and the text quads call Direct3D: replace only ---- */
static void rep_rt_snap(hframe *f) { rt_snap((int32_t)f->a[0], (float *)(uintptr_t)f->a[1], (int32_t)f->a[2]); }
static void rep_vb_put(hframe *f)          /* retail's EAX above AL: what the unlock left (callers test AL) */
{
    f->r_eax = d3dvbuf_put((d3dvbuf *)(uintptr_t)f->ecx, (const void *)(uintptr_t)f->a[0], f->a[1], (uint32_t *)(uintptr_t)f->a[2]);
}
static long g_rt[6];   /* rt_draw: scaled, unscaled, x fitted, y fitted, screen-scaled, no texture */
static void rep_rt_draw(hframe *f)
{
    rtext *t = (rtext *)(uintptr_t)f->ecx;
    int32_t ax = (int32_t)f->a[5], ay = (int32_t)f->a[6];
    if (!t->tex) { g_rt[5]++; f->r_eax = f->eax; return; }   /* retail leaves EAX alone */
    g_rt[t->scaled ? 0 : 1]++;
    g_rt[2] += ax && g_rd->cfg.aspect[0] != 1.0;
    g_rt[3] += ay && g_rd->cfg.aspect[1] != 1.0;
    g_rt[4] += *g_rscreen_on != 0;
    f->r_eax = rt_draw(t, (const float *)(uintptr_t)f->a[0], (const rtextline *)(uintptr_t)f->a[1], (const float *)(uintptr_t)f->a[2],
                       f->a[3], f->a[4], ax, ay);
}

/* ---- the text pass (src/rtext.c, src/crt.c, src/strutil.c, src/image.c): the sort, the parser, the tag
 * reader, the prefix test, the clip and the glyph lookup are pure on memory — shadow on copies; the rest
 * touches GDI, the glyph cache or the texture: replace only ---- */
static void pre_qsort(hframe *f)          /* buf: [pre | port] */
{
    uint64_t n = (uint64_t)f->a[1] * f->a[2];
    if (f->a[0] && n && n <= (8u << 20) && (f->buf = malloc(2 * (size_t)n))) { memcpy(f->buf, (void *)(uintptr_t)f->a[0], (size_t)n); f->n = (size_t)n; }
}
static long g_qs_ties[2];   /* crt_qsort shadow: compared calls with equal keys, their tied neighbours */
static uint32_t g_qs_tie_ret, g_qs_tie_n;
static void post_qsort(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *c = (uint8_t *)f->buf + f->n, *r = (uint8_t *)(uintptr_t)f->a[0];
    memcpy(c, f->buf, f->n);
    crt_qsort(c, f->a[1], f->a[2], (crt_cmp)(uintptr_t)f->a[3]);
    long ties = 0;
    for (uint32_t i = 1; i < f->a[1]; i++) ties += ((crt_cmp)(uintptr_t)f->a[3])(r + (i - 1) * f->a[2], r + i * f->a[2]) == 0;
    g_qs_ties[0] += ties != 0; g_qs_ties[1] += ties;
    if (ties) { g_qs_tie_ret = f->ret; g_qs_tie_n = f->a[1]; }
    f->h->compared++;
    if (memcmp(c, r, f->n)) {
        size_t i = 0; while (c[i] == r[i]) i++;
        diverged(f->h, "n %u width %u cmp %08x: byte %u (element %u) retail %02x port %02x", f->a[1], f->a[2], f->a[3], (unsigned)i,
                 (unsigned)(i / f->a[2]), r[i], c[i]);
    }
}
static void rep_qsort(hframe *f) { crt_qsort((void *)(uintptr_t)f->a[0], f->a[1], f->a[2], (crt_cmp)(uintptr_t)f->a[3]); }
static void post_str_prefix(hframe *f)
{
    int r = str_prefix_nocase((const char *)(uintptr_t)f->a[0], (const char *)(uintptr_t)f->a[1]);
    f->h->compared++;
    if ((uint32_t)r != f->r_eax) diverged(f->h, "'%s' '%s': retail %d port %d", (const char *)(uintptr_t)f->a[0], (const char *)(uintptr_t)f->a[1], (int)f->r_eax, r);
}
static void rep_str_prefix(hframe *f) { f->r_eax = (uint32_t)str_prefix_nocase((const char *)(uintptr_t)f->a[0], (const char *)(uintptr_t)f->a[1]); }
static long g_parse[4];   /* str_parse_ints: returns -1, 0, 1, 2+ */
static void pre_str_parse(hframe *f)      /* buf: [pre out | port out] */
{
    uint32_t n = f->a[2];
    if (n <= 64 && (f->buf = malloc(8 * (size_t)(n ? n : 1)))) { if (n) memcpy(f->buf, (void *)(uintptr_t)f->a[1], 4 * (size_t)n); f->n = 4 * (size_t)n; }
}
static void post_str_parse(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    int32_t *c = (int32_t *)((uint8_t *)f->buf + f->n);
    memcpy(c, f->buf, f->n);
    int r = str_parse_ints((const char *)(uintptr_t)f->a[0], c, f->a[2], f->a[3], f->a[4], f->a[5]);
    g_parse[r < 0 ? 0 : r > 2 ? 3 : r + 1]++;
    f->h->compared++;
    if ((uint32_t)r != f->r_eax || memcmp(c, (void *)(uintptr_t)f->a[1], f->n))
        diverged(f->h, "'%s' n %u: retail %d [%d %d] port %d [%d %d]", (const char *)(uintptr_t)f->a[0], f->a[2], (int)f->r_eax,
                 f->n ? ((int32_t *)(uintptr_t)f->a[1])[0] : 0, f->n > 4 ? ((int32_t *)(uintptr_t)f->a[1])[1] : 0, r, f->n ? c[0] : 0, f->n > 4 ? c[1] : 0);
}
static void rep_str_parse(hframe *f)
{
    int r = str_parse_ints((const char *)(uintptr_t)f->a[0], (int32_t *)(uintptr_t)f->a[1], f->a[2], f->a[3], f->a[4], f->a[5]);
    g_parse[r < 0 ? 0 : r > 2 ? 3 : r + 1]++;
    f->r_eax = (uint32_t)r;
}
/* aux: the pre values of *w, *h; buf: rect + acc before (32 bytes) */
static void pre_rect_clip(hframe *f)
{
    if (!(f->buf = malloc(32))) return;
    memcpy(f->buf, (void *)(uintptr_t)f->a[3], 16);
    if (f->a[4]) memcpy((uint8_t *)f->buf + 16, (void *)(uintptr_t)f->a[4], 16);
    f->aux[0] = G32(f->a[1]); f->aux[1] = G32(f->a[2]);
}
static void post_rect_clip(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    int32_t rc[4], acc[4], w = (int32_t)f->aux[0], h = (int32_t)f->aux[1];
    memcpy(rc, f->buf, 16); memcpy(acc, (uint8_t *)f->buf + 16, 16);
    int r = rect_clip((const int32_t *)(uintptr_t)f->a[0], &w, &h, rc, f->a[4] ? acc : NULL);
    f->h->compared++;
    if ((uint32_t)r != f->r_eax || (uint32_t)w != G32(f->a[1]) || (uint32_t)h != G32(f->a[2]) || memcmp(rc, (void *)(uintptr_t)f->a[3], 16)
        || (f->a[4] && memcmp(acc, (void *)(uintptr_t)f->a[4], 16)))
        diverged(f->h, "retail %u %dx%d port %d %dx%d", f->r_eax, (int32_t)G32(f->a[1]), (int32_t)G32(f->a[2]), r, w, h);
}
static void rep_rect_clip(hframe *f)
{
    f->r_eax = (uint32_t)rect_clip((const int32_t *)(uintptr_t)f->a[0], (int32_t *)(uintptr_t)f->a[1], (int32_t *)(uintptr_t)f->a[2],
                                   (int32_t *)(uintptr_t)f->a[3], (int32_t *)(uintptr_t)f->a[4]);
}
static long g_tag[15];   /* rt_tag by code + 1 (-1 .. 13) */
static void pre_rt_tag(hframe *f) { f->aux[0] = G32(f->a[0]); }
static void post_rt_tag(hframe *f)
{
    const char *p = (const char *)(uintptr_t)f->aux[0];
    int32_t r = rt_tag(&p);
    if (r >= -1 && r <= 13) g_tag[r + 1]++;
    f->h->compared++;
    if ((uint32_t)r != f->r_eax || A(p) != G32(f->a[0]))
        diverged(f->h, "'%s': retail %d +%d port %d +%d", (const char *)(uintptr_t)f->aux[0], (int)f->r_eax, (int)(G32(f->a[0]) - f->aux[0]), r,
                 (int)(A(p) - f->aux[0]));
}
static void rep_rt_tag(hframe *f)
{
    int32_t r = rt_tag((const char **)(uintptr_t)f->a[0]);
    if (r >= -1 && r <= 13) g_tag[r + 1]++;
    f->r_eax = (uint32_t)r;
}
static void post_rt_glyph_find(hframe *f)
{
    rglyph *r = rt_glyph_find(f->a[0], (const MAT2 *)(uintptr_t)f->a[1]);
    f->h->compared++;
    if (A(r) != f->r_eax) diverged(f->h, "ch %04x: retail %08x port %p (count %d)", f->a[0], f->r_eax, (void *)r, g_rglyphs->count);
}
static void rep_rt_glyph_find(hframe *f) { f->r_eax = A(rt_glyph_find(f->a[0], (const MAT2 *)(uintptr_t)f->a[1])); }
static void rep_rt_glyph_slot(hframe *f) { f->r_eax = A(rt_glyph_slot()); }
static void rep_rt_glyph_compact(hframe *f) { rt_glyph_compact(); f->r_eax = (uint32_t)g_rglyphs->cap; }   /* retail's EAX: the tail loop's end */
static long g_gl[4];     /* rt_glyph: hits, misses cached, too big, failed */
static void rep_rt_glyph(hframe *f)
{
    const MAT2 *m = (const MAT2 *)(uintptr_t)f->a[2];
    int hit = rt_glyph_find(f->a[1], m) != NULL;     /* pure */
    rglyph *r = rt_glyph((HDC)(uintptr_t)f->a[0], f->a[1], m);
    g_gl[r ? !hit : g_rglyphs->need == 0xffffffffu ? 3 : 2]++;
    f->r_eax = A(r);
}
static void rep_rt_spaces(hframe *f) { f->r_eax = rt_measure_spaces((rtext *)(uintptr_t)f->ecx, (const MAT2 *)(uintptr_t)f->a[0]); }
static void rep_rt_set_font(hframe *f) { f->r_eax = rt_set_font((rtext *)(uintptr_t)f->ecx, (HFONT)(uintptr_t)f->a[0], (const MAT2 *)(uintptr_t)f->a[1]); }
static void rep_rt_blit(hframe *f)
{
    f->r_eax = rt_blit((const rimage *)(uintptr_t)f->ecx, (const rimage *)(uintptr_t)f->a[0], f->a[1], (int32_t)f->a[2], (int32_t)f->a[3],
                       (const int32_t *)(uintptr_t)f->a[4]);
}
static long g_lay[4];    /* rt_layout: cached returns, cleared, scaled, revealed-partially */
static void rep_rt_layout(hframe *f)
{
    rtext *t = (rtext *)(uintptr_t)f->ecx;
    rtextline *l = (rtextline *)(uintptr_t)f->a[0];
    g_lay[0] += l->cache && t->cache_key == l->reveal;
    g_lay[1] += l->clear != 0;
    g_lay[2] += t->scaled != 0;
    rt_layout(t, l);
    g_lay[3] += l->done != 0;
}
static long g_meas[2];   /* rt_measure: calls on scaled objects, glyphs counted (<< 16) */
static void rep_rt_measure(hframe *f)
{
    rtext *t = (rtext *)(uintptr_t)f->ecx;
    rtextline *l = (rtextline *)(uintptr_t)f->a[0];
    g_meas[0] += t->scaled != 0;
    f->r_eax = rt_measure(t, l);
    g_meas[1] += l->done >> 16;
}
/* ---- the bitmap fonts (src/rfont.c): the builder and the measure are pure on memory — shadow into scratch;
 * the draw calls Direct3D: replace only ---- */
static float arg_f32(hframe *f, int i) { float v; memcpy(&v, &f->a[i], 4); return v; }
static void post_str_hexdigit(hframe *f)
{
    int r = str_hexdigit(f->a[0]);
    f->h->compared++;
    if ((uint32_t)r != f->r_eax) diverged(f->h, "%08x: retail %d port %d", f->a[0], (int)f->r_eax, r);
}
static void rep_str_hexdigit(hframe *f) { f->r_eax = (uint32_t)str_hexdigit(f->a[0]); }
static long g_rfb[3];    /* rf_build: screen calls, fitted (aspect != 1 with an anchor), glyph quads */
static void post_rf_build(hframe *f)
{
    uint32_t n = f->r_eax, stride = f->a[0] == 0x144 ? 28 : 24;
    size_t bytes = (size_t)n * 3 * stride;
    uint8_t *c = malloc(bytes ? bytes : 1);
    if (!c) { f->h->skipped++; return; }
    float sz[2] = { -1.0f, -1.0f };
    uint32_t r = rf_build(f->a[0], c, (const char *)(uintptr_t)f->a[2], arg_f32(f, 3), arg_f32(f, 4), f->a[5], (const rbmfont *)(uintptr_t)f->a[6],
                          f->a[7] ? sz : NULL, (int32_t)f->a[8], arg_f32(f, 9), (int32_t)f->a[10], (int32_t)f->a[11]);
    g_rfb[0] += f->a[8] != 0; g_rfb[1] += f->a[8] && ((f->a[10] && g_rd->cfg.aspect[0] != 1.0) || (f->a[11] && g_rd->cfg.aspect[1] != 1.0)); g_rfb[2] += n / 2;
    f->h->compared++;
    if (r != n) diverged(f->h, "'%s': retail %u triangles port %u", (const char *)(uintptr_t)f->a[2], n, r);
    else if (memcmp(c, (void *)(uintptr_t)f->a[1], bytes)) {
        size_t i = 0; const uint8_t *rv = (const uint8_t *)(uintptr_t)f->a[1]; while (c[i] == rv[i]) i++;
        float a, b; memcpy(&a, rv + (i & ~3u), 4); memcpy(&b, c + (i & ~3u), 4);
        diverged(f->h, "'%s' fvf %x x %.9g y %.9g scale %.9g screen %u: vertex byte %u retail %.9g (%08x) port %.9g (%08x)", (const char *)(uintptr_t)f->a[2],
                 f->a[0], arg_f32(f, 3), arg_f32(f, 4), arg_f32(f, 9), f->a[8], (unsigned)i, a, G32(f->a[1] + (i & ~3u)), b, *(uint32_t *)(c + (i & ~3u)));
    } else if (f->a[7] && memcmp(sz, (void *)(uintptr_t)f->a[7], 8))
        diverged(f->h, "'%s': size retail %g x %g port %g x %g", (const char *)(uintptr_t)f->a[2], ((float *)(uintptr_t)f->a[7])[0],
                 ((float *)(uintptr_t)f->a[7])[1], sz[0], sz[1]);
    free(c);
}
static void rep_rf_build(hframe *f)
{
    f->r_eax = rf_build(f->a[0], (void *)(uintptr_t)f->a[1], (const char *)(uintptr_t)f->a[2], arg_f32(f, 3), arg_f32(f, 4), f->a[5],
                        (const rbmfont *)(uintptr_t)f->a[6], (float *)(uintptr_t)f->a[7], (int32_t)f->a[8], arg_f32(f, 9), (int32_t)f->a[10],
                        (int32_t)f->a[11]);
}
static void post_rf_measure(hframe *f)
{
    if (!f->a[2]) { f->h->skipped++; return; }
    float sz[2] = { -1.0f, -1.0f };
    rf_measure((const char *)(uintptr_t)f->a[0], (const rbmfont *)(uintptr_t)f->a[1], sz);
    f->h->compared++;
    if (memcmp(sz, (void *)(uintptr_t)f->a[2], 8))
        diverged(f->h, "'%s': retail %g x %g port %g x %g", (const char *)(uintptr_t)f->a[0], ((float *)(uintptr_t)f->a[2])[0], ((float *)(uintptr_t)f->a[2])[1],
                 sz[0], sz[1]);
}
static void rep_rf_measure(hframe *f) { rf_measure((const char *)(uintptr_t)f->a[0], (const rbmfont *)(uintptr_t)f->a[1], (float *)(uintptr_t)f->a[2]); }
static void rep_rf_draw(hframe *f)
{
    rf_draw((const char *)(uintptr_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2], arg_f32(f, 3), arg_f32(f, 4), f->a[5],
            (const rbmfont *)(uintptr_t)f->a[6], (float *)(uintptr_t)f->a[7], (int32_t)f->a[8], arg_f32(f, 9));
}
static void post_rf_sys_measure(hframe *f)
{
    if (!f->a[1]) { f->h->skipped++; return; }
    float sz[2] = { -1.0f, -1.0f };
    rf_sys_measure((const char *)(uintptr_t)f->a[0], sz);
    f->h->compared++;
    if (memcmp(sz, (void *)(uintptr_t)f->a[1], 8))
        diverged(f->h, "'%s': retail %g x %g port %g x %g", (const char *)(uintptr_t)f->a[0], ((float *)(uintptr_t)f->a[1])[0], ((float *)(uintptr_t)f->a[1])[1],
                 sz[0], sz[1]);
}
static void rep_rf_sys_measure(hframe *f) { rf_sys_measure((const char *)(uintptr_t)f->a[0], (float *)(uintptr_t)f->a[1]); }
static void post_rs_color_mul(hframe *f)
{
    uint32_t r = rs_color_mul(f->a[0], f->a[1]);
    f->h->compared++;
    if (r != f->r_eax) diverged(f->h, "%08x * %08x: retail %08x port %08x", f->a[0], f->a[1], f->r_eax, r);
}
static void rep_rs_color_mul(hframe *f) { f->r_eax = rs_color_mul(f->a[0], f->a[1]); }
static void post_str_subst_find(hframe *f)
{
    const str_subst *r = str_subst_find((const char *)(uintptr_t)f->a[0], (int32_t)f->a[1]);
    f->h->compared++;
    if ((uint32_t)(uintptr_t)r != f->r_eax) diverged(f->h, "'%.16s' n %d: retail %08x port %08x", (const char *)(uintptr_t)f->a[0], (int)f->a[1], f->r_eax, (uint32_t)(uintptr_t)r);
}
static void rep_str_subst_find(hframe *f) { f->r_eax = (uint32_t)(uintptr_t)str_subst_find((const char *)(uintptr_t)f->a[0], (int32_t)f->a[1]); }
/* buf: [the bytes before | the port's copy], n = max(strlen + 1, cap) (cap ≤ 4096) */
static void pre_str_subst_apply(hframe *f)
{
    size_t len = strlen((const char *)(uintptr_t)f->a[0]) + 1, n = f->a[1] > len ? f->a[1] : len;
    if (f->a[1] > 4096 || !(f->buf = malloc(2 * n))) return;
    memcpy(f->buf, (void *)(uintptr_t)f->a[0], n);
    f->n = n;
}
static long g_subst[2];   /* str_subst_apply: calls with the table on, strings changed */
static void post_str_subst_apply(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    char *c = (char *)f->buf + f->n;
    memcpy(c, f->buf, f->n);
    int r = str_subst_apply(c, f->a[1]);
    g_subst[0] += g_str_substs->on != 0; g_subst[1] += memcmp(f->buf, c, f->n) != 0;
    f->h->compared++;
    if ((uint32_t)r != (f->r_eax & 0xff) || memcmp(c, (void *)(uintptr_t)f->a[0], f->n))
        diverged(f->h, "'%s' cap %u: retail %u '%s' port %d '%s'", (const char *)f->buf, f->a[1], f->r_eax & 0xff, (const char *)(uintptr_t)f->a[0], r, c);
}
static void rep_str_subst_apply(hframe *f)
{
    int r = str_subst_apply((char *)(uintptr_t)f->a[0], f->a[1]);
    f->r_eax = (f->r_eax & ~0xffu) | (uint32_t)r;
}
static void rep_rf_sys_draw(hframe *f)
{
    rf_sys_draw((const char *)(uintptr_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2], arg_f32(f, 3), arg_f32(f, 4), f->a[5], (float *)(uintptr_t)f->a[6]);
}
/* ---- the pause menu's draw (src/rmenu.c; the slot grids 0x558738.. bound): the drawers call Direct3D through
 * the channel — replace only; the icon getters are pure ---- */
static void post_rm_flag_group(hframe *f)
{
    int r = rm_flag_group((int32_t)f->a[0]);
    f->h->compared++;
    if ((uint32_t)r != (f->r_eax & 0xff)) diverged(f->h, "group %d: retail %u port %d", (int)f->a[0], f->r_eax & 0xff, r);
}
static void rep_rm_flag_group(hframe *f) { f->r_eax = (f->a[0] & ~0xffu) | (uint32_t)rm_flag_group((int32_t)f->a[0]); }
/* buf: s before (0x34) */
static void pre_ps_equip_fx(hframe *f) { if ((f->buf = malloc(sizeof(pstats)))) memcpy(f->buf, (void *)(uintptr_t)f->a[0], sizeof(pstats)); }
static long g_psfx[3];   /* ps_equip_fx: calls with a sword / armor / shield worn… (shadow) */
static void post_ps_equip_fx(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    pstats s;
    pequip_fx fx;
    memcpy(&s, f->buf, sizeof s);
    ps_equip_fx(&s, (const pequip *)(uintptr_t)f->a[1], &fx);
    g_psfx[0] += g_ps->sword != -1; g_psfx[1] += g_ps->armor != -1; g_psfx[2] += g_ps->shield != -1;
    f->h->compared++;
    if (memcmp(&s, (void *)(uintptr_t)f->a[0], sizeof s) || memcmp(&fx, (void *)(uintptr_t)f->a[2], sizeof fx))
        diverged(f->h, "worn %d/%d/%d nacc %d: max_hp retail %g port %g, str %g/%g, def %g/%g, flags %x/%x", g_ps->sword, g_ps->armor, g_ps->shield, g_ps->nacc,
                 ((pstats *)(uintptr_t)f->a[0])->max_hp, s.max_hp, ((pstats *)(uintptr_t)f->a[0])->str, s.str, ((pstats *)(uintptr_t)f->a[0])->def, s.def,
                 ((pequip_fx *)(uintptr_t)f->a[2])->flags, fx.flags);
}
static void rep_ps_equip_fx(hframe *f) { ps_equip_fx((pstats *)(uintptr_t)f->a[0], (const pequip *)(uintptr_t)f->a[1], (pequip_fx *)(uintptr_t)f->a[2]); }
static void post_ps_stats_with(hframe *f)
{
    pstats s;
    pequip_fx fx;
    ps_stats_with(&s, (const pequip *)(uintptr_t)f->a[1], &fx);
    f->h->compared++;
    if (memcmp(&s, (void *)(uintptr_t)f->a[0], sizeof s) || memcmp(&fx, (void *)(uintptr_t)f->a[2], sizeof fx))
        diverged(f->h, "worn %d/%d/%d: max_hp retail %g port %g, str %g/%g, def %g/%g", g_ps->sword, g_ps->armor, g_ps->shield,
                 ((pstats *)(uintptr_t)f->a[0])->max_hp, s.max_hp, ((pstats *)(uintptr_t)f->a[0])->str, s.str, ((pstats *)(uintptr_t)f->a[0])->def, s.def);
}
static void rep_ps_stats_with(hframe *f) { ps_stats_with((pstats *)(uintptr_t)f->a[0], (const pequip *)(uintptr_t)f->a[1], (pequip_fx *)(uintptr_t)f->a[2]); }
static void pre_rs_ch_uv(hframe *f) { if ((f->buf = malloc(sizeof(rchannel)))) memcpy(f->buf, (void *)(uintptr_t)f->ecx, sizeof(rchannel)); }
static void post_rs_ch_uv(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rchannel c;
    memcpy(&c, f->buf, sizeof c);
    rs_channel_uv(&c, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3));
    f->h->compared++;
    if (memcmp(&c, (void *)(uintptr_t)f->ecx, sizeof c)) diverged(f->h, "%08x (%g, %g, %g, %g)", f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3));
}
static void rep_rs_ch_uv(hframe *f) { rs_channel_uv((rchannel *)(uintptr_t)f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3)); }
static long g_rsq[2];   /* rs_quad: calls, fitted (an anchor, aspect != 1) */
static void post_rs_quad(hframe *f)
{
    rtlvert1 q[4];
    rs_quad(q, (const float *)(uintptr_t)f->a[1], f->a[2], (const float *)(uintptr_t)f->a[3], (int32_t)f->a[4], (int32_t)f->a[5]);
    g_rsq[0]++; g_rsq[1] += (f->a[4] && f->a[4] != 573 && g_rd->cfg.aspect[0] != 1.0) || (f->a[5] && f->a[5] != 573 && g_rd->cfg.aspect[1] != 1.0);
    f->h->compared++;
    if (memcmp(q, (void *)(uintptr_t)f->a[0], sizeof q) || f->r_eax != f->a[0]) {
        const float *r = (const float *)(uintptr_t)f->a[1], *rv = (const float *)(uintptr_t)f->a[0], *pv = (const float *)q;
        diverged(f->h, "rect %g %g %g %g anchors %d %d: v0 retail %g %g port %g %g, v3 retail %g %g port %g %g", r[0], r[1], r[2], r[3],
                 (int)f->a[4], (int)f->a[5], rv[0], rv[1], pv[0], pv[1], rv[21], rv[22], pv[21], pv[22]);
    }
}
static void rep_rs_quad(hframe *f)
{
    f->r_eax = (uint32_t)(uintptr_t)rs_quad((rtlvert1 *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1], f->a[2],
                                            (const float *)(uintptr_t)f->a[3], (int32_t)f->a[4], (int32_t)f->a[5]);
}
static void pre_rs_ch_any(hframe *f) { if ((f->buf = malloc(sizeof(rchannel)))) memcpy(f->buf, (void *)(uintptr_t)f->ecx, sizeof(rchannel)); }
static void post_rs_ch_any(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rchannel c;
    uint32_t r;
    memcpy(&c, f->buf, sizeof c);
    switch (f->h - H) {
    case H_RS_CH_RESET: r = rs_channel_reset(&c) == &c ? f->ecx : 0; break;
    case H_RS_CH_TEX: r = (uint32_t)(uintptr_t)rs_channel_tex(&c, (IDirect3DBaseTexture9 *)(uintptr_t)f->a[0]); break;
    case H_RS_CH_TEXT: r = rs_channel_text(&c, (const char *)(uintptr_t)f->a[0], f->a[1]) == &c.line ? f->ecx + 0x68 : 0; break;
    case H_RS_CH_TEX_ID: r = rs_channel_tex_id(&c, f->a[0]); break;
    default: r = rs_channel_mode(&c, f->a[0]); break;
    }
    f->h->compared++;
    if (r != f->r_eax || memcmp(&c, (void *)(uintptr_t)f->ecx, sizeof c)) diverged(f->h, "%08x arg %08x: retail eax %08x port %08x", f->ecx, f->a[0], f->r_eax, r);
}
static void rep_rs_ch_any(hframe *f)
{
    rchannel *c = (rchannel *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_RS_CH_RESET: rs_channel_reset(c); f->r_eax = f->ecx; break;
    case H_RS_CH_TEX: f->r_eax = (uint32_t)(uintptr_t)rs_channel_tex(c, (IDirect3DBaseTexture9 *)(uintptr_t)f->a[0]); break;
    case H_RS_CH_TEXT: f->r_eax = (uint32_t)(uintptr_t)rs_channel_text(c, (const char *)(uintptr_t)f->a[0], f->a[1]); break;
    case H_RS_CH_TEX_ID: f->r_eax = rs_channel_tex_id(c, f->a[0]); break;
    default: f->r_eax = rs_channel_mode(c, f->a[0]); break;
    }
}
static void rep_hud_text(hframe *f)
{
    hud_text((const char *)(uintptr_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2], arg_f32(f, 3), arg_f32(f, 4), f->a[5], (float *)(uintptr_t)f->a[6],
             arg_f32(f, 7));
}
static long g_hudt[2];   /* hud_time: frames / ms */
static void rep_hud_time(hframe *f)
{
    g_hudt[f->a[4] ? 0 : 1]++;
    f->r_st0 = hud_time(f->a[0], arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3), (int32_t)f->a[4]);
}
static long g_hudd[4];   /* hud_draw: calls, drawn (not hidden), the item icon, time attack */
static void rep_hud_draw(hframe *f)
{
    g_hudd[0]++;
    if (!*g_hud.hidden_a && !*g_hud.hidden_b) {
        g_hudd[1]++;
        int32_t id = g_ps->equip.active;
        g_hudd[2] += *g_ps_catastrophe <= 0 && id != -1 && g_ps->count[id] >= 0;
        g_hudd[3] += *g_hud.ta_on && *g_hud.ta_hold <= 0;
    }
    hud_draw((rhud *)(uintptr_t)f->ecx, (d3dvbuf *)(uintptr_t)f->a[0]);
}
static long g_rmm[8];   /* rm_menu_draw by open tab (7: other) */
static void rep_rm_menu(hframe *f)
{
    uint32_t t = (uint32_t)*(int32_t *)(g_rm_menu + RM_TABS + 8);
    g_rmm[t < 7 ? t : 7]++;
    rm_menu_draw((void *)(uintptr_t)f->a[0], (const void *)(uintptr_t)f->a[1]);
}
static void rep_rm_stats(hframe *f)
{
    void *p = (void *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_RM_STATS: { pstats s; memcpy(&s, f->a, sizeof s); rm_stats_panel(p, &s); break; }
    case H_RM_STATS_PREVIEW: rm_stats_preview(p, (int32_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2]); break;
    default: rm_stats_preview_equip(p, (int32_t)f->a[0], (int32_t)f->a[1]); break;
    }
}
/* buf: the channel before */
static void pre_rs_ch_rect(hframe *f) { if ((f->buf = malloc(sizeof(rchannel)))) memcpy(f->buf, (void *)(uintptr_t)f->ecx, sizeof(rchannel)); }
static void post_rs_ch_rect(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rchannel c;
    memcpy(&c, f->buf, sizeof c);
    int32_t r = rs_channel_rect(&c, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3), (int32_t)f->a[4], (int32_t)f->a[5]);
    f->h->compared++;
    if ((uint32_t)r != f->r_eax || memcmp(&c, (void *)(uintptr_t)f->ecx, sizeof c))
        diverged(f->h, "%08x (%g, %g, %g, %g): retail %u port %d", f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3), f->r_eax, r);
}
static void rep_rs_ch_rect(hframe *f)
{
    f->r_eax = (uint32_t)rs_channel_rect((rchannel *)(uintptr_t)f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3), (int32_t)f->a[4],
                                         (int32_t)f->a[5]);
}
static void rep_rs_ch_colors(hframe *f) { f->r_eax = rs_channel_colors((rchannel *)(uintptr_t)f->ecx, f->a[0], f->a[1]); }
static void rep_rs_ch_fade(hframe *f) { f->r_eax = rs_channel_fade((rchannel *)(uintptr_t)f->ecx, f->a[0], f->a[1], arg_f32(f, 2)); }
static long g_rmfp[4];   /* rm_flags_panel: calls, body shown, … in state 3, in state 4 */
static long g_rmib[5];   /* rm_infobar_draw: calls, box shown, price, "G", top / bottom */
static void rep_rm(hframe *f)
{
    void *p = (void *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_RM_PANEL2: rm_panel_2rows(p); break;
    case H_RM_PANEL3A: rm_panel_3rows_a(p); break;
    case H_RM_PANEL3B: rm_panel_3rows_b(p); break;
    case H_RM_GRID20: rm_grid20(p); break;
    case H_RM_GRID9: rm_grid9(p); break;
    case H_RM_GRID8: rm_grid8(p); break;
    case H_RM_GRID15: rm_grid15(p); break;
    case H_RM_GAUGE: rm_gauge(p); break;
    case H_RM_PAIR: rm_pair(p); break;
    case H_RM_STATUS: rm_status(p); break;
    case H_RM_CGRID12: rm_cgrid12(p); break;
    case H_RM_CGRID32: rm_cgrid32(p); break;
    case H_RM_CGRID24: rm_cgrid24(p); break;
    case H_RM_SAVE_LIST: rm_save_list(p); break;
    case H_RM_FLAGS_PANEL: {
        int32_t st = *(int32_t *)p;
        int body = (((rchannel *)((uint8_t *)p + 0x2c0))->diffuse & 0xff000000u) != 0;
        g_rmfp[0]++; g_rmfp[1] += body; g_rmfp[2] += body && st == 3; g_rmfp[3] += body && st == 4;
        rm_flags_panel(p);
        break;
    }
    case H_RM_INFOBAR: {
        const rm_infobar *b = p;
        int on = (b->box.diffuse & 0xff000000u) != 0;
        g_rmib[0]++; g_rmib[1] += on; g_rmib[2] += on && b->price[0]; g_rmib[3] += on && b->price[0] && strcmp(b->price, "Priceless");
        g_rmib[4] += on && b->top[0];
        rm_infobar_draw(p);
        break;
    }
    default: rm_tabs(p); break;
    }
}
static int32_t port_icon(hframe *f)
{
    const int32_t *sel = (const int32_t *)(uintptr_t)f->ecx;
    return f->h == &H[H_RM_ICON15] ? rm_icon15(sel) : rm_icon20(sel);
}
static void post_rm_icon(hframe *f)
{
    int32_t r = port_icon(f);
    f->h->compared++;
    if ((uint32_t)r != f->r_eax) diverged(f->h, "sel %d %d: retail %d port %d", G32(f->ecx), G32(f->ecx + 4), (int)f->r_eax, r);
}
static void rep_rm_icon(hframe *f) { f->r_eax = (uint32_t)port_icon(f); }

static void post_ps_item_price(hframe *f)
{
    int32_t r = ps_item_price((int32_t)f->a[0]);
    f->h->compared++;
    if ((uint32_t)r != f->r_eax) diverged(f->h, "item %d: retail %d port %d", (int)f->a[0], (int)f->r_eax, r);
}
static void rep_ps_item_price(hframe *f) { f->r_eax = (uint32_t)ps_item_price((int32_t)f->a[0]); }
static long g_shl[3];   /* sh_list: calls, rows, sold-out rows */
static long g_shq[2];   /* sh_qty: calls shown, the box shown */
static void rep_sh(hframe *f)
{
    void *p = (void *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_SH_CGRID12: sh_cgrid12(p); break;
    case H_SH_CGRID4: sh_cgrid4(p); break;
    case H_SH_LIST: {
        int32_t first = *(int32_t *)((uint8_t *)p + 0x1328), rows = *(int32_t *)((uint8_t *)p + 0x1330);
        const sh_entry *e = (const sh_entry *)((uint8_t *)p + 0xe28);
        g_shl[0]++;
        for (int32_t i = 0; i < rows; i++) { g_shl[1]++; g_shl[2] += e[first + i].stock == 0; }
        sh_list(p);
        break;
    }
    case H_SH_PANEL: sh_panel(p); break;
    case H_SH_PANEL2: sh_panel2(p); break;
    case H_SH_QTY: {
        int on = (((rchannel *)((uint8_t *)p + 8))->diffuse & 0xff000000u) != 0;
        g_shq[0] += on; g_shq[1] += on && (((rchannel *)((uint8_t *)p + 0x160))->diffuse & 0xff000000u);
        sh_qty(p);
        break;
    }
    case H_SH_UPGRADE: sh_upgrade(p); break;
    case H_SH_UPANEL: sh_upanel(p); break;
    default: sh_uresult(p); break;
    }
}
static long g_shd[3];   /* sh_draw: the item shop, Catastrophe, the upgrade window */
static void rep_sh_draw(hframe *f)
{
    const uint8_t *wnd = (const uint8_t *)(uintptr_t)f->a[1];
    if (*(const int32_t *)(wnd + 0x164)) { g_shd[0]++; g_shd[1] += *g_ps_catastrophe > 0; }
    else g_shd[2]++;
    sh_draw((void *)(uintptr_t)f->a[0], wnd);
}

static void rep_rs_vb_quads_vs3(hframe *f) { f->r_eax = A(rs_bind_vb_quads_vs3()); }
static void rep_vb_put2(hframe *f)
{
    f->r_eax = d3dvbuf_put2((d3dvbuf *)(uintptr_t)f->ecx, (const void *)(uintptr_t)f->a[0], f->a[1], (uint32_t *)(uintptr_t)f->a[2]);
}
static long g_hq[6];   /* hud_quads: calls (shown), HP trail, ring quads, the sword icon, lifted, Catastrophe */
static long g_ht[5];   /* hud_task: calls, the gauge (both objects on), the player's quads, the bar, frames with ring quads */
static void rep_hud(hframe *f)
{
    rhud *h = (rhud *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_HUD_QUADS:
        if (!*g_hud.hidden_a && !*g_hud.hidden_b) {
            g_hq[0]++; g_hq[1] += h->hp_trail != h->hp;
            for (int i = 0; i < 3; i++) g_hq[2] += g_hud.ring[i] != 0;
            g_hq[3] += g_ps->count[g_ps->sword] > -1;
            g_hq[4] += *g_hud.lift == 1 || g_hud.objs[2].on; g_hq[5] += *g_ps_catastrophe > 0;
        }
        hud_quads(h, (rtlvert1 *)(uintptr_t)f->a[0], (int32_t *)(uintptr_t)f->a[1]);
        break;
    case H_HUD_GAUGE: hud_gauge(h, (rtlvert1 *)(uintptr_t)f->a[0], (int32_t *)(uintptr_t)f->a[1]); break;
    case H_HUD_BAR: hud_bar(h); break;
    default: {
        const rhud *o = g_hud.objs;
        g_ht[0]++; g_ht[1] += o[0].on && o[1].on; g_ht[2] += o[0].on != 0; g_ht[3] += o[2].on != 0;
        g_ht[4] += o[0].on && !*g_hud.hidden_a && !*g_hud.hidden_b && (g_hud.ring[0] || g_hud.ring[1] || g_hud.ring[2]);
        hud_task((void *)(uintptr_t)f->a[0], f->a[1]);
        break;
    }
    }
}

static long g_cred;   /* credits_draw: calls with the roll on */
static void rep_credits_draw(hframe *f) { (void)f; g_cred += *g_credits_on != 0; credits_draw(); }

/* the boss / effect / sky draw callbacks (entry hooks: reached through draw records) and their helpers */
static long g_glw[3];   /* rs_upload_glow: zero, above 1, other */
static void rep_rs_glow(hframe *f)
{
    float s; memcpy(&s, &f->a[0], 4);
    g_glw[s == 0.0 ? 0 : s > 1.0 ? 1 : 2]++;
    f->r_eax = (uint32_t)rs_upload_glow(s);
}
static void rep_rs_vb_tris_vs17(hframe *f) { f->r_eax = A(rs_bind_vb_tris_vs17()); }
static long g_b1d[4];   /* boss1_draw: calls, glow, flat glow, DP3Bump */
static void rep_boss1_draw(hframe *f)
{
    rboss1 *b = (rboss1 *)(uintptr_t)f->a[1];
    g_b1d[0]++; g_b1d[1] += !(0.0 == b->glow); g_b1d[2] += 0.0 != b->glow_flat; g_b1d[3] += *g_dp3bump != 0;
    boss1_draw((drawrec *)(uintptr_t)f->a[0], b);
}
static long g_fxs[3];   /* fx_spin_draw: calls, fading (≤ 10), opaque */
static void rep_fx_spin(hframe *f)
{
    rfx_spin *e = (rfx_spin *)(uintptr_t)f->a[1];
    g_fxs[0]++; g_fxs[e->fade <= 10 ? 1 : 2]++;
    fx_spin_draw((drawrec *)(uintptr_t)f->a[0], e);
}
static long g_fxr[3];   /* fx_ribbon_draw: calls, segments, alpha >= 1 (saturated) */
static void rep_fx_ribbon(hframe *f)
{
    rfx_ribbon *e = (rfx_ribbon *)(uintptr_t)f->a[1];
    g_fxr[0]++; g_fxr[1] += e->n; g_fxr[2] += e->alpha >= 1.0f;
    fx_ribbon_draw((drawrec *)(uintptr_t)f->a[0], e);
}
static long g_sky;
static void rep_sky_draw(hframe *f) { g_sky++; sky_draw((drawrec *)(uintptr_t)f->a[0], (rsky *)(uintptr_t)f->a[1]); }
static long g_skyu;
static long g_ppu;
static void rep_popup_update(hframe *f) { g_ppu++; popup_update((rpopup *)(uintptr_t)f->ecx); }
static void rep_effect_update(hframe *f) { g_efg[1]++; gc_push(GC_EFFECT, f->esp); effect_update((geffect *)(uintptr_t)f->ecx); gc_pop(); }
static void rep_sky_update(hframe *f) { g_skyu++; sky_update((rsky *)(uintptr_t)f->ecx); }
static long g_pose[3];   /* anim_pose (hooked calls): calls, tracks sampled, blended (blend != 0) */
static void rep_anim_pose(hframe *f)
{
    rmesh_ctx *m = (rmesh_ctx *)(uintptr_t)f->ecx;
    float t, blend; memcpy(&t, &f->a[2], 4); memcpy(&blend, &f->a[5], 4);
    g_pose[0]++; g_pose[1] += m->ntracks; g_pose[2] += blend != 0.0f;
    anim_pose(m, (const D3DMATRIX *)(uintptr_t)f->a[0], (const D3DMATRIX *)(uintptr_t)f->a[1], t, (int32_t)f->a[3], (int32_t)f->a[4], blend);
}
/* actor_draw: models (no context), uv scrolled, model 0xAB, strips, camera-facing, world quads, untextured, kind 0 */
static long g_act[9];
static void rep_actor_draw(hframe *f)
{
    ractor *a = (ractor *)(uintptr_t)f->a[1];
    const ractor_def *d = a->spr.def;
    if (d->flags & 0x200) {
        rmesh_ctx *m = g_models[d->model];
        g_act[m ? 0 : 1]++;
        if (m) {
            const float u = a->spr.uv_scroll[0] + d->frame[a->spr.frame][0], v = a->spr.uv_scroll[1] + d->frame[a->spr.frame][1];
            uint32_t ub, vb; memcpy(&ub, &u, 4); memcpy(&vb, &v, 4);
            g_act[2] += (ub | vb) != 0; g_act[3] += d->model == 0xab;
        }
    } else if (!d->ntex) g_act[7]++;
    else if (!(d->flags & 7)) g_act[8]++;
    else g_act[d->flags & 8 ? 4 : d->flags & 0x100 ? 5 : 6]++;
    actor_draw_cb((drawrec *)(uintptr_t)f->a[0], a);
}
static long g_b1p;
static long g_pop[4];   /* popup_draw: calls, pairs by branch: sine, flat, cosine */
static void rep_popup(hframe *f)
{
    rpopup *w = (rpopup *)(uintptr_t)f->a[1];
    g_pop[0]++;
    float t = w->t; const float len = (uint32_t)(w->n + 30);
    for (uint32_t k = 0; k < w->n >> 1; k++, t = t - 2.0) g_pop[!(t < 16.0f) ? (t >= len ? 3 : 2) : 1]++;
    popup_draw((drawrec *)(uintptr_t)f->a[0], w);
}
static long g_bill[4];   /* fx_bill_draw: near, far dimmed, far lit; shadows */
static void rep_fx_bill(hframe *f)
{
    rfx_bill *b = (rfx_bill *)(uintptr_t)f->a[1];
    if (f->h == &H[H_FX_BILL_SHADOW]) { g_bill[3]++; fx_bill_shadow_draw((drawrec *)(uintptr_t)f->a[0], b); return; }
    g_bill[!b->back ? 0 : b->lit != 1 ? 1 : 2]++;
    fx_bill_draw((drawrec *)(uintptr_t)f->a[0], b);
}
static long g_tprev, g_flash[2];   /* title_preview_draw calls; flash_draw calls, with a texture bound before */
static void rep_title_preview(hframe *f) { g_tprev++; title_preview_draw((void *)(uintptr_t)f->a[0], (const rtitle_load *)(uintptr_t)f->a[1]); }
static void rep_flash(hframe *f) { g_flash[0]++; g_flash[1] += g_rs->tex[0] != 0; flash_draw((drawrec *)(uintptr_t)f->a[0], (rflash *)(uintptr_t)f->a[1]); }
static long g_ban[5];   /* banner_draw: fading in, opaque, fading out; alt; x fitted */
static void rep_banner(hframe *f)
{
    rbanner *b = (rbanner *)(uintptr_t)f->a[1];
    g_ban[b->count <= 45 ? 2 : b->count >= 105 ? 0 : 1]++; g_ban[3] += b->alt != 0; g_ban[4] += rs_aspect_x(0) != 1.0;
    banner_draw((void *)(uintptr_t)f->a[0], b);
}
static long g_loc[5];   /* locus_trail: calls, no frames, blended (f != 0), colours rewritten; dimmed (locus_draw) */
static void rep_locus(hframe *f)
{
    if (f->h == &H[H_LOCUS_TRAIL]) {
        ritem52 *it = (ritem52 *)(uintptr_t)f->ecx;
        float fr, a, sc; memcpy(&fr, &f->a[0], 4); memcpy(&a, &f->a[2], 4); memcpy(&sc, &f->a[3], 4);
        locus_trail(it, fr, (IDirect3DBaseTexture9 *)(uintptr_t)f->a[1], a, sc, f->a[4]);
        return;
    }
    rlocus *o = (rlocus *)(uintptr_t)f->a[1];
    ritem52 *it = &g_items52[o->item];
    g_loc[0]++; g_loc[1] += it->nframes == 0; g_loc[4] += *g_map_z == 1;
    if (it->nframes) { const float fl = floor(o->frame); g_loc[2] += o->frame - (int32_t)fl != 0.0f; }
    locus_draw((drawrec *)(uintptr_t)f->a[0], o);
}
static long g_dlg[7];   /* dialog_draw: calls, frameless, icon (drawn), cue, choices dimmed frames, cursor; cue (hooked: 0x49e040's) */
static void rep_dialog(hframe *f)
{
    if (f->h == &H[H_DIALOG_CUE]) {
        float x, y; memcpy(&x, &f->a[2], 4); memcpy(&y, &f->a[3], 4);
        g_dlg[6]++;
        dialog_cue_draw((int32_t)f->a[0], f->a[1], x, y, (uint8_t)f->a[4]);
        return;
    }
    rdialog *w = (rdialog *)(uintptr_t)f->a[1];
    g_dlg[0]++; g_dlg[1] += w->frameless != 0; g_dlg[2] += w->icon != -1 && w->icon != 0xff;
    g_dlg[3] += w->icon != -1 && w->focus && w->cue_t;
    const int choosing = !w->no_select && w->revealed && w->input;
    g_dlg[4] += choosing && w->line[1].str[0]; g_dlg[5] += choosing;
    dialog_draw((drawrec *)(uintptr_t)f->a[0], w);
}
static long g_rip[4];   /* particles_draw: calls, ripples, fading (age >= 35), oriented */
static void rep_ripples(hframe *f)
{
    g_rip[0]++;
    const gpool *pool = &g_gobj.pool[GP_RIPPLES];
    for (uint32_t i = 0; i < pool->n; i++) {
        const rparticle *p = pool->live[i];
        g_rip[1]++; g_rip[2] += 35.0f <= p->age; g_rip[3] += p->oriented != 0;
    }
    particles_draw((drawrec *)(uintptr_t)f->a[0], (void *)(uintptr_t)f->a[1]);
}
/* the vector helpers (src/rgoxx.c; pure, st0 the float result; normalize may run in place): pre keeps the source */
static void pre_vec3(hframe *f) { memcpy(f->aux, (const void *)(uintptr_t)(f->h == &H[H_VEC3_NORM] ? f->a[1] : f->a[0]), 12); }
static void post_vec3(hframe *f)
{
    float src[3], out[3];
    memcpy(src, f->aux, 12);
    f->h->compared++;
    if (f->h == &H[H_VEC3_NORM]) {
        double r = vec3_normalize(out, src);
        if (memcmp(&r, &f->r_st0, 8) || memcmp(out, (const void *)(uintptr_t)f->a[0], 12))
            diverged(f->h, "(%08x %08x %08x): retail %.9g, port %.9g", f->aux[0], f->aux[1], f->aux[2], f->r_st0, r);
    } else {
        double r = vec3_length(src);
        if (memcmp(&r, &f->r_st0, 8)) diverged(f->h, "(%08x %08x %08x): retail %.9g, port %.9g", f->aux[0], f->aux[1], f->aux[2], f->r_st0, r);
    }
}
static void rep_vec3(hframe *f)
{
    if (f->h == &H[H_VEC3_NORM]) f->r_st0 = vec3_normalize((float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1]);
    else f->r_st0 = vec3_length((const float *)(uintptr_t)f->a[0]);
}
static long g_gx[4];   /* goxx: trails, fading; flares, drawn (a > 0) */
static void rep_goxx(hframe *f)
{
    if (f->h == &H[H_GOXX_TRAIL]) {
        goxx_trail *o = (goxx_trail *)(uintptr_t)f->a[1];
        g_gx[0]++; g_gx[1] += o->t > o->end - 20.0;
        goxx_trail_draw((drawrec *)(uintptr_t)f->a[0], o);
    } else {
        g_gx[2]++;
        goxx_flare_draw((drawrec *)(uintptr_t)f->a[0], (goxx_flare *)(uintptr_t)f->a[1]);
    }
}
static long g_fxp[5];   /* fx_particle_draw: phases 0 / 1 / 2, yawed, additive */
static void rep_fx_particle(hframe *f)
{
    rfx_particle *p = (rfx_particle *)(uintptr_t)f->a[1];
    g_fxp[!(p->k1 > p->t) ? (!(p->k2 > p->t) ? 2 : 1) : 0]++; g_fxp[3] += p->yawed != 0; g_fxp[4] += (p->mode & 0x80) != 0;
    fx_particle_draw((drawrec *)(uintptr_t)f->a[0], p);
}
static void rep_boss1_part(hframe *f) { g_b1p++; boss1_part_draw((drawrec *)(uintptr_t)f->a[0], (rboss1 *)(uintptr_t)f->a[1]); }

static long g_pic[4];   /* pic_draw: calls, textured, fitted (not 4:3), pillar-box names */
static char g_pic_names[16][16]; static long g_pic_name_n[16]; static int g_pic_nn;
static void rep_pic_draw(hframe *f)
{
    const rpicture *p = (const rpicture *)(uintptr_t)f->a[1];
    g_pic[0]++;
    if (p->tex) {
        g_pic[1]++;
        if (rs_aspect_x(0) != 1.0) g_pic[2]++;
        int k = 0;
        while (k < g_pic_nn && strncmp(g_pic_names[k], p->name, 15)) k++;
        if (k == g_pic_nn && k < 16) { snprintf(g_pic_names[k], 16, "%s", p->name); g_pic_nn++; }
        if (k < 16) g_pic_name_n[k]++;
    }
    pic_draw((void *)(uintptr_t)f->a[0], p);
}

/* approach: aux[0] = *v before */
static void pre_approach(hframe *f) { f->aux[0] = G32(f->a[0]); }
static long g_appr[3];   /* approach (shadow): calls moving up, down, already there */
static void post_approach(hframe *f)
{
    float v;
    memcpy(&v, &f->aux[0], 4);
    const float t = arg_f32(f, 1);
    g_appr[t == v ? 2 : v < t ? 0 : 1]++;
    uint8_t r = approach(&v, t, arg_f32(f, 2));
    uint32_t vb;
    memcpy(&vb, &v, 4);
    f->h->compared++;
    if (r != (f->r_eax & 0xff) || vb != G32(f->a[0]))
        diverged(f->h, "%08x: %08x → target %g step %g: retail %08x al %u, port %08x al %u", f->a[0], f->aux[0], t, arg_f32(f, 2), G32(f->a[0]), f->r_eax & 0xff, vb, r);
}
static void rep_approach(hframe *f) { f->r_eax = (f->eax & ~0xffu) | approach((float *)(uintptr_t)f->a[0], arg_f32(f, 1), arg_f32(f, 2)); }
static void post_fmt_time(hframe *f)
{
    char buf[64];
    fmt_time(buf, f->a[1]);
    f->h->compared++;
    if (strcmp(buf, (const char *)(uintptr_t)f->a[0])) diverged(f->h, "%u ms: retail '%s' port '%s'", f->a[1], (const char *)(uintptr_t)f->a[0], buf);
}
static void rep_fmt_time(hframe *f) { fmt_time((char *)(uintptr_t)f->a[0], f->a[1]); }
static long g_ttl[4];   /* title_draw: calls, wide, the second overlay (gated), the ranking */
static void rep_title(hframe *f)
{
    if (f->h == &H[H_TITLE_RANK]) { title_rank((const void *)(uintptr_t)f->ecx); return; }
    const rtitle_fx *fx = g_title.fx;
    g_ttl[0]++; g_ttl[1] += rs_aspect_x(0) != 1.0;
    gc_push(GC_TITLE, f->esp);
    title_draw((void *)(uintptr_t)f->a[0], (const void *)(uintptr_t)f->a[1]);
    gc_pop();
    g_ttl[2] += 0.0 != fx->extra; g_ttl[3] += 0.0 != fx->rank;
}

/* ---- the sprite-animation layer (src/ani.c, src/rani.c, src/image.c) and GoWndText's draw (src/rwndtext.c) ----
 * ani_get replaces (its load through the retail call gate b_ani_load: retail's file layer — the zlib statics, the
 * CRT heap — keeps loading); ani_load shadows on a private copy: the port's own unpack (nnk_open / nnk_read on
 * retail's VFS, the read counter restored) into a private scratch block and host heap, the bytes and the table
 * compared. The lookups are pure (shadow + replace); the textures call Direct3D (replace only); the RLE decoders
 * shadow into a copy of the view's rows (+ a sentinel tail: no write past the view) and replace. */
static long g_ag[2];     /* ani_get: calls, loads */
static void rep_ani_get(hframe *f)
{
    g_ag[0]++; g_ag[1] += !g_ani.tab[(int32_t)f->a[0]].data;
    gc_push(GC_ANI, f->esp);
    f->r_eax = A(ani_get((int32_t)f->a[0]));
    gc_pop();
}
static void pre_ani_load(hframe *f) { memcpy(f->aux, (const void *)(uintptr_t)f->ecx, sizeof(ani_file)); }
static uint8_t *g_ld_scratch; static uint32_t g_ld_n;
static void *ld_new(uint32_t n) { g_ld_n = n; return malloc(n ? n : 1); }
static long g_ald[3];    /* ani_load (shadow): loads, failed, palettes converted */
static void post_ani_load(hframe *f)
{
    const ani_file *rf = (const ani_file *)(uintptr_t)f->ecx;
    ani_file pf;
    memcpy(&pf, f->aux, sizeof pf);
    if (!g_ld_scratch && !(g_ld_scratch = VirtualAlloc(NULL, 16u << 20, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))) { f->h->skipped++; return; }
    const system_refs s0 = g_system; const ani_calls ac0 = g_ani_calls; const unpack_ld_calls uc0 = g_unpack_ld_calls;
    void *ps = g_ld_scratch, *po = NULL; uint32_t pc = 16u << 20, pz = 0;
    g_system.scratch = &ps; g_system.scratch_cap = &pc; g_system.scratch_owner = &po; g_system.scratch_size = &pz;
    g_ani_calls.unpack = vf_direct_unpack; g_unpack_ld_calls.inflate = unpack_inflate;
    const sysapi_t sv = g_sys; g_sys.new_arr = ld_new;
    const uint32_t ry = *g_nnk_read_since_yield;
    g_ld_n = 0;
    const int32_t r = ani_load(&pf, (int32_t)f->a[0]);
    *g_nnk_read_since_yield = ry; g_sys = sv;
    g_system = s0; g_ani_calls = ac0; g_unpack_ld_calls = uc0;
    g_ald[0]++; g_ald[1] += r != 0; g_ald[2] += !*g_ani.tex32;
    f->h->compared++;
    const uint8_t *pd = pf.data, *rd = rf->data;
#define OFF(x, b) ((uint32_t)((const uint8_t *)(x) - (b)))
    if ((uint32_t)r != f->r_eax) diverged(f->h, "archive %u: retail %08x port %08x", f->a[0], f->r_eax, (uint32_t)r);
    else if (r == 0 && memcmp(pd, rd, g_ld_n)) {
        uint32_t i = 0; while (pd[i] == rd[i]) i++;
        diverged(f->h, "archive %u (%u bytes): byte %u retail %02x port %02x", f->a[0], g_ld_n, i, rd[i], pd[i]);
    } else if (r == 0 && (pf.id != rf->id || pf.ent0 != rf->ent0 || pf.used != rf->used || OFF(pf.ent, pd) != OFF(rf->ent, rd)
                          || OFF(pf.frame, pd) != OFF(rf->frame, rd) || OFF(pf.pal, pd) != OFF(rf->pal, rd) || OFF(pf.pix, pd) != OFF(rf->pix, rd)))
        diverged(f->h, "archive %u: the table entry differs (ent0 retail %d port %d)", f->a[0], rf->ent0, pf.ent0);
#undef OFF
    if (pf.data != ((const ani_file *)f->aux)->data) free(pf.data);
}
static void post_ani_find(hframe *f)
{
    const ani_ent *e = ani_find((ani_file *)(uintptr_t)f->ecx, (int32_t)f->a[0]);
    f->h->compared++;
    if (A(e) != f->r_eax) diverged(f->h, "archive %d id %d: retail %08x port %08x", ((ani_file *)(uintptr_t)f->ecx)->id, (int32_t)f->a[0], f->r_eax, A(e));
}
static void rep_ani_find(hframe *f) { f->r_eax = A(ani_find((ani_file *)(uintptr_t)f->ecx, (int32_t)f->a[0])); }
static void post_ani_frame(hframe *f)
{
    const uint32_t k = ani_frame_index((ani_file *)(uintptr_t)f->ecx, (int32_t)f->a[0], f->a[1], f->a[2]);
    f->h->compared++;
    if (k != f->r_eax) diverged(f->h, "archive %d id %d dir %u frame %u: retail %u port %u", ((ani_file *)(uintptr_t)f->ecx)->id,
                                (int32_t)f->a[0], f->a[1], f->a[2], f->r_eax, k);
}
static void rep_ani_frame(hframe *f) { f->r_eax = ani_frame_index((ani_file *)(uintptr_t)f->ecx, (int32_t)f->a[0], f->a[1], f->a[2]); }
static long g_atx[4];    /* anitex: creates, 32-bit; uploads, 32-bit */
static void rep_anitex(hframe *f)
{
    anitex *t = (anitex *)(uintptr_t)f->ecx;
    if (f->h == &H[H_ANITEX_CREATE]) {
        g_atx[0]++; g_atx[1] += f->a[2] == D3DFMT_A8R8G8B8;
        f->r_eax = (uint32_t)anitex_create(t, (int32_t)f->a[0], (int32_t)f->a[1], f->a[2], arg_f32(f, 3));
    } else {
        g_atx[2]++; g_atx[3] += t->fmt == D3DFMT_A8R8G8B8;
        f->r_eax = (uint32_t)anitex_upload(t, (const uint8_t *)(uintptr_t)f->a[0], (const uint32_t *)(uintptr_t)f->a[1], (const ani_frame *)(uintptr_t)f->a[2]);
    }
}
static void rep_img_clear(hframe *f)
{
    if (f->h == &H[H_IMG32_CLEAR]) img32_clear((rimage *)(uintptr_t)f->ecx, (const int32_t *)(uintptr_t)f->a[0]);
    else img16_clear((rimage *)(uintptr_t)f->ecx, (const int32_t *)(uintptr_t)f->a[0]);
}
#define RLE_SLACK 4096u
static void pre_img_rle(hframe *f)
{
    const rimage *m = (const rimage *)(uintptr_t)f->ecx;
    const size_t bpp = f->h == &H[H_IMG32_RLE] ? 4 : 2;
    if (m->w <= 0 || m->h <= 0 || m->pitch < (int32_t)bpp * m->w) return;
    const size_t n = (size_t)(m->h - 1) * (size_t)m->pitch + bpp * (size_t)m->w;
    if (n > (64u << 20) || !(f->buf = malloc(n + RLE_SLACK))) return;
    memcpy(f->buf, m->bits, n);
    memset((uint8_t *)f->buf + n, 0xcd, RLE_SLACK);
    f->n = n;
}
static long g_rle[2];    /* img32_rle / img16_rle (shadow): pixels compared */
static void post_img_rle(hframe *f)
{
    const rimage *m = (const rimage *)(uintptr_t)f->ecx;
    const int is32 = f->h == &H[H_IMG32_RLE];
    if (!f->buf) { f->h->skipped++; return; }
    rimage c = *m;
    c.bits = f->buf;
    const uint8_t *src = (const uint8_t *)(uintptr_t)f->a[1];
    const uint8_t *e = is32 ? img32_rle(&c, (const uint32_t *)(uintptr_t)f->a[0], src) : img16_rle(&c, (const uint32_t *)(uintptr_t)f->a[0], src);
    g_rle[!is32] += (long)m->w * m->h;
    f->h->compared++;
    const uint8_t *b = f->buf;
    size_t k = 0;
    while (k < RLE_SLACK && b[f->n + k] == 0xcd) k++;
    if (A(e) != f->r_eax) diverged(f->h, "%dx%d: stream end retail +%u port +%u", m->w, m->h, f->r_eax - f->a[1], A(e) - f->a[1]);
    else if (memcmp(b, m->bits, f->n)) {
        size_t i = 0; while (b[i] == m->bits[i]) i++;
        diverged(f->h, "%dx%d pitch %d: row %u byte %u retail %02x port %02x", m->w, m->h, m->pitch, (unsigned)(i / (size_t)m->pitch),
                 (unsigned)(i % (size_t)m->pitch), m->bits[i], b[i]);
    } else if (k != RLE_SLACK) diverged(f->h, "%dx%d: the port wrote past the view (+%u)", m->w, m->h, (unsigned)k);
}
static void rep_img_rle(hframe *f)
{
    if (f->h == &H[H_IMG32_RLE]) f->r_eax = A(img32_rle((rimage *)(uintptr_t)f->ecx, (const uint32_t *)(uintptr_t)f->a[0], (const uint8_t *)(uintptr_t)f->a[1]));
    else f->r_eax = A(img16_rle((rimage *)(uintptr_t)f->ecx, (const uint32_t *)(uintptr_t)f->a[0], (const uint8_t *)(uintptr_t)f->a[1]));
}
static long g_wt[7];     /* wndtext_draw: calls, faces, beside (an entry), face changes, entry changes, texts, cues */
static void rep_wndtext(hframe *f)
{
    rwndtext *w = (rwndtext *)(uintptr_t)f->a[1];
    g_wt[0]++;
    if (w->face != -1) {
        g_wt[1]++;
        if (w->expr != -1) { g_wt[2]++; g_wt[3] += w->face_cur != w->face; g_wt[4] += w->face_cur != w->face || w->expr_cur != w->expr; }
    }
    g_wt[5] += w->reveal != 0; g_wt[6] += w->cue_t && !*g_dialog_count;
    gc_push(GC_WNDTEXT, f->esp);
    wndtext_draw((drawrec *)(uintptr_t)f->a[0], w);
    gc_pop();
}

/* ---- the device init (src/rdevice.c, src/d3denum.c): boot-time, once. The enumeration shadows on a copy of its object
 * (443,188 bytes, every byte compared: the port queries the same proxied IDirect3D9 again), the index clamp and the
 * capability bytes shadow on copies; the whole init 0x4d8800 replaces (hybrid: the D3D stream + state). ---- */
static void pre_rd_enum(hframe *f)
{
    if ((f->buf = malloc(sizeof(rd_enum)))) memcpy(f->buf, (const void *)(uintptr_t)f->ecx, sizeof(rd_enum));
}
static long g_rde[3];    /* rd_enum_devices (shadow): adapters, devices, modes */
static void post_rd_enum(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rd_enum *c = f->buf;
    const rd_enum *r = (const rd_enum *)(uintptr_t)f->ecx;
    const HRESULT hr = rd_enum_devices(c, (IDirect3D9 *)(uintptr_t)f->a[0]);
    g_rde[0] += r->nadapters;
    for (uint32_t i = 0; i < r->nadapters && i < RD_ADAPTERS; i++)
        for (uint32_t k = 0; k < r->adapter[i].ndev && k < RD_DEVTYPES; k++) { g_rde[1]++; g_rde[2] += r->adapter[i].dev[k].nmodes; }
    f->h->compared++;
    if ((uint32_t)hr != f->r_eax) diverged(f->h, "retail %08x port %08x", f->r_eax, (uint32_t)hr);
    else if (memcmp(c, r, sizeof *c)) {
        const uint8_t *a = (const uint8_t *)c, *b = (const uint8_t *)r;
        size_t i = 0; while (a[i] == b[i]) i++;
        diverged(f->h, "object byte 0x%x retail %02x port %02x (adapter %u +0x%x)", (unsigned)i, b[i], a[i], (unsigned)(i / sizeof(rd_adapter)),
                 (unsigned)(i % sizeof(rd_adapter)));
    }
}
static void pre_rd_clamp(hframe *f) { f->aux[0] = G32(f->a[0]); f->aux[1] = G32(f->a[1]); f->aux[2] = G32(f->a[2]); }
static void post_rd_clamp(hframe *f)
{
    uint32_t x[3] = { f->aux[0], f->aux[1], f->aux[2] };
    const uint32_t r = rd_enum_clamp((rd_enum *)(uintptr_t)f->ecx, &x[0], &x[1], &x[2]);
    f->h->compared++;
    if (r != f->r_eax || x[0] != G32(f->a[0]) || x[1] != G32(f->a[1]) || x[2] != G32(f->a[2]))
        diverged(f->h, "%u/%u/%u: retail %u/%u/%u → %u, port %u/%u/%u → %u", f->aux[0], f->aux[1], f->aux[2], G32(f->a[0]), G32(f->a[1]),
                 G32(f->a[2]), f->r_eax, x[0], x[1], x[2], r);
}
static void pre_rd_caps(hframe *f) { if ((f->buf = malloc(sizeof(rcfg)))) memcpy(f->buf, (const void *)(uintptr_t)f->ecx, sizeof(rcfg)); }
static void post_rd_caps(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rd_cfg_caps(f->buf, (const D3DCAPS9 *)(uintptr_t)f->a[0], (const rd_devtype *)(uintptr_t)f->a[1], (const rd_mode *)(uintptr_t)f->a[2]);
    f->h->compared++;
    if (memcmp(f->buf, (const void *)(uintptr_t)f->ecx, sizeof(rcfg))) {
        const uint8_t *a = f->buf, *b = (const uint8_t *)(uintptr_t)f->ecx;
        size_t i = 0; while (a[i] == b[i]) i++;
        diverged(f->h, "rcfg +0x%x retail %02x port %02x", (unsigned)i, b[i], a[i]);
    }
}
static long g_rdi[2];    /* rd_init: calls, behavior */
static void rep_rd_init(hframe *f)
{
    g_rdi[0]++;
    f->r_eax = (uint32_t)rd_init((const rcfg *)(uintptr_t)f->a[0]);
    g_rdi[1] = g_rd->cfg.behavior;
}

/* ---- the frame glue (src/gframe.c): frame_pre replaces (its two unported callees through retail call gates); the
 * renderer's scene resets (src/rscene.c) are stores to bound globals — full-state shadows: retail's outcome saved,
 * the pre-state put back, the port run on it, the regions compared (retail's outcome stays) ---- */
static const struct { uint32_t va, n; } SCENE_REGIONS[] = {
    { 0x5e27b8u, 0xe0u }, { 0x5e6298u, 0x180u }, { 0x5e2780u, 0x38u }, { 0x5dd77cu, 4u }, { 0x5e6130u, 0xe8u } };
#define SCENE_BYTES (0xe0u + 0x180u + 0x38u + 4u + 0xe8u)
static void snap_scene(uint8_t *b)
{
    for (size_t i = 0; i < sizeof SCENE_REGIONS / sizeof *SCENE_REGIONS; i++) {
        memcpy(b, (const void *)(uintptr_t)SCENE_REGIONS[i].va, SCENE_REGIONS[i].n);
        b += SCENE_REGIONS[i].n;
    }
}
static void put_scene(const uint8_t *b)
{
    for (size_t i = 0; i < sizeof SCENE_REGIONS / sizeof *SCENE_REGIONS; i++) {
        memcpy((void *)(uintptr_t)SCENE_REGIONS[i].va, b, SCENE_REGIONS[i].n);
        b += SCENE_REGIONS[i].n;
    }
}
static void pre_scene(hframe *f) { if ((f->buf = malloc(3 * SCENE_BYTES))) snap_scene(f->buf); }
static void post_scene(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + SCENE_BYTES, *port = ret + SCENE_BYTES;
    snap_scene(ret);
    put_scene(pre);
    if (f->h == &H[H_RS_SCENE_RESET]) rs_scene_reset();
    else if (f->h == &H[H_RS_C3_RESET]) rs_c3_reset();
    else rs_lights_reset();
    snap_scene(port);
    put_scene(ret);
    f->h->compared++;
    if (memcmp(port, ret, SCENE_BYTES)) {
        uint32_t i = 0; while (port[i] == ret[i]) i++;
        size_t r = 0; uint32_t o = i;
        while (o >= SCENE_REGIONS[r].n) { o -= SCENE_REGIONS[r].n; r++; }
        diverged(f->h, "%08x: retail %02x port %02x", SCENE_REGIONS[r].va + o, ret[i], port[i]);
    }
}
static void rep_scene(hframe *f)
{
    if (f->h == &H[H_RS_SCENE_RESET]) rs_scene_reset();
    else if (f->h == &H[H_RS_C3_RESET]) rs_c3_reset();
    else rs_lights_reset();
}
static long g_fp[3];     /* frame_pre: calls, scene changes, continue / load */
static void rep_frame_pre(hframe *f)
{
    const uint32_t fl = *g_gframe.flags;
    g_fp[0]++; g_fp[1] += (fl & 2) != 0; g_fp[2] += (fl & 1) != 0;
    gc_push(GC_FRAMEPRE, f->esp);
    f->r_eax = (uint32_t)frame_pre();
    gc_pop();
}

/* ---- the object pools (src/gobj.c). The mempool's alloc / free (25 byte-identical copies each: one row per copy, one
 * name) and the actor kill: full-state shadows (the pool head, live[0..n], slots[n−1..n] / the actor's state, flags,
 * its kind's live count, 0x579bfc: retail's outcome saved, the pre-state put back, the port run, compared, retail's
 * outcome put back) + replace. The sweeps: replace only (their virtual deletes through retail call gates). ---- */
static const uint32_t POOL_ALLOC_VA[25] = { 0x403680u, 0x426f80u, 0x4270e0u, 0x42eb20u, 0x435d20u, 0x43ab50u, 0x43b9e0u,
    0x43d5f0u, 0x43d750u, 0x43d8b0u, 0x43da10u, 0x445a40u, 0x445ba0u, 0x4495e0u, 0x44ede0u, 0x48fb60u, 0x495df0u, 0x495ee0u,
    0x495fd0u, 0x4960c0u, 0x4961b0u, 0x4962a0u, 0x496390u, 0x497010u, 0x4984f0u };
static const uint32_t POOL_FREE_VA[25] = { 0x403770u, 0x427070u, 0x4271d0u, 0x427240u, 0x42ec10u, 0x435c70u, 0x435e10u,
    0x43ac40u, 0x43d6e0u, 0x43d840u, 0x43d9a0u, 0x43db00u, 0x445b30u, 0x445c90u, 0x4496d0u, 0x44eed0u, 0x46f870u, 0x472be0u,
    0x4758b0u, 0x4789f0u, 0x47dd00u, 0x482290u, 0x487df0u, 0x497100u, 0x4985e0u };
/* the snapshot: the head (9 dwords), live[0..n], slots[n−1], slots[n] — addresses from the pre-state */
static uint32_t pool_snap_n(const gpool *p) { return 9 + (p->n + 1) + 2; }
static void pool_snap(const gpool *p, uint32_t n, void **live, void **slots, uint32_t *b)
{
    memcpy(b, p, 0x24); b += 9;
    memcpy(b, live, 4 * (n + 1)); b += n + 1;
    b[0] = n ? A(slots[n - 1]) : 0; b[1] = n < p->cap ? A(slots[n]) : 0;
}
static void pool_put(gpool *p, uint32_t n, void **live, void **slots, const uint32_t *b)
{
    memcpy(p, b, 0x24); b += 9;
    memcpy(live, b, 4 * (n + 1)); b += n + 1;
    if (n) slots[n - 1] = (void *)(uintptr_t)b[0];
    if (n < p->cap) slots[n] = (void *)(uintptr_t)b[1];
}
static void pre_pool(hframe *f)
{
    const gpool *p = (const gpool *)(uintptr_t)f->ecx;
    if (p->n > p->cap || (f->h >= &H[H_POOL_FREE] && (!p->n || !f->a[0]))) return;   /* a free from empty / of 0: not compared */
    const uint32_t k = pool_snap_n(p);
    if (!(f->buf = malloc(3 * 4 * k))) return;
    f->n = k; f->aux[0] = p->n; f->aux[1] = A(p->live); f->aux[2] = A(p->slots);
    pool_snap(p, p->n, p->live, p->slots, f->buf);
}
static void post_pool(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    gpool *p = (gpool *)(uintptr_t)f->ecx;
    const uint32_t n = f->aux[0], k = (uint32_t)f->n;
    void **live = (void **)(uintptr_t)f->aux[1], **slots = (void **)(uintptr_t)f->aux[2];
    uint32_t *pre = f->buf, *ret = pre + k, *port = ret + k, r = 0;
    pool_snap(p, n, live, slots, ret);
    pool_put(p, n, live, slots, pre);
    if (f->h >= &H[H_POOL_FREE]) pool_free(p, (void *)(uintptr_t)f->a[0]);
    else r = A(pool_alloc(p, f->a[0]));
    pool_snap(p, n, live, slots, port);
    pool_put(p, n, live, slots, ret);
    f->h->compared++;
    if (f->h < &H[H_POOL_FREE] && r != f->r_eax) diverged(f->h, "%08x pool %08x n %u: retail %08x port %08x", f->h->va, f->ecx, n, f->r_eax, r);
    else if (memcmp(port, ret, 4 * k)) {
        uint32_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%08x pool %08x n %u: dword %u (head 0..8, live 9.., slots last 2): retail %08x port %08x", f->h->va, f->ecx, n,
                 i, ret[i], port[i]);
    }
}
static long g_pl[3];     /* pool frees, allocs, failed allocs */
static void rep_pool(hframe *f)
{
    gpool *p = (gpool *)(uintptr_t)f->ecx;
    if (f->h >= &H[H_POOL_FREE]) { g_pl[0]++; pool_free(p, (void *)(uintptr_t)f->a[0]); return; }
    f->r_eax = A(pool_alloc(p, f->a[0]));
    g_pl[1]++; g_pl[2] += !f->r_eax;
}
static uint32_t *actor_live(const gobj *a) { return (uint32_t *)(uintptr_t)(A(*g_gobj.actor_kinds) + ((uint32_t)a->kind << 7) + 0x70); }
static void actor_snap(const gobj *a, uint32_t *b) { b[0] = a->state; b[1] = a->flags; b[2] = *actor_live(a); b[3] = (uint32_t)*g_gobj.counted; }
static void actor_put(gobj *a, const uint32_t *b) { a->state = (uint8_t)b[0]; a->flags = b[1]; *actor_live(a) = b[2]; *g_gobj.counted = (int32_t)b[3]; }
static void pre_actor_kill(hframe *f) { actor_snap((const gobj *)(uintptr_t)f->ecx, f->aux); }
static void post_actor_kill(hframe *f)
{
    gobj *a = (gobj *)(uintptr_t)f->ecx;
    uint32_t ret[4], port[4];
    actor_snap(a, ret);
    actor_put(a, f->aux);
    actor_kill(a);
    actor_snap(a, port);
    actor_put(a, ret);
    f->h->compared++;
    for (int i = 0; i < 4; i++)
        if (port[i] != ret[i]) { diverged(f->h, "actor %08x kind %d field %d (state, flags, kind live, counted): retail %08x port %08x", f->ecx, a->kind, i, ret[i], port[i]); break; }
}
static long g_ak[2];     /* actor kills: calls, of live actors */
static void rep_actor_kill(hframe *f) { g_ak[0]++; g_ak[1] += !(((gobj *)(uintptr_t)f->ecx)->state & 2); actor_kill((gobj *)(uintptr_t)f->ecx); }
static long g_os[2];     /* sweeps, resets */
static void rep_objs_sweep(hframe *f) { g_os[0]++; gc_push(GC_OBJSWEEP, f->esp); objs_sweep(); gc_pop(); }
static void rep_objs_reset(hframe *f) { g_os[1]++; gc_push(GC_OBJRESET, f->esp); objs_reset(); gc_pop(); }

/* ---- the map change (src/gload.c). gload: replace only (an entry hook: frame_pre's gate enters it; its unported callees
 * through retail call gates). The checkpoint: a full-state shadow (the game block's checkpointed bytes and the checkpoint:
 * retail's outcome saved, the pre-state put back, the port run, compared, retail's outcome put back) + replace; its
 * cipher as the decipher's; the FPU set-up: the x87 control word and MXCSR (the port's run through retail's _control87);
 * the fog zones' parameters (pure: the 7 floats), slot and put (full-state: n, the 16 zones' on bytes, zone 0's
 * parameters) ---- */
static long g_gmc[5];     /* map changes: "continue", "load", "timeattack_init", other; with the player */
static void rep_gload(hframe *f)
{
    const char *m = g_gload.visit->mode;
    g_gmc[!crt_stricmp("continue", m) ? 0 : !crt_stricmp("load", m) ? 1 : !crt_stricmp("timeattack_init", m) ? 2 : 3]++;
    g_gmc[4] += *g_gload.player != 0;
    gc_push(GC_GLOAD, f->esp);
    f->r_eax = (uint32_t)gload();
    gc_pop();
}
static void snap_gckpt(uint8_t *b) { memcpy(b, g_gload.live, GBLOCK_CKPT); memcpy(b + GBLOCK_CKPT, g_gload.ckpt, GBLOCK_CKPT); }
static void put_gckpt(const uint8_t *b) { memcpy(g_gload.live, b, GBLOCK_CKPT); memcpy(g_gload.ckpt, b + GBLOCK_CKPT, GBLOCK_CKPT); }
static void pre_gckpt(hframe *f) { if ((f->buf = malloc(3 * 2 * GBLOCK_CKPT))) snap_gckpt(f->buf); }
static void post_gckpt(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + 2 * GBLOCK_CKPT, *port = ret + 2 * GBLOCK_CKPT;
    snap_gckpt(ret);
    put_gckpt(pre);
    gload_ckpt();
    snap_gckpt(port);
    put_gckpt(ret);
    f->h->compared++;
    if (memcmp(port, ret, 2 * GBLOCK_CKPT)) {
        uint32_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%08x: retail %02x port %02x", i < GBLOCK_CKPT ? 0x579818u + i : 0x578cb8u + i - GBLOCK_CKPT, ret[i], port[i]);
    }
}
static void rep_gckpt(hframe *f) { gload_ckpt(); }
static void post_nnk_encrypt(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *b = (uint8_t *)(uintptr_t)f->a[1], *c = f->buf;
    nnk_encrypt(f->a[0], c, c + f->n);
    f->h->compared++;
    if (memcmp(c, b, f->n)) {
        size_t i = 0; while (c[i] == b[i]) i++;
        diverged(f->h, "seed %x len %u: first byte %u retail %02x port %02x", f->a[0], (unsigned)f->n, (unsigned)i, b[i], c[i]);
    }
}
static void rep_nnk_encrypt(hframe *f) { nnk_encrypt(f->a[0], (uint8_t *)(uintptr_t)f->a[1], (uint8_t *)(uintptr_t)f->a[2]); }
static void fpu_get(uint32_t *cw, uint32_t *mx)
{
    uint16_t c; uint32_t m;
    __asm__ volatile("fnstcw %0\n\tstmxcsr %1" : "=m"(c), "=m"(m));
    *cw = c; *mx = m;
}
static void fpu_put(uint32_t cw, uint32_t mx)
{
    uint16_t c = (uint16_t)cw;
    __asm__ volatile("fldcw %0\n\tldmxcsr %1" : : "m"(c), "m"(mx));
}
static uint32_t g_fpu[5];   /* fpu_setup: calls that changed the x87 word; the first one's before (word, MXCSR), after */
static void pre_fpu(hframe *f) { fpu_get(&f->aux[0], &f->aux[1]); }
static void post_fpu(hframe *f)
{
    uint32_t rcw, rmx, pcw, pmx;
    fpu_get(&rcw, &rmx);
    if (rcw != f->aux[0] && !g_fpu[0]++) g_fpu[1] = f->aux[0], g_fpu[2] = f->aux[1], g_fpu[3] = rcw, g_fpu[4] = rmx;
    fpu_put(f->aux[0], f->aux[1]);
    const uint32_t r = fpu_setup();
    fpu_get(&pcw, &pmx);
    fpu_put(rcw, rmx);
    f->h->compared++;
    if (pcw != rcw || pmx != rmx || r != f->r_eax)
        diverged(f->h, "from cw %04x mxcsr %08x: retail cw %04x mxcsr %08x eax %08x, port cw %04x mxcsr %08x eax %08x", f->aux[0],
                 f->aux[1], rcw, rmx, f->r_eax, pcw, pmx, r);
}
static void rep_fpu(hframe *f) { f->r_eax = fpu_setup(); }
static float a_f32(uint32_t v) { float x; memcpy(&x, &v, 4); return x; }
static void post_fog_param(hframe *f)
{
    float p[7];
    fog_param(p, f->a[0], a_f32(f->a[1]), a_f32(f->a[2]), a_f32(f->a[3]));
    f->h->compared++;
    if (memcmp(p, (const void *)(uintptr_t)f->ecx, sizeof p) || f->r_eax != (f->a[0] & 0xff)) {
        const uint32_t *r = (const uint32_t *)(uintptr_t)f->ecx, *q = (const uint32_t *)p;
        int i = 0; while (i < 7 && r[i] == q[i]) i++;
        diverged(f->h, "rgb %06x: float %d retail %08x port %08x (eax %08x)", f->a[0], i, i < 7 ? r[i] : 0, i < 7 ? q[i] : 0, f->r_eax);
    }
}
static void rep_fog_param(hframe *f)
{
    fog_param((float *)(uintptr_t)f->ecx, f->a[0], a_f32(f->a[1]), a_f32(f->a[2]), a_f32(f->a[3]));
    f->r_eax = f->a[0] & 0xff;
}
/* the snapshot: n, the 16 zones' on bytes, zone 0's parameters */
static void fog_snap(const gfog *m, uint32_t *b)
{
    b[0] = m->n;
    for (int i = 0; i < 16; i++) b[1 + i] = m->zone[i].on;
    memcpy(b + 17, m->zone[0].param, 28);
}
static void fog_restore(gfog *m, const uint32_t *b)
{
    m->n = b[0];
    for (int i = 0; i < 16; i++) m->zone[i].on = (uint8_t)b[1 + i];
    memcpy(m->zone[0].param, b + 17, 28);
}
#define FOG_SNAP 24
static void pre_fog(hframe *f) { if ((f->buf = malloc(3 * 4 * FOG_SNAP))) fog_snap((const gfog *)(uintptr_t)f->ecx, f->buf); }
static void post_fog(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    gfog *m = (gfog *)(uintptr_t)f->ecx;
    uint32_t *pre = f->buf, *ret = pre + FOG_SNAP, *port = ret + FOG_SNAP, r = f->r_eax;
    fog_snap(m, ret);
    fog_restore(m, pre);
    if (f->h == &H[H_FOG_SLOT]) r = (uint32_t)fog_slot(m);
    else fog_put(m, (const float *)(uintptr_t)f->a[0]);
    fog_snap(m, port);
    fog_restore(m, ret);
    f->h->compared++;
    if (r != f->r_eax) diverged(f->h, "fog %08x n %u: retail %08x port %08x", f->ecx, pre[0], f->r_eax, r);
    else if (memcmp(port, ret, 4 * FOG_SNAP)) {
        int i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "fog %08x n %u: dword %d (n, on 1..16, zone 0's parameters 17..): retail %08x port %08x", f->ecx, pre[0], i, ret[i], port[i]);
    }
}
static long g_fog[2];    /* zone slots taken, puts */
static void rep_fog_slot(hframe *f) { g_fog[0]++; f->r_eax = (uint32_t)fog_slot((gfog *)(uintptr_t)f->ecx); }
static void rep_fog_put(hframe *f)
{
    gfog *m = (gfog *)(uintptr_t)f->ecx;
    g_fog[1]++;
    f->r_eax = m->zone[0].on ? A(m->zone) : 0;   /* retail's EAX: the zones, or 0x43b210's slot (zone 0 free: 0) */
    fog_put(m, (const float *)(uintptr_t)f->a[0]);
}
static long g_af[2];     /* ani_free: calls, of loaded archives */
/* ---- the regions (src/gregion.c). The managers' resets / slots: full-state shadows (the manager and its whole object
 * array: retail's outcome saved, the pre-state put back, the port run — its virtual resets dispatched to the port's
 * class resets, each manager holding one class —, compared, retail's outcome put back) + replace (the virtual resets
 * through retail call gates). The class resets: entry hooks, replace only (reached through vtables; verified inside the
 * managers' shadows). ---- */
static const gregion_calls RG_DIRECT = { gcam_reset, gcam_reset, gzone_reset, gentry_reset };
static int rg_regions(hframe *f, uint8_t **p, size_t *n)
{
    const uint32_t m = f->ecx;
    p[1] = NULL; n[1] = 0;
    if (f->h == &H[H_GCAMS_RESET] || f->h == &H[H_GCAMS_SLOT] || f->h == &H[H_GCAMS_FIRST]) {
        const gcams *c = (const gcams *)(uintptr_t)m;
        p[0] = (uint8_t *)(uintptr_t)m; n[0] = sizeof(gcams);
        if (!c->r) return 1;
        p[1] = (uint8_t *)c->r; n[1] = 64 * sizeof(gcam);
    } else if (f->h == &H[H_FOG_RESET]) {
        p[0] = (uint8_t *)(uintptr_t)m; n[0] = sizeof(gfog);
        p[1] = (uint8_t *)((const gfog *)(uintptr_t)m)->zone; n[1] = 16 * sizeof(gzone);
    } else {
        p[0] = (uint8_t *)(uintptr_t)m; n[0] = sizeof(gentries);
        p[1] = (uint8_t *)((const gentries *)(uintptr_t)m)->e; n[1] = 32 * sizeof(gentry);
    }
    return 2;
}
static void pre_rg(hframe *f)
{
    uint8_t *p[2]; size_t n[2];
    const int k = rg_regions(f, p, n);
    const size_t tot = n[0] + (k > 1 ? n[1] : 0);
    if (!(f->buf = malloc(3 * tot))) return;
    f->n = tot; f->aux[0] = (uint32_t)k;
    memcpy(f->buf, p[0], n[0]);
    if (k > 1) memcpy((uint8_t *)f->buf + n[0], p[1], n[1]);
}
static void rg_snap(uint8_t *b, uint8_t **p, size_t *n, int k) { memcpy(b, p[0], n[0]); if (k > 1) memcpy(b + n[0], p[1], n[1]); }
static void rg_put(const uint8_t *b, uint8_t **p, size_t *n, int k) { memcpy(p[0], b, n[0]); if (k > 1) memcpy(p[1], b + n[0], n[1]); }
static void post_rg(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    uint8_t *p[2]; size_t n[2];
    uint8_t *pre = f->buf, *ret = pre + f->n, *port = ret + f->n;
    const uint32_t m = f->ecx;
    const int k = rg_regions(f, p, n);          /* the managers' object pointers never change here */
    if ((uint32_t)k != f->aux[0]) { f->h->skipped++; return; }
    rg_snap(ret, p, n, k);
    rg_put(pre, p, n, k);
    const gregion_calls saved = g_gregion_calls;
    g_gregion_calls = RG_DIRECT;
    uint32_t r = f->r_eax;
    if (f->h == &H[H_GCAMS_RESET]) gcams_reset((gcams *)(uintptr_t)m);
    else if (f->h == &H[H_GCAMS_SLOT]) r = (uint32_t)gcams_slot((gcams *)(uintptr_t)m);
    else if (f->h == &H[H_GCAMS_FIRST]) gcams_first((gcams *)(uintptr_t)m);
    else if (f->h == &H[H_FOG_RESET]) fog_reset((gfog *)(uintptr_t)m);
    else gentries_reset((gentries *)(uintptr_t)m);
    g_gregion_calls = saved;
    rg_snap(port, p, n, k);
    rg_put(ret, p, n, k);
    f->h->compared++;
    if (f->h == &H[H_GCAMS_SLOT] && r != f->r_eax) diverged(f->h, "regions %08x: retail %08x port %08x", m, f->r_eax, r);
    else if (memcmp(port, ret, f->n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        const uint32_t at = i < n[0] ? m + (uint32_t)i : A(p[1]) + (uint32_t)(i - n[0]);
        diverged(f->h, "%08x (%s +%x): retail %02x port %02x", at, i < n[0] ? "manager" : "objects", (unsigned)(i < n[0] ? i : i - n[0]),
                 ret[i], port[i]);
    }
}
static long g_rg[5];     /* camera resets, slots, firsts, fog resets, entry resets (replaced) */
static void rep_rg(hframe *f)
{
    const uint32_t m = f->ecx;
    if (f->h == &H[H_GCAMS_RESET]) { g_rg[0]++; gc_push(GC_GCAMS, f->esp); gcams_reset((gcams *)(uintptr_t)m); gc_pop(); }
    else if (f->h == &H[H_GCAMS_SLOT]) { g_rg[1]++; f->r_eax = (uint32_t)gcams_slot((gcams *)(uintptr_t)m); }
    else if (f->h == &H[H_GCAMS_FIRST]) { g_rg[2]++; gc_push(GC_GFIRST, f->esp); gcams_first((gcams *)(uintptr_t)m); gc_pop(); }
    else if (f->h == &H[H_FOG_RESET]) { g_rg[3]++; gc_push(GC_FOGRESET, f->esp); fog_reset((gfog *)(uintptr_t)m); gc_pop(); }
    else { g_rg[4]++; gc_push(GC_GENTRIES, f->esp); gentries_reset((gentries *)(uintptr_t)m); gc_pop(); }
}
static long g_rgc[3];    /* the class resets (replaced, through the gates' vtables) */
/* ---- the camera regions' update (src/gregion.c) and its geometry (src/gmath.c). The boxes, the ease, the subject's point:
 * pure (the port on the same arguments; outputs into a scratch copy). The shape transform and the spec (their out may alias
 * their in): the inputs saved before, the port run on them. The region's terms, the pick, the update: full-state shadows
 * (the region / the manager and its regions + the out slot / + the view block: retail's outcome saved, the pre-state put
 * back, the port run, compared, retail's outcome put back); the update's listener a recorder in the port's run, its position
 * and the cosine-table pair it would set checked against what retail's 0x4d67c0 left at 0x569dd4.. ---- */
static uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
static void post_box(hframe *f)
{
    const float *p = (const float *)(uintptr_t)f->a[0], *b = (const float *)(uintptr_t)f->a[1];
    const uint32_t r = f->h == &H[H_BOX_TEST] ? (uint32_t)box_test(p, b) : (uint32_t)box_test_rot(p, b, a_f32(f->a[2]));
    f->h->compared++;
    if (r != f->r_eax) diverged(f->h, "p %08x %08x %08x: retail %u port %u", fbits(p[0]), fbits(p[1]), fbits(p[2]), f->r_eax, r);
}
static void rep_box(hframe *f)
{
    const float *p = (const float *)(uintptr_t)f->a[0], *b = (const float *)(uintptr_t)f->a[1];
    f->r_eax = f->h == &H[H_BOX_TEST] ? (uint32_t)box_test(p, b) : (uint32_t)box_test_rot(p, b, a_f32(f->a[2]));
}
static void post_clamp(hframe *f)
{
    const float *o = (const float *)(uintptr_t)f->a[0], *p = (const float *)(uintptr_t)f->a[1], *b = (const float *)(uintptr_t)f->a[2];
    float t[3];
    const uint8_t r = f->h == &H[H_BOX_CLAMP] ? box_clamp(t, p, b) : box_clamp_rot(t, p, b, a_f32(f->a[3]));
    f->h->compared++;
    if (r != (uint8_t)f->r_eax || memcmp(t, o, 12))
        diverged(f->h, "retail %u %08x %08x %08x port %u %08x %08x %08x", f->r_eax & 0xff, fbits(o[0]), fbits(o[1]), fbits(o[2]), r,
                 fbits(t[0]), fbits(t[1]), fbits(t[2]));
}
static void rep_clamp(hframe *f)
{
    float *o = (float *)(uintptr_t)f->a[0];
    const float *p = (const float *)(uintptr_t)f->a[1], *b = (const float *)(uintptr_t)f->a[2];
    const uint8_t r = f->h == &H[H_BOX_CLAMP] ? box_clamp(o, p, b) : box_clamp_rot(o, p, b, a_f32(f->a[3]));
    f->r_eax = (f->r_eax & ~0xffu) | r;
}
static void post_ease(hframe *f)
{
    const float x = a_f32(f->a[0]), p = f->h == &H[H_EASE] ? ease(x) : ease01(x), r = (float)f->r_st0;
    f->h->compared++;
    if (fbits(p) != fbits(r)) diverged(f->h, "t %08x: retail %08x port %08x", f->a[0], fbits(r), fbits(p));
}
static void rep_ease(hframe *f) { const float x = a_f32(f->a[0]); f->r_st0 = f->h == &H[H_EASE] ? ease(x) : ease01(x); }
static void post_subject(hframe *f)
{
    const float *o = (const float *)(uintptr_t)f->a[0];
    float t[3];
    gcam_subject((const gplayer *)(uintptr_t)f->ecx, t);
    f->h->compared++;
    if (memcmp(t, o, 12)) diverged(f->h, "y: retail %08x port %08x", fbits(o[1]), fbits(t[1]));
}
static void rep_subject(hframe *f) { gcam_subject((const gplayer *)(uintptr_t)f->ecx, (float *)(uintptr_t)f->a[0]); }
/* the shape transform (ECX shape, a0 out, a1 in) and the spec (a2 out): the in / the pre-out saved */
static void pre_xform(hframe *f)
{
    const float *in = (const float *)(uintptr_t)(f->h == &H[H_GSHAPE_XFORM] ? f->a[1] : f->a[2]);
    memcpy(f->aux, in, 12);
}
static void post_xform(hframe *f)
{
    float t[3], *o = (float *)(uintptr_t)(f->h == &H[H_GSHAPE_XFORM] ? f->a[0] : f->a[2]);
    float saved[3];
    memcpy(saved, o, 12);
    if (f->h == &H[H_GSHAPE_XFORM]) {
        float in[3]; memcpy(in, f->aux, 12);
        gshape_xform((const gshape *)(uintptr_t)f->ecx, t, in);
    } else {
        memcpy(o, f->aux, 12);                  /* the spec's out as it was (mode 2 leaves it) */
        gcam_spec_eval((gcams *)(uintptr_t)f->a[0], (int32_t)f->a[1], o, (const gcam_spec *)(uintptr_t)f->a[3],
                       (const float *)(uintptr_t)f->a[4], (const float *)(uintptr_t)f->a[5]);
        memcpy(t, o, 12);
        memcpy(o, saved, 12);
    }
    f->h->compared++;
    if (memcmp(t, saved, 12)) {
        uint32_t cw, mx; fpu_get(&cw, &mx);
        if (f->h == &H[H_GCAM_SPEC_EVAL]) {
            const gcam_spec *sp = (const gcam_spec *)(uintptr_t)f->a[3];
            const float *c = (const float *)(uintptr_t)f->a[4];
            diverged(f->h, "retail %08x %08x %08x port %08x %08x %08x cw %04x mode %d aim %d xf %d yaw %08x pitch %08x dist %08x c %08x %08x %08x",
                     fbits(saved[0]), fbits(saved[1]), fbits(saved[2]), fbits(t[0]), fbits(t[1]), fbits(t[2]), cw, sp->mode, sp->aim, sp->xform,
                     fbits(sp->yaw), fbits(sp->pitch), fbits(sp->dist), fbits(c[0]), fbits(c[1]), fbits(c[2]));
        } else
            diverged(f->h, "retail %08x %08x %08x port %08x %08x %08x cw %04x", fbits(saved[0]), fbits(saved[1]), fbits(saved[2]), fbits(t[0]),
                     fbits(t[1]), fbits(t[2]), cw);
    }
}
static void rep_xform(hframe *f)
{
    if (f->h == &H[H_GSHAPE_XFORM]) gshape_xform((const gshape *)(uintptr_t)f->ecx, (float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1]);
    else gcam_spec_eval((gcams *)(uintptr_t)f->a[0], (int32_t)f->a[1], (float *)(uintptr_t)f->a[2], (const gcam_spec *)(uintptr_t)f->a[3],
                        (const float *)(uintptr_t)f->a[4], (const float *)(uintptr_t)f->a[5]);
}
/* the full-state ones: up to three regions of memory */
typedef struct { uint8_t *p[3]; size_t n[3]; int k; } cam_regions;
static void cam_regions_of(hframe *f, cam_regions *c)
{
    memset(c, 0, sizeof *c);
    if (f->h == &H[H_GCAM_TERMS]) { c->p[0] = (uint8_t *)(uintptr_t)f->ecx; c->n[0] = sizeof(gcam); c->k = 1; return; }
    const gcams *m = (const gcams *)(uintptr_t)f->ecx;
    c->p[0] = (uint8_t *)(uintptr_t)f->ecx; c->n[0] = sizeof(gcams);
    c->p[1] = (uint8_t *)m->r; c->n[1] = 64 * sizeof(gcam);
    if (f->h == &H[H_GCAMS_PICK]) { c->p[2] = (uint8_t *)(uintptr_t)f->a[0]; c->n[2] = 4; }
    else { c->p[2] = (uint8_t *)g_view; c->n[2] = sizeof(rview); }
    c->k = 3;
}
static size_t cam_total(const cam_regions *c) { size_t t = 0; for (int i = 0; i < c->k; i++) t += c->n[i]; return t; }
static void cam_snap(uint8_t *b, const cam_regions *c) { for (int i = 0; i < c->k; i++) { memcpy(b, c->p[i], c->n[i]); b += c->n[i]; } }
static void cam_put(const uint8_t *b, const cam_regions *c) { for (int i = 0; i < c->k; i++) { memcpy(c->p[i], b, c->n[i]); b += c->n[i]; } }
static void pre_cam(hframe *f)
{
    cam_regions c; cam_regions_of(f, &c);
    if (f->h != &H[H_GCAM_TERMS] && !((const gcams *)(uintptr_t)f->ecx)->r) return;
    const size_t t = cam_total(&c);
    if (!(f->buf = malloc(3 * t))) return;
    f->n = t;
    cam_snap(f->buf, &c);
}
static int g_lst_rec; static float g_lst_pos[3], g_lst_yaw;
static void lst_record(const float *pos, float yaw) { g_lst_rec++; memcpy(g_lst_pos, pos, 12); g_lst_yaw = yaw; }
static long g_cam_lst[2];   /* update shadows that called the listener, of which checked against retail's globals */
static void post_cam(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    cam_regions c; cam_regions_of(f, &c);
    uint8_t *pre = f->buf, *ret = pre + f->n, *port = ret + f->n;
    cam_snap(ret, &c);
    cam_put(pre, &c);
    uint32_t r = f->r_eax;
    const gcams_calls saved = g_gcams_calls;
    g_lst_rec = 0;
    g_gcams_calls.listener = lst_record;
    if (f->h == &H[H_GCAM_TERMS]) gcam_terms_update((gcam *)(uintptr_t)f->ecx, (gcams *)(uintptr_t)f->a[0]);
    else if (f->h == &H[H_GCAMS_PICK]) r = gcams_pick((gcams *)(uintptr_t)f->ecx, (int32_t *)(uintptr_t)f->a[0]);
    else gcams_update((gcams *)(uintptr_t)f->ecx);
    g_gcams_calls = saved;
    cam_snap(port, &c);
    cam_put(ret, &c);
    f->h->compared++;
    if (f->h == &H[H_GCAMS_PICK] && (uint8_t)r != (uint8_t)f->r_eax) { diverged(f->h, "retail %u port %u", f->r_eax & 0xff, r & 0xff); return; }
    if (memcmp(port, ret, f->n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        int k = 0; size_t o = i; while (o >= c.n[k]) { o -= c.n[k]; k++; }
        diverged(f->h, "%08x (region %d +%x): retail %02x port %02x", A(c.p[k]) + (uint32_t)o, k, (unsigned)o, ret[i], port[i]);
        return;
    }
    if (f->h == &H[H_GCAMS_UPDATE] && g_lst_rec) {   /* 0x4d67c0: the position at 0x569dd4, the table pair by the yaw */
        g_cam_lst[0]++;
        const int32_t i = crt_ftol((long double)g_lst_yaw * 0x1.45f306p+5);
        const float cs = g_cos256[(uint32_t)i & 0xff], sn = g_cos256[(uint32_t)(i - 64) & 0xff];
        if (memcmp(g_lst_pos, (const void *)(uintptr_t)0x569dd4u, 12) || fbits(cs) != G32(0x569decu) || fbits(sn) != G32(0x569df4u))
            diverged(f->h, "listener: port pos %08x %08x %08x cos %08x, retail %08x %08x %08x %08x", fbits(g_lst_pos[0]), fbits(g_lst_pos[1]),
                     fbits(g_lst_pos[2]), fbits(cs), G32(0x569dd4u), G32(0x569dd8u), G32(0x569ddcu), G32(0x569decu));
        else g_cam_lst[1]++;
    }
}
/* ---- the environment frame (src/gregion.c): the fog's colour and blend, the exit — full-state shadows over their memory
 * (the exit only when it would not build a GoScript); the entries' update and the frame itself replace only (actor kills,
 * the exit's script, and the frame reached through 0x448f20's table: an entry hook) ---- */
typedef struct { uint8_t *p[6]; size_t n[6]; int k; } env_regs;
static void env_add(env_regs *r, uint32_t va, size_t n) { r->p[r->k] = (uint8_t *)(uintptr_t)va; r->n[r->k++] = n; }
static int env_regions(hframe *f, env_regs *r)
{
    memset(r, 0, sizeof *r);
    if (f->h == &H[H_FOG_COLOR]) { env_add(r, 0x5da310u, 4); return 1; }
    if (f->h == &H[H_FOG_BLEND]) {
        const gfog *m = (const gfog *)(uintptr_t)f->ecx;
        env_add(r, f->ecx, sizeof(gfog)); env_add(r, A(m->zone), 16 * sizeof(gzone));
        env_add(r, 0x5da308u, 12); env_add(r, 0x5697b8u, 8);
        return 1;
    }
    const gentry *e = (const gentry *)(uintptr_t)f->a[0];
    const gplayer *pl = *g_gcams.player;
    if (!*g_genv.next_map && !*g_genv.exit_lock && pl && e->kind == 1) return 0;   /* a GoScript: not shadowed */
    env_add(r, 0x579934u, 4); env_add(r, 0x579628u, 8); env_add(r, 0x57969cu, 4); env_add(r, 0x5796a0u, 0x64);
    if (pl) env_add(r, A(pl), sizeof(gplayer));
    return 1;
}
static size_t env_total(const env_regs *r) { size_t t = 0; for (int i = 0; i < r->k; i++) t += r->n[i]; return t; }
static void env_snap(uint8_t *b, const env_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(b, r->p[i], r->n[i]); b += r->n[i]; } }
static void env_put(const uint8_t *b, const env_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(r->p[i], b, r->n[i]); b += r->n[i]; } }
static void pre_env(hframe *f)
{
    env_regs r;
    if (!env_regions(f, &r)) return;
    const size_t t = env_total(&r);
    if ((f->buf = malloc(3 * t))) { f->n = t; env_snap(f->buf, &r); }
}
static void post_env(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    env_regs r;
    env_regions(f, &r);
    if (env_total(&r) != f->n) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + f->n, *port = ret + f->n;
    env_snap(ret, &r);
    env_put(pre, &r);
    if (f->h == &H[H_FOG_COLOR]) fog_color((const float *)(uintptr_t)f->a[0]);
    else if (f->h == &H[H_FOG_BLEND]) fog_blend((gfog *)(uintptr_t)f->ecx);
    else gentry_exit((gentry *)(uintptr_t)f->a[0]);
    env_snap(port, &r);
    env_put(ret, &r);
    f->h->compared++;
    if (memcmp(port, ret, f->n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        int k = 0; size_t o = i; while (o >= r.n[k]) { o -= r.n[k]; k++; }
        diverged(f->h, "%08x (region %d +%x): retail %02x port %02x", A(r.p[k]) + (uint32_t)o, k, (unsigned)o, ret[i], port[i]);
    }
}
/* ---- the map load (src/gload.c: replace only — its unported callees through gates) and its small callees: the flash's
 * reset / layout / unit (src/gfade.c), the clip range (src/rview.c), a HUD object's setter (src/rhud.c), the map's
 * directory (src/gload.c) — full-state shadows; the item cap (src/pstats.c) — its result ---- */
static int ml_regions(hframe *f, env_regs *r)
{
    memset(r, 0, sizeof *r);
    switch (f->h - H) {
    case H_FLASH_RESET: env_add(r, f->ecx, sizeof(rflash)); env_add(r, 0x573590u, 4); return 1;
    case H_FLASH_LAYOUT: case H_FLASH_UNIT: env_add(r, f->ecx, sizeof(rflash)); return 1;
    case H_RV_CLIP: env_add(r, 0x5da630u, 0x18); return 1;
    case H_HUD_SET: env_add(r, f->ecx, sizeof(rhud)); return 1;
    case H_MAP_DIR: env_add(r, f->a[0], 260); return 1;   /* the map load's buffer */
    case H_HUD_GAUGE_SET: env_add(r, 0x567744u, sizeof(rhud)); return 1;   /* objs[1] */
    }
    return 0;
}
static float fa(const hframe *f, int i) { float x; memcpy(&x, &f->a[i], 4); return x; }
static long g_mls[8];    /* map loads, flash resets, layouts, units, clip ranges, HUD sets, directories, item caps */
static void ml_port(hframe *f)
{
    switch (f->h - H) {
    case H_FLASH_RESET: g_mls[1]++; flash_reset((rflash *)(uintptr_t)f->ecx); break;
    case H_FLASH_LAYOUT: g_mls[2]++; flash_layout((rflash *)(uintptr_t)f->ecx); break;
    case H_FLASH_UNIT: g_mls[3]++; flash_unit((rflash *)(uintptr_t)f->ecx); break;
    case H_RV_CLIP: g_mls[4]++; rv_clip(fa(f, 0), fa(f, 1)); break;
    case H_HUD_SET: g_mls[5]++; hud_set((rhud *)(uintptr_t)f->ecx, (int32_t)f->a[0], f->a[1], fa(f, 2), fa(f, 3)); break;
    case H_MAP_DIR: g_mls[6]++; map_dir((char *)(uintptr_t)f->a[0], (const char *)(uintptr_t)f->a[1]); break;
    case H_HUD_GAUGE_SET: g_bgg[3]++; hud_gauge_set(); break;
    }
}
static void pre_ml(hframe *f)
{
    env_regs r;
    if (!ml_regions(f, &r)) return;
    const size_t t = env_total(&r);
    if ((f->buf = malloc(3 * t))) { f->n = t; env_snap(f->buf, &r); }
}
static void post_ml(hframe *f)
{
    if (f->h == &H[H_BGM_FIND]) {
        f->h->compared++;
        const uint32_t p = A(bgm_find((int32_t)f->a[0]));
        if (p != f->r_eax) diverged(f->h, "music %d: retail %08x port %08x", (int32_t)f->a[0], f->r_eax, p);
        return;
    }
    if (f->h == &H[H_ITEM_CAP]) {
        g_mls[7]++;
        f->h->compared++;
        const int32_t p = ps_item_cap();
        if ((uint32_t)p != f->r_eax) diverged(f->h, "item cap: retail %d port %d", (int32_t)f->r_eax, p);
        return;
    }
    if (!f->buf) { f->h->skipped++; return; }
    env_regs r;
    ml_regions(f, &r);
    uint8_t *pre = f->buf, *ret = pre + f->n, *port = ret + f->n;
    env_snap(ret, &r);
    env_put(pre, &r);
    ml_port(f);
    env_snap(port, &r);
    env_put(ret, &r);
    f->h->compared++;
    if (memcmp(port, ret, f->n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        int k = 0; size_t o = i; while (o >= r.n[k]) { o -= r.n[k]; k++; }
        diverged(f->h, "%08x (region %d +%x): retail %02x port %02x", A(r.p[k]) + (uint32_t)o, k, (unsigned)o, ret[i], port[i]);
    }
}
static void rep_ml(hframe *f)
{
    if (f->h == &H[H_MAP_LOAD]) { g_mls[0]++; gc_push(GC_MAPLOAD, f->esp); f->r_eax = (uint32_t)map_load(); gc_pop(); }
    else if (f->h == &H[H_ITEM_CAP]) { g_mls[7]++; f->r_eax = (uint32_t)ps_item_cap(); }
    else if (f->h == &H[H_PS_AURAS]) { g_aug[2]++; gc_push(GC_AURA, f->esp); ps_auras(); gc_pop(); }
    else if (f->h == &H[H_BGM_PLAY]) { g_bgg[2]++; gc_push(GC_BGM, f->esp); bgm_play((int32_t)f->a[0], (int32_t)f->a[1]); gc_pop(); }
    else if (f->h == &H[H_BGM_FIND]) f->r_eax = A(bgm_find((int32_t)f->a[0]));
    else if (f->h == &H[H_PAUSE]) { g_pzg[2]++; gc_push(GC_PAUSE, f->esp); pause_toggle((int32_t)f->a[0]); gc_pop(); }
    else if (f->h == &H[H_SCRIPT_START]) {
        g_ssg[3]++;
        gc_push(GC_SSTART, f->esp);
        f->r_eax = A(script_start((const char *)(uintptr_t)f->a[0], (int32_t)f->a[1], (int32_t)f->a[2], (int32_t)f->a[3], (int32_t)f->a[4]));
        gc_pop();
    }
    else if (f->h == &H[H_PS_UPDATE]) {
        g_psg[7] += g_ps->dirty != 0;
        gc_push(GC_PSUPD, f->esp); ps_update(); gc_pop();
    }
    else ml_port(f);
}
static long g_env[4];    /* environment frames, entries updates, fog blends, exits (replaced) */
static void rep_env(hframe *f)
{
    if (f->h == &H[H_FOG_COLOR]) fog_color((const float *)(uintptr_t)f->a[0]);
    else if (f->h == &H[H_FOG_BLEND]) { g_env[2]++; fog_blend((gfog *)(uintptr_t)f->ecx); }
    else if (f->h == &H[H_GENTRY_EXIT]) { g_env[3]++; gc_push(GC_EXIT, f->esp); gentry_exit((gentry *)(uintptr_t)f->a[0]); gc_pop(); }
    else if (f->h == &H[H_GENTRIES_UPDATE]) { g_env[1]++; gc_push(GC_ENTUPD, f->esp); gentries_update((gentries *)(uintptr_t)f->ecx); gc_pop(); }
    else { g_env[0]++; gc_push(GC_ENVUPD, f->esp); genv_update(); gc_pop(); }
}
/* ---- the step and the transition's fade (src/gframe.c, src/gfade.c): replace only (the game's update, the map change, the
 * draw records they queue: hybrid's state hash and D3D stream) ---- */
static long g_stp[4];    /* steps, fade updates, fade-dones, game updates (replaced) */
static void rep_step(hframe *f)
{
    if (f->h == &H[H_GSTEP]) { g_stp[0]++; gc_push(GC_STEP, f->esp); gstep_update(); gc_pop(); }
    else if (f->h == &H[H_GAME_UPDATE]) { g_stp[3]++; gc_push(GC_GUPD, f->esp); game_update(); gc_pop(); }
    else if (f->h == &H[H_PUMP]) { gc_push(GC_PUMP, f->esp); f->r_eax = (uint32_t)pump_frame(); gc_pop(); }
    else if (f->h == &H[H_FADE_UPDATE]) { g_stp[1]++; gc_push(GC_FADE, f->esp); fade_update((rflash *)(uintptr_t)f->ecx); gc_pop(); }
    else {
        g_stp[2]++;
        gc_push(GC_FADEDONE, f->esp);
        f->r_eax = (uint32_t)fade_done((int32_t)f->a[0], (const uint8_t *)(uintptr_t)f->a[1], (int32_t)f->a[2]);
        gc_pop();
    }
}
/* ---- the frame's render setup and clear (src/rscene.c: Direct3D — replace only), the ripples' ageing (src/rparticles.c:
 * pool frees and a draw record — replace only), a mesh's homing and transform (src/gupdate.c: full-state shadows over the
 * object's first 0x404 bytes / its world, inverse and identity flag) ---- */
static long g_u10[5];    /* render setups, clears, ripple updates, light uploads (replaced; [4] with point lights) */
static void rep_u10(hframe *f)
{
    if (f->h == &H[H_RENDER_SETUP]) { g_u10[0]++; f->r_eax = (uint32_t)rs_render_setup(f->a[0]); }
    else if (f->h == &H[H_RS_CLEAR]) { g_u10[1]++; f->r_eax = (uint32_t)rs_clear(f->a[0], f->a[1], f->a[2]); }
    else if (f->h == &H[H_RIPPLES_UPDATE]) { g_u10[2]++; ripples_update(); }
    else if (f->h == &H[H_LIGHTS_UPLOAD]) { g_u10[3]++; rs_lights_upload(); g_u10[4] += g_scene->lights != 0; }
    else if (f->h == &H[H_MESH_HOME]) mesh_home((gmeshobj *)(uintptr_t)f->ecx);
    else mesh_xform((gmeshobj *)(uintptr_t)f->ecx);
}
static void pre_mesh(hframe *f) { if ((f->buf = malloc(3 * sizeof(gmeshobj)))) memcpy(f->buf, (const void *)(uintptr_t)f->ecx, sizeof(gmeshobj)); }
static void post_mesh(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    gmeshobj *m = (gmeshobj *)(uintptr_t)f->ecx;
    uint8_t *pre = f->buf, *ret = pre + sizeof *m, *port = ret + sizeof *m;
    memcpy(ret, m, sizeof *m);
    memcpy(m, pre, sizeof *m);
    if (f->h == &H[H_MESH_HOME]) mesh_home(m); else mesh_xform(m);
    memcpy(port, m, sizeof *m);
    memcpy(m, ret, sizeof *m);
    f->h->compared++;
    if (memcmp(port, ret, sizeof *m)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "mesh %08x +%x: retail %02x port %02x", f->ecx, (unsigned)i, ret[i], port[i]);
    }
}
/* ---- a HUD object's update and colour (src/rhud.c: full-state shadows over the object and the ring's globals 0x57a128..
 * 0x57a13c — the pulse, the three angles, the rotation) ---- */
#define HUD_G 0x57a128u
#define HUD_GN 0x14u
typedef struct { rhud o; uint8_t g[HUD_GN]; } hud_snap;
static long g_hudu[7];   /* updates: calls, main, ring turned, ring wrapped, trail down, trail up, trail reached; colours */
static long g_hudc;
static void hud_take(hud_snap *s, uint32_t o) { memcpy(&s->o, (const void *)(uintptr_t)o, sizeof s->o); memcpy(s->g, (const void *)(uintptr_t)HUD_G, HUD_GN); }
static void hud_put(const hud_snap *s, uint32_t o) { memcpy((void *)(uintptr_t)o, &s->o, sizeof s->o); memcpy((void *)(uintptr_t)HUD_G, s->g, HUD_GN); }
static void pre_hudu(hframe *f) { if ((f->buf = malloc(3 * sizeof(hud_snap)))) hud_take(f->buf, f->ecx); }
static void post_hudu(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    hud_snap *pre = f->buf, *ret = pre + 1, *port = pre + 2;
    hud_take(ret, f->ecx);
    if (f->h == &H[H_HUD_UPDATE]) {
        float r0, r1; memcpy(&r0, pre->g + 0x10, 4); memcpy(&r1, ret->g + 0x10, 4);
        g_hudu[0]++;
        if (!pre->o.kind) { g_hudu[1]++; g_hudu[2] += r1 != r0; g_hudu[3] += r1 - r0 > 13.0f || r0 - r1 > 13.0f; }
        if (pre->o.hp_trail != pre->o.hp) { g_hudu[pre->o.hp_trail > pre->o.hp ? 4 : 5]++; g_hudu[6] += ret->o.hp_trail == ret->o.hp; }
    } else g_hudc++;
    hud_put(pre, f->ecx);
    if (f->h == &H[H_HUD_UPDATE]) hud_update((rhud *)(uintptr_t)f->ecx); else hud_color((rhud *)(uintptr_t)f->ecx);
    hud_take(port, f->ecx);
    hud_put(ret, f->ecx);
    f->h->compared++;
    if (memcmp(port, ret, sizeof *ret)) {
        const uint8_t *p = (const uint8_t *)port, *q = (const uint8_t *)ret;
        size_t i = 0; while (p[i] == q[i]) i++;
        diverged(f->h, "hud %08x %s+%x: retail %02x port %02x", f->ecx, i < sizeof(rhud) ? "obj" : "0x57a128",
                 (unsigned)(i < sizeof(rhud) ? i : i - sizeof(rhud)), q[i], p[i]);
    }
}
static void rep_hudu(hframe *f)
{
    if (f->h == &H[H_HUD_UPDATE]) { g_hudu[0]++; hud_update((rhud *)(uintptr_t)f->ecx); }
    else { g_hudc++; hud_color((rhud *)(uintptr_t)f->ecx); }
}
/* ---- the input poll (src/rinput.c: replace only — the devices are polled once; an entry hook, the frame's gate enters it) and
 * the stick's angle (a shadow over its three outputs) ---- */
static long g_inp[4];    /* polls replaced; stick angles compared, with the hat / a stick */
static void rep_inp(hframe *f)
{
    if (f->h == &H[H_INPUT_POLL]) { g_inp[0]++; input_poll(); }
    else {
        float v[4]; memcpy(v, &f->a[3], 16);
        stick_angle((float *)(uintptr_t)f->a[0], (float *)(uintptr_t)f->a[1], (int32_t *)(uintptr_t)f->a[2], v[0], v[1], v[2], v[3]);
    }
}
static void pre_stick(hframe *f)
{
    for (int i = 0; i < 3; i++) f->aux[i] = G32(f->a[i]);
}
static void post_stick(hframe *f)
{
    uint32_t ret[3], port[3];
    for (int i = 0; i < 3; i++) { ret[i] = G32(f->a[i]); *(uint32_t *)(uintptr_t)f->a[i] = f->aux[i]; }
    rep_inp(f);
    for (int i = 0; i < 3; i++) { port[i] = G32(f->a[i]); *(uint32_t *)(uintptr_t)f->a[i] = ret[i]; }
    f->h->compared++;
    g_inp[1]++;
    if (memcmp(ret, port, sizeof ret))
        diverged(f->h, "stick (%08x %08x): angle %08x/%08x mag %08x/%08x dir %u/%u", f->a[3], f->a[4], ret[0], port[0], ret[1], port[1],
                 ret[2], port[2]);
}
/* ---- the cursor (src/rcursor.c): its update replace only (a draw record, the input slot), its draw an entry hook (reached
 * through its record: D3D); the mouse's placement (the object), the clamp (its float, AL), the stick's slot write —
 * shadows ---- */
static long g_cur[5];    /* updates, draws replaced; placements, clamps, stick writes compared */
static void rep_cur(hframe *f)
{
    float x; memcpy(&x, &f->a[1], 4);
    switch (f->h - H) {
    case H_CURSOR_UPDATE: g_cur[0]++; cursor_update((rcursor *)(uintptr_t)f->ecx); break;
    case H_CURSOR_DRAW: g_cur[1]++; cursor_draw((drawrec *)(uintptr_t)f->a[0], (rcursor *)(uintptr_t)f->a[1]); break;
    case H_CURSOR_PLACE: cursor_place((rcursor *)(uintptr_t)f->ecx); break;
    case H_ADD_CLAMP01: f->r_eax = (f->r_eax & ~0xffu) | add_clamp01((float *)(uintptr_t)f->a[0], x); break;
    case H_CURSOR_STICK: { float a0, m; memcpy(&a0, &f->a[0], 4); memcpy(&m, &f->a[1], 4); cursor_stick(a0, m, (int32_t)f->a[2]); break; }
    case H_INPUT_CLEAR: input_clear(); break;
    case H_DEC_COUNTS: obj_dec_counts((void *)(uintptr_t)f->ecx); break;
    }
}
static int cur_region(hframe *f, uint8_t **p, size_t *n)
{
    switch (f->h - H) {
    case H_CURSOR_PLACE: *p = (uint8_t *)(uintptr_t)f->ecx; *n = sizeof(rcursor); return 1;
    case H_ADD_CLAMP01: *p = (uint8_t *)(uintptr_t)f->a[0]; *n = 4; return 1;
    case H_CURSOR_STICK: *p = (uint8_t *)(uintptr_t)(0x5db228u + 0x34u * G32(0x5db224u)); *n = sizeof(ginput); return 1;
    case H_INPUT_CLEAR: *p = (uint8_t *)(uintptr_t)(0x5db228u + 0x34u * G32(0x5db224u)); *n = sizeof(ginput); return 1;
    case H_DEC_COUNTS: *p = (uint8_t *)(uintptr_t)G32(f->ecx + 0xd0); *n = 8u * G32(f->ecx + 0xcc); return *n != 0;
    }
    return 0;
}
static void pre_cur(hframe *f)
{
    uint8_t *p; size_t n;
    if (!cur_region(f, &p, &n)) return;
    if ((f->buf = malloc(3 * n))) { f->n = n; memcpy(f->buf, p, n); }
}
static void post_cur(hframe *f)
{
    uint8_t *p = NULL; size_t n = 0;
    if (!f->buf || !cur_region(f, &p, &n)) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + n, *port = ret + n;
    memcpy(ret, p, n);
    memcpy(p, pre, n);
    const uint32_t eax = f->r_eax;
    rep_cur(f);
    const uint32_t peax = f->r_eax;
    f->r_eax = eax;
    memcpy(port, p, n);
    memcpy(p, ret, n);
    f->h->compared++;
    g_cur[f->h == &H[H_CURSOR_PLACE] ? 2 : f->h == &H[H_ADD_CLAMP01] ? 3 : 4]++;
    if (f->h == &H[H_ADD_CLAMP01] && (uint8_t)eax != (uint8_t)peax) diverged(f->h, "clamp: retail %u port %u", eax & 0xff, peax & 0xff);
    else if (memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        diverged(f->h, "%08x +%x: retail %02x port %02x", A(p), (unsigned)i, ret[i], port[i]);
    }
}
static long g_camu;      /* updates replaced */
static void rep_cam(hframe *f)
{
    if (f->h == &H[H_GCAM_TERMS]) gcam_terms_update((gcam *)(uintptr_t)f->ecx, (gcams *)(uintptr_t)f->a[0]);
    else if (f->h == &H[H_GCAMS_PICK]) f->r_eax = (f->r_eax & ~0xffu) | gcams_pick((gcams *)(uintptr_t)f->ecx, (int32_t *)(uintptr_t)f->a[0]);
    else { g_camu++; gc_push(GC_CAMUPD, f->esp); gcams_update((gcams *)(uintptr_t)f->ecx); gc_pop(); }
}
static void rep_rg_class(hframe *f)
{
    if (f->h == &H[H_GCAM_RESET]) { g_rgc[0]++; gcam_reset((gcam *)(uintptr_t)f->ecx); }
    else if (f->h == &H[H_GZONE_RESET]) { g_rgc[1]++; gzone_reset((gzone *)(uintptr_t)f->ecx); }
    else { g_rgc[2]++; gentry_reset((gentry *)(uintptr_t)f->ecx); }
}
/* ---- the camera transforms (src/rview.c): full-state shadows (the whole view block 0x5da630, 0x520 bytes / its planes:
 * retail's outcome saved, the pre-state put back, the port run, compared, retail's outcome put back) + replace; the
 * inverse square root (pure, st0) ---- */
#define RV_PLANES_OFF 0x4c0u
static void rv_run(hframe *f)
{
    if (f->h == &H[H_RV_BUILD]) rv_build();
    else if (f->h == &H[H_RV_PLANES]) rv_planes();
    else if (f->h == &H[H_RV_LOOK]) rv_look((const float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1], (const float *)(uintptr_t)f->a[2]);
    else rv_follow(a_f32(f->a[0]), a_f32(f->a[1]), (const float *)(uintptr_t)f->a[2], (const float *)(uintptr_t)f->a[3],
                   (const float *)(uintptr_t)f->a[4]);
}
static void pre_rv(hframe *f)
{
    const size_t n = f->h == &H[H_RV_PLANES] ? 0x60 : sizeof(rview);
    if ((f->buf = malloc(3 * n))) { f->n = n; memcpy(f->buf, (const uint8_t *)g_view + (n == 0x60 ? RV_PLANES_OFF : 0), n); }
}
static void post_rv(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    const size_t n = f->n, off = n == 0x60 ? RV_PLANES_OFF : 0;
    uint8_t *at = (uint8_t *)g_view + off, *pre = f->buf, *ret = pre + n, *port = ret + n;
    memcpy(ret, at, n);
    memcpy(at, pre, n);
    rv_run(f);
    memcpy(port, at, n);
    memcpy(at, ret, n);
    f->h->compared++;
    if (memcmp(port, ret, n)) {
        size_t i = 0; while (port[i] == ret[i]) i++;
        i &= ~(size_t)3;
        uint32_t r, p; memcpy(&r, ret + i, 4); memcpy(&p, port + i, 4);
        diverged(f->h, "%08x: retail %08x port %08x", 0x5da630u + (uint32_t)(off + i), r, p);
    }
}
static long g_rvb;       /* rv_build calls */
static long g_rvf;       /* rv_follow calls */
static void rep_rv(hframe *f) { g_rvb += f->h == &H[H_RV_BUILD]; g_rvf += f->h == &H[H_RV_FOLLOW]; rv_run(f); }
static uint32_t f32_bits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
static void post_inv_sqrt(hframe *f)
{
    const float p = inv_sqrt(a_f32(f->a[0])), r = (float)f->r_st0;
    f->h->compared++;
    if (f32_bits(p) != f32_bits(r)) diverged(f->h, "x %08x: retail %08x port %08x", f->a[0], f32_bits(r), f32_bits(p));
}
static void rep_inv_sqrt(hframe *f) { f->r_st0 = inv_sqrt(a_f32(f->a[0])); }
static void rep_ani_free(hframe *f) { ani_file *a = (ani_file *)(uintptr_t)f->ecx; g_af[0]++; g_af[1] += a->data != 0; ani_free(a); }

/* the vector turn / the throw's aim (gaim.c; cdecl): shadow on copies of the inputs (out may alias v), out and AL compared;
 * replace. The atan2 wrapper (st0) and the channel setters 0x424670 / 0x4246e0 / 0x424740 (thiscall; shadow: the channel as
 * retail left it kept, the port run on the one before, compared, retail's put back) */
static long g_aim[6];   /* turn, throw (reachable), atan2, target, offset, retarget */
static long g_lantern;  /* the lantern's draws (0x437f50, a draw callback: entry hook) */
static void rep_lantern(hframe *f) { g_lantern++; lantern_draw((drawrec *)(uintptr_t)f->a[0], f->a[1]); }
static void pre_aim(hframe *f)
{
    if (!(f->buf = malloc(64))) return;
    float *v = f->buf;
    if (f->h == &H[H_AIM_TURN]) {
        memcpy(v, (const void *)(uintptr_t)f->a[1], 12); memcpy(v + 3, (const void *)(uintptr_t)f->a[2], 12);
        memcpy(v + 6, (const void *)(uintptr_t)f->a[3], 12); memcpy(v + 9, (const void *)(uintptr_t)f->a[0], 12);
    } else {
        memcpy(v, (const void *)(uintptr_t)f->a[3], 12); memcpy(v + 3, (const void *)(uintptr_t)f->a[4], 12);
        memcpy(v + 9, (const void *)(uintptr_t)f->a[0], 12);
    }
}
static void post_aim(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    float *v = f->buf, out[3];
    memcpy(out, v + 9, 12);
    f->h->compared++;
    const uint32_t *ro = (const uint32_t *)(uintptr_t)f->a[0];
    if (f->h == &H[H_AIM_TURN]) {
        aim_turn(out, v, v + 3, v + 6, arg_f32(f, 4));
        if (memcmp(out, ro, 12)) diverged(f->h, "(max %g): retail %08x %08x %08x", arg_f32(f, 4), ro[0], ro[1], ro[2]);
    } else {
        const uint8_t r = aim_throw(out, arg_f32(f, 1), arg_f32(f, 2), v, v + 3, (uint8_t)f->a[5]);
        if (r != (uint8_t)f->r_eax || memcmp(out, ro, 12))
            diverged(f->h, "(speed %g g %g high %u): retail %u port %u", arg_f32(f, 1), arg_f32(f, 2), f->a[5] & 0xff, f->r_eax & 0xff, r);
    }
}
static void rep_aim(hframe *f)
{
    switch (f->h - H) {
    case H_AIM_TURN:
        g_aim[0]++;
        aim_turn((float *)(uintptr_t)f->a[0], (const float *)(uintptr_t)f->a[1], (const float *)(uintptr_t)f->a[2], (const float *)(uintptr_t)f->a[3],
                 arg_f32(f, 4));
        break;
    case H_AIM_THROW: {
        const uint8_t r = aim_throw((float *)(uintptr_t)f->a[0], arg_f32(f, 1), arg_f32(f, 2), (const float *)(uintptr_t)f->a[3],
                                    (const float *)(uintptr_t)f->a[4], (uint8_t)f->a[5]);
        g_aim[1] += r;
        f->r_eax = (f->r_eax & ~0xffu) | r;
        break;
    }
    case H_ATAN2_F: g_aim[2]++; f->r_st0 = atan2_f(arg_f32(f, 0), arg_f32(f, 1)); break;
    case H_CH_TARGET:
        g_aim[3]++;
        rs_channel_target((rchannel *)(uintptr_t)f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3), arg_f32(f, 4), arg_f32(f, 5),
                          (int32_t)f->a[6], (int32_t)f->a[7]);
        break;
    case H_CH_OFFSET: g_aim[4]++; rs_channel_offset((rchannel *)(uintptr_t)f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3)); break;
    default:
        g_aim[5]++;
        rs_channel_retarget((rchannel *)(uintptr_t)f->ecx, arg_f32(f, 0), arg_f32(f, 1), arg_f32(f, 2), arg_f32(f, 3), arg_f32(f, 4), arg_f32(f, 5));
        break;
    }
}
static void post_atan2(hframe *f)
{
    const double st0 = f->r_st0;
    const double p = atan2_f(arg_f32(f, 0), arg_f32(f, 1));
    f->h->compared++;
    if (memcmp(&st0, &p, 8)) diverged(f->h, "(%08x %08x): retail %.9g port %.9g", f->a[0], f->a[1], st0, p);
}
static void pre_ch(hframe *f) { if ((f->buf = malloc(sizeof(rchannel)))) memcpy(f->buf, (void *)(uintptr_t)f->ecx, sizeof(rchannel)); }
static void post_ch(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rchannel ret;
    memcpy(&ret, (void *)(uintptr_t)f->ecx, sizeof ret);
    memcpy((void *)(uintptr_t)f->ecx, f->buf, sizeof ret);
    rep_aim(f);
    g_aim[3 + (f->h - &H[H_CH_TARGET])]--;
    f->h->compared++;
    if (memcmp(&ret, (void *)(uintptr_t)f->ecx, sizeof ret)) diverged(f->h, "channel %08x", f->ecx);
    memcpy((void *)(uintptr_t)f->ecx, &ret, sizeof ret);
}
/* the channel blink 0x424800 and the shop's channel resets 0x40d600 / 0x416c70 (thiscall): shadow — the object as retail
 * left it kept, the port run on the bytes before, compared, retail's put back — and replace */
static long g_shr[3];
static size_t shr_n(hframe *f) { return f->h == &H[H_CH_BLINK] ? sizeof(rchannel) : f->h == &H[H_SH_URES_RESET] ? 0x2c0 : 0xa6c; }
static void rep_shr(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_CH_BLINK: g_shr[0]++; rs_channel_blink(o, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_SH_URES_RESET: g_shr[1]++; sh_ures_reset(o); break;
    default: g_shr[2]++; sh_icon_reset(o); break;
    }
}
static void pre_shr(hframe *f) { const size_t n = shr_n(f); if ((f->buf = malloc(n))) memcpy(f->buf, (void *)(uintptr_t)f->ecx, n); }
static void post_shr(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    const size_t n = shr_n(f);
    uint8_t *ret = malloc(n);
    if (!ret) { f->h->skipped++; return; }
    memcpy(ret, (void *)(uintptr_t)f->ecx, n);
    memcpy((void *)(uintptr_t)f->ecx, f->buf, n);
    rep_shr(f);
    g_shr[f->h - &H[H_CH_BLINK]]--;
    f->h->compared++;
    if (memcmp(ret, (void *)(uintptr_t)f->ecx, n)) diverged(f->h, "object %08x", f->ecx);
    memcpy((void *)(uintptr_t)f->ecx, ret, n);
    free(ret);
}
/* the channel's step 0x424ee0, flash 0x424830 (thiscall: the channel), hit test 0x424940 (pure): shadow — the channel as
 * retail left it (+ AL) kept, the port run on the bytes before, compared, retail's put back — and replace */
static long g_chs[5];
static void rep_chs(hframe *f)
{
    rchannel *c = (rchannel *)(uintptr_t)f->ecx;
    switch (f->h - H) {
    case H_CH_STEP: { const int r = rs_channel_step(c); g_chs[0]++; g_chs[1] += r; f->r_eax = (f->r_eax & ~0xffu) | (uint32_t)r; break; }
    case H_CH_FLASH: g_chs[2]++; rs_channel_flash(c, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    default: { const int r = rs_channel_hit(c, (int32_t)f->a[0], (int32_t)f->a[1]); g_chs[3]++; g_chs[4] += r;
               f->r_eax = (f->r_eax & ~0xffu) | (uint32_t)r; break; }
    }
}
static void post_chs(hframe *f)
{
    if (!f->buf) { f->h->skipped++; return; }
    rchannel ret;
    const uint32_t eax = f->r_eax;
    memcpy(&ret, (void *)(uintptr_t)f->ecx, sizeof ret);
    memcpy((void *)(uintptr_t)f->ecx, f->buf, sizeof ret);
    rep_chs(f);
    f->h->compared++;
    const int al = f->h != &H[H_CH_FLASH] && (uint8_t)eax != (uint8_t)f->r_eax;
    if (al || memcmp(&ret, (void *)(uintptr_t)f->ecx, sizeof ret)) {
        const uint32_t *a = (const uint32_t *)&ret, *b = (const uint32_t *)(uintptr_t)f->ecx;
        int k = 0;
        while (k < (int)(sizeof ret / 4) - 1 && a[k] == b[k]) k++;
        diverged(f->h, "channel %08x: AL retail %02x port %02x; +%02x retail %08x port %08x", f->ecx, (uint8_t)eax, (uint8_t)f->r_eax,
                 4 * k, a[k], b[k]);
    }
    memcpy((void *)(uintptr_t)f->ecx, &ret, sizeof ret);
    f->r_eax = eax;
    switch (f->h - H) { case H_CH_STEP: g_chs[0]--; break; case H_CH_FLASH: g_chs[2]--; break; default: g_chs[3]--; break; }
}

/* the pause menu's slot grids (src/gmgrid.c): the five updates (0x49bd50 calls them with the input record by value + the
 * selection word: entry hooks), their colour passes, re-layouts and cursor getters — replace (hybrid is the evidence) */
static long g_cnt_mg[21];
static void rep_mg(hframe *f)
{
    void *p = (void *)(uintptr_t)f->ecx;
    const int k = (int)(f->h - &H[H_MG_U9]);
    g_cnt_mg[k]++;
    ginput in;
    if (k < 5) memcpy(&in, f->a, sizeof in);
    int32_t *sel = (int32_t *)(uintptr_t)f->a[13];
    switch (f->h - H) {
    case H_MG_U9: rm_grid9_update(p, in, sel); break;
    case H_MG_U8: rm_grid8_update(p, in, sel); break;
    case H_MG_U15: rm_grid15_update(p, in, sel); break;
    case H_MG_U20: rm_grid20_update(p, in, sel); break;
    case H_MG_U12: rm_cgrid12_update(p, in, sel); break;
    case H_MG_T9: rm_grid9_tint(p, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_MG_T8: rm_grid8_tint(p, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_MG_T15: rm_grid15_tint(p, (uint8_t)f->a[0]); break;
    case H_MG_T15S: rm_grid15_tint_sel(p, (int32_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_MG_T20: rm_grid20_tint(p, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_MG_T12: rm_cgrid12_tint(p, (uint8_t)f->a[0], (uint8_t)f->a[1]); break;
    case H_MG_R9: rm_grid9_reset(p); break;
    case H_MG_R8: rm_grid8_reset(p); break;
    case H_MG_R15: rm_grid15_reset(p); break;
    case H_MG_R20: rm_grid20_reset(p); break;
    case H_MG_R12: rm_cgrid12_reset(p); break;
    case H_MG_C9: f->r_eax = A(rm_grid9_cursor(p, (float *)(uintptr_t)f->a[0])); break;
    case H_MG_C8: f->r_eax = A(rm_grid8_cursor(p, (float *)(uintptr_t)f->a[0])); break;
    case H_MG_C15: f->r_eax = A(rm_grid15_cursor(p, (float *)(uintptr_t)f->a[0])); break;
    case H_MG_C20: f->r_eax = A(rm_grid20_cursor(p, (float *)(uintptr_t)f->a[0])); break;
    default: f->r_eax = A(rm_cgrid12_cursor(p, (float *)(uintptr_t)f->a[0])); break;
    }
}

/* the pause menu's tab bar (src/gmpanel.c: its update — an entry hook, 0x49bd50's call — reset and cursor rect) and the save
 * list's / status panel's getters 0x49bd50 reads — replace (hybrid is the evidence) */
static long g_cnt_mp[6];
static void rep_mp(hframe *f)
{
    void *p = (void *)(uintptr_t)f->ecx;
    g_cnt_mp[f->h - &H[H_MP_TABS_U]]++;
    switch (f->h - H) {
    case H_MP_TABS_U: { ginput in; memcpy(&in, f->a, sizeof in); rm_tabs_update(p, in, (int32_t *)(uintptr_t)f->a[13]); break; }
    case H_MP_TABS_R: f->r_eax = rm_tabs_reset(p); break;
    case H_MP_TABS_C: f->r_eax = A(rm_tabs_rect(p, (float *)(uintptr_t)f->a[0])); break;
    case H_MP_SAVE_NAME: f->r_eax = (uint32_t)rm_save_name(p, (char *)(uintptr_t)f->a[0]); break;
    case H_MP_SAVE_C: f->r_eax = A(rm_save_rect(p, (float *)(uintptr_t)f->a[0])); break;
    default: f->r_eax = A(rm_status_rect(p, (float *)(uintptr_t)f->a[0], (int32_t)f->a[1])); break;
    }
}

static hook_t H[H_N] = {
    [H_NNK_HASH]        = { "nnk_hash",        0x4d2d30u, 0,  NULL,            post_nnk_hash,    rep_nnk_hash },
    [H_NNK_DECRYPT]     = { "nnk_decrypt",     0x4e5b00u, 0,  pre_nnk_decrypt, post_nnk_decrypt, rep_nnk_decrypt },
    [H_NNK_FIND]        = { "nnk_find",        0x4d36e0u, 4,  NULL,            post_nnk_find,    rep_nnk_find },
    [H_NNK_OPEN]        = { "nnk_open",        0x4d3820u, 4,  NULL,            NULL,             rep_nnk_open },
    [H_NNK_READ]        = { "nnk_read",        0x4d3240u, 12, NULL,            NULL,             rep_nnk_read },
    [H_PACER_MEASURE]   = { "pacer_measure",   0x4dd060u, 0,  pre_full,        post_measure,     rep_measure },
    [H_PACER_SUBSTEP]   = { "pacer_substep",   0x4dcf10u, 0,  pre_full,        post_substep,     rep_substep },
    [H_PACER_INIT]      = { "pacer_init",      0x4dd2a0u, 0,  pre_full,        post_init,        rep_init },
    [H_INI_INT]         = { "ini_int",         0x4c8f10u, 8,  NULL,            post_ini_int,     rep_gi, .entry = 1 },   /* replace: ginifile */
    [H_INI_FLOAT]       = { "ini_float",       0x4c8f80u, 8,  NULL,            post_ini_float,   rep_gi, .entry = 1 },
    [H_INI_STR]         = { "ini_str",         0x4c8ca0u, 16, NULL,            post_ini_str,     rep_gi, .entry = 1 },
    [H_RND_INIT]        = { "crandom_init",    0x4dedf0u, 4,  pre_rnd,         post_rnd,         rep_rnd },
    [H_RND_RELOAD]      = { "crandom_reload",  0x40c550u, 0,  pre_rnd,         post_rnd,         rep_rnd },
    [H_RND_U32]         = { "random_u32",      0x429050u, 0,  pre_rnd,         post_rnd,         rep_rnd },
    [H_RND_U15]         = { "random_u15",      0x40cfa0u, 0,  pre_rnd,         post_rnd,         rep_rnd },
    [H_RND_DISCARD]     = { "random_discard",  0x4dee40u, 0,  pre_rnd,         post_rnd,         rep_rnd },
    [H_DRAW_ALLOC]      = { "draw_alloc",      0x4dd6b0u, 0,  pre_alloc,       post_alloc,       rep_alloc },
    [H_DRAW_ALLOC_N]    = { "draw_alloc_n",    0x4dd6f0u, 0,  pre_alloc,       post_alloc,       rep_alloc },
    [H_DRAW_SORT_DEPTH] = { "draw_sort_depth", 0x4dd4d0u, 0,  pre_sort,        post_sort,        rep_sort },
    [H_DRAW_SORT_BATCH] = { "draw_sort_batch", 0x4dd5c0u, 0,  pre_sort,        post_sort,        rep_sort },
    [H_VB_CREATE]       = { "d3dvbuf_create",    0x4e0e10u, 24, NULL, NULL, rep_vb_create },
    [H_VB_LOCK_RING]    = { "d3dvbuf_lock_ring", 0x4e0ee0u, 16, NULL, NULL, rep_vb_lock_ring },
    [H_VB_UNLOCK]       = { "d3dvbuf_unlock",    0x4e0df0u, 0,  NULL, NULL, rep_vb_unlock },
    [H_VB_RELEASE]      = { "d3dvbuf_release",   0x4e10a0u, 0,  NULL, NULL, rep_vb_release },
    [H_IB_CREATE]       = { "d3dibuf_create",    0x4e0f70u, 20, NULL, NULL, rep_ib_create },
    [H_IB_LOCK]         = { "d3dibuf_lock",      0x4e0fe0u, 16, NULL, NULL, rep_ib_lock },
    [H_IB_LOCK_RING]    = { "d3dibuf_lock_ring", 0x4e1030u, 16, NULL, NULL, rep_ib_lock_ring },
    [H_IB_UNLOCK]       = { "d3dibuf_unlock",    0x4e0f50u, 0,  NULL, NULL, rep_ib_unlock },
    [H_IB_RELEASE]      = { "d3dibuf_release",   0x4e10e0u, 0,  NULL, NULL, rep_ib_release },
    [H_RS_TEX]          = { "rs_set_texture",      0x424aa0u, 0, NULL, NULL, rep_rs_tex },
    [H_RS_TSS]          = { "rs_set_tss",          0x442750u, 0, NULL, NULL, rep_rs_tss },
    [H_RS_SHADER]       = { "rs_bind_shader",      0x4d9e10u, 0, NULL, NULL, rep_rs_shader },
    [H_RS_INVALIDATE]   = { "rs_invalidate",       0x4e2cd0u, 0, NULL, NULL, rep_rs_invalidate },
    [H_RS_SAMPLER]      = { "rs_set_sampler",      0x43dba0u, 0, NULL, NULL, rep_rs_sampler },
    [H_RS_SELECT]       = { "rs_select",           0x4e1880u, 0, NULL, NULL, rep_rs_select },
    [H_RS_SELECT_CACHED] = { "rs_select_cached",   0x424a80u, 0, NULL, NULL, rep_rs_select_cached },
    [H_RS_DEFAULTS]     = { "rs_defaults",         0x4e1220u, 0, NULL, NULL, rep_rs_defaults },
    [H_RS_LOAD_SHADERS] = { "rs_load_shaders",     0x4ef700u, 0, NULL, NULL, rep_rs_load_shaders },
    [H_RS_RELEASE_SHADERS] = { "rs_release_shaders", 0x4ef650u, 0, NULL, NULL, rep_rs_release_shaders },
    [H_RS_UP_WORLD]     = { "rs_upload_world",     0x4d9e80u, 0, NULL, NULL, rep_rs_up_world },
    [H_RS_UP_LIGHTS]    = { "rs_upload_lights",    0x4da020u, 0, NULL, NULL, rep_rs_up_lights },
    [H_RS_UP_CAMERA]    = { "rs_upload_camera",    0x43bb30u, 0, NULL, NULL, rep_rs_up_camera },
    [H_RS_UP_CAMERA2]   = { "rs_upload_camera2",   0x4a2990u, 0, NULL, NULL, rep_rs_up_camera2 },
    [H_RS_MAT_SHADER]   = { "rs_material_shader",  0x4dae80u, 0, NULL, NULL, rep_rs_mat_shader },
    [H_RS_MESH_END]     = { "rs_mesh_end",         0x4e3e10u, 0, NULL, NULL, rep_rs_mesh_end },
    [H_RS_DRAW_MESH]    = { "rs_draw_mesh_rec",    0x4e4aa0u, 0, NULL, NULL, rep_rs_draw_mesh },
    [H_RS_FLUSH]        = { "rs_flush",            0x4dd9b0u, 0, NULL, NULL, rep_rs_flush, .entry = 1 },   /* the frame's gate */
    [H_RS_MESH_MATERIAL] = { "rs_mesh_material",   0x4e3e80u, 16, NULL, NULL, rep_rs_mesh_material },
    [H_RS_SET_STREAM]   = { "rs_set_stream",       0x4d8e40u, 0, NULL, NULL, rep_rs_set_stream },
    [H_RS_DIP]          = { "rs_draw_indexed",     0x427620u, 0, NULL, NULL, rep_rs_dip },
    [H_RS_FRUSTUM]      = { "rs_frustum_sphere",   0x427720u, 0, NULL, NULL, rep_rs_frustum },
    [H_RS_LIGHT_WORLD]  = { "rs_upload_light_world", 0x4da0c0u, 0, NULL, NULL, rep_rs_light_world },
    [H_RS_DRAW_MODEL]   = { "rs_draw_model",       0x4e4b10u, 12, NULL, NULL, rep_rs_draw_model },
    [H_RS_DRAW_MODEL_CULLED] = { "rs_draw_model_culled", 0x4e4800u, 12, NULL, NULL, rep_rs_draw_model_culled },
    [H_RS_WALK]         = { "rs_walk_models",      0x4e4e20u, 8, NULL, NULL, rep_rs_walk },
    [H_RS_WALK_CULLED]  = { "rs_walk_models_culled", 0x4e4e90u, 8, NULL, NULL, rep_rs_walk_culled },
    [H_RS_DRAW_TREE]    = { "rs_draw_tree",        0x4e4e70u, 4, NULL, NULL, rep_rs_draw_tree },
    [H_RS_DRAW_TREE_MORPHED] = { "rs_draw_tree_morphed", 0x4e4ee0u, 8, NULL, NULL, rep_rs_draw_tree_morphed },
    [H_RS_VB_TL_DS]     = { "rs_bind_vb_tl_ds",    0x4d9600u, 0, NULL, NULL, rep_rs_vb_tl_ds },
    [H_RS_VB_TL_D_T1]   = { "rs_bind_vb_tl_d_t1",  0x4d9680u, 0, NULL, NULL, rep_rs_vb_tl_d_t1 },
    [H_RS_VB_TL_DS_T1]  = { "rs_bind_vb_tl_ds_t1", 0x4d9700u, 0, NULL, NULL, rep_rs_vb_tl_ds_t1 },
    [H_RS_VB_TL_DS_T2]  = { "rs_bind_vb_tl_ds_t2", 0x4d9780u, 0, NULL, NULL, rep_rs_vb_tl_ds_t2 },
    [H_RS_VB_QUADS]     = { "rs_bind_vb_quads",    0x4d9860u, 0, NULL, NULL, rep_rs_vb_quads },
    [H_RS_IB0]          = { "rs_set_indices_0",    0x4d9980u, 0, NULL, NULL, rep_rs_ib0 },
    [H_RS_IB1]          = { "rs_set_indices_1",    0x4d99a0u, 0, NULL, NULL, rep_rs_ib1 },
    [H_RS_IB2]          = { "rs_set_indices_2",    0x4d99c0u, 0, NULL, NULL, rep_rs_ib2 },
    [H_RS_IB3]          = { "rs_set_indices_3",    0x4d99e0u, 0, NULL, NULL, rep_rs_ib3 },
    [H_RS_SCREEN_SCALE] = { "rs_screen_scale",     0x4d9460u, 0, pre_screen_scale, post_screen_scale, rep_screen_scale },
    [H_RS_ASPECT_X]     = { "rs_aspect_x",         0x4d7110u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_RS_ASPECT_Y]     = { "rs_aspect_y",         0x4d7130u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_RS_FIT]          = { "rs_fit",              0x4d71e0u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_RS_FIT_X]        = { "rs_fit_x",            0x4d74d0u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_RS_FIT_Y]        = { "rs_fit_y",            0x4d74f0u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_RS_CHANNEL_DRAW] = { "rs_channel_draw",     0x425500u, 0, NULL, NULL, rep_rs_channel },
    [H_VB_PUT]          = { "d3dvbuf_put",         0x42c970u, 12, NULL, NULL, rep_vb_put },
    [H_RT_SNAP]         = { "rt_snap",             0x4d93c0u, 0, pre_screen_scale, post_screen_scale, rep_rt_snap },
    [H_RT_DRAW]         = { "rt_draw",             0x4e0720u, 28, NULL, NULL, rep_rt_draw },
    [H_CRT_QSORT]       = { "crt_qsort",           0x4fbff0u, 0, pre_qsort, post_qsort, rep_qsort },
    [H_STR_PREFIX]      = { "str_prefix_nocase",   0x4c3560u, 0, NULL, post_str_prefix, rep_str_prefix },
    [H_STR_PARSE]       = { "str_parse_ints",      0x4c37a0u, 0, pre_str_parse, post_str_parse, rep_str_parse },
    [H_RECT_CLIP]       = { "rect_clip",           0x4c2120u, 0, pre_rect_clip, post_rect_clip, rep_rect_clip },
    [H_RT_TAG]          = { "rt_tag",              0x4df470u, 0, pre_rt_tag, post_rt_tag, rep_rt_tag },
    [H_RT_GLYPH_FIND]   = { "rt_glyph_find",       0x4ecab0u, 0, NULL, post_rt_glyph_find, rep_rt_glyph_find },
    [H_RT_GLYPH_SLOT]   = { "rt_glyph_slot",       0x4ecbb0u, 0, NULL, NULL, rep_rt_glyph_slot },
    [H_RT_GLYPH_COMPACT] = { "rt_glyph_compact",   0x4ecc10u, 0, NULL, NULL, rep_rt_glyph_compact },
    [H_RT_GLYPH]        = { "rt_glyph",            0x4ecc90u, 0, NULL, NULL, rep_rt_glyph },
    [H_RT_SPACES]       = { "rt_measure_spaces",   0x4df1b0u, 4, NULL, NULL, rep_rt_spaces },
    [H_RT_SET_FONT]     = { "rt_set_font",         0x4df550u, 8, NULL, NULL, rep_rt_set_font },
    [H_RT_BLIT]         = { "rt_blit",             0x4df2f0u, 20, NULL, NULL, rep_rt_blit },
    [H_RT_LAYOUT]       = { "rt_layout",           0x4dfcd0u, 4, NULL, NULL, rep_rt_layout },
    [H_RT_MEASURE]      = { "rt_measure",          0x4df680u, 4, NULL, NULL, rep_rt_measure },
    [H_STR_HEXDIGIT]    = { "str_hexdigit",        0x4c35b0u, 0, NULL, post_str_hexdigit, rep_str_hexdigit },
    [H_RF_BUILD]        = { "rf_build",            0x42dae0u, 0, NULL, post_rf_build, rep_rf_build },
    [H_RF_MEASURE]      = { "rf_measure",          0x42e200u, 0, NULL, post_rf_measure, rep_rf_measure },
    [H_RF_DRAW]         = { "rf_draw",             0x42e360u, 0, NULL, NULL, rep_rf_draw },
    [H_RF_SYS_MEASURE]  = { "rf_sys_measure",      0x42c860u, 0, NULL, post_rf_sys_measure, rep_rf_sys_measure },
    [H_RF_SYS_DRAW]     = { "rf_sys_draw",         0x42c9d0u, 0, NULL, NULL, rep_rf_sys_draw },
    [H_RS_COLOR_MUL]    = { "rs_color_mul",        0x416da0u, 0, NULL, post_rs_color_mul, rep_rs_color_mul },
    [H_STR_SUBST_FIND]  = { "str_subst_find",      0x446f50u, 0, NULL, post_str_subst_find, rep_str_subst_find },
    [H_STR_SUBST_APPLY] = { "str_subst_apply",     0x447270u, 0, pre_str_subst_apply, post_str_subst_apply, rep_str_subst_apply },
    [H_RS_CH_COLORS]    = { "rs_channel_colors",   0x4247c0u, 8, NULL, NULL, rep_rs_ch_colors },
    [H_RS_CH_FADE]      = { "rs_channel_fade",     0x4247e0u, 12, NULL, NULL, rep_rs_ch_fade },
    [H_RM_PANEL2]       = { "rm_panel_2rows",      0x40ee70u, 0, NULL, NULL, rep_rm },
    [H_RM_PANEL3A]      = { "rm_panel_3rows_a",    0x40f680u, 0, NULL, NULL, rep_rm },
    [H_RM_PANEL3B]      = { "rm_panel_3rows_b",    0x40ff60u, 0, NULL, NULL, rep_rm },
    [H_RM_GRID20]       = { "rm_grid20",           0x412c90u, 0, NULL, NULL, rep_rm },
    [H_RM_GRID9]        = { "rm_grid9",            0x414590u, 0, NULL, NULL, rep_rm },
    [H_RM_GRID8]        = { "rm_grid8",            0x415200u, 0, NULL, NULL, rep_rm },
    [H_RM_GRID15]       = { "rm_grid15",           0x416040u, 0, NULL, NULL, rep_rm },
    [H_RM_GAUGE]        = { "rm_gauge",            0x41ab30u, 0, NULL, NULL, rep_rm },
    [H_RM_PAIR]         = { "rm_pair",             0x41f310u, 0, NULL, NULL, rep_rm },
    [H_RM_STATUS]       = { "rm_status",           0x41b340u, 0, NULL, NULL, rep_rm },
    [H_RM_TABS]         = { "rm_tabs",             0x41e550u, 0, NULL, NULL, rep_rm },
    [H_RM_INFOBAR]      = { "rm_infobar_draw",     0x417200u, 0, NULL, NULL, rep_rm },
    [H_RM_CGRID12]      = { "rm_cgrid12",          0x4142b0u, 0, NULL, NULL, rep_rm },
    [H_RM_CGRID32]      = { "rm_cgrid32",          0x418f60u, 0, NULL, NULL, rep_rm },
    [H_RM_CGRID24]      = { "rm_cgrid24",          0x41a7d0u, 0, NULL, NULL, rep_rm },
    [H_RM_FLAG_GROUP]   = { "rm_flag_group",       0x4107e0u, 4, NULL, post_rm_flag_group, rep_rm_flag_group },
    [H_RM_FLAGS_PANEL]  = { "rm_flags_panel",      0x410980u, 0, NULL, NULL, rep_rm },
    [H_RM_SAVE_LIST]    = { "rm_save_list",        0x41d700u, 0, NULL, NULL, rep_rm },
    [H_RM_STATS]        = { "rm_stats_panel",      0x41c330u, 0x34, NULL, NULL, rep_rm_stats },
    [H_RM_STATS_PREVIEW] = { "rm_stats_preview",   0x41cea0u, 12, NULL, NULL, rep_rm_stats },
    [H_RM_STATS_PREVIEW_EQ] = { "rm_stats_preview_equip", 0x41d080u, 8, NULL, NULL, rep_rm_stats },
    [H_PS_EQUIP_FX]     = { "ps_equip_fx",         0x42e870u, 0, pre_ps_equip_fx, post_ps_equip_fx, rep_ps_equip_fx },
    [H_PS_STATS_WITH]   = { "ps_stats_with",       0x42eca0u, 0, NULL, post_ps_stats_with, rep_ps_stats_with },
    [H_RM_MENU]         = { "rm_menu_draw",        0x49c450u, 0, NULL, NULL, rep_rm_menu, .entry = 1 },
    [H_RS_QUAD]         = { "rs_quad",             0x4e5480u, 0, NULL, post_rs_quad, rep_rs_quad },
    [H_RS_CH_RESET]     = { "rs_channel_reset",    0x4245d0u, 0, pre_rs_ch_any, post_rs_ch_any, rep_rs_ch_any },
    [H_RS_CH_TEX]       = { "rs_channel_tex",      0x4248a0u, 4, pre_rs_ch_any, post_rs_ch_any, rep_rs_ch_any },
    [H_RS_CH_MODE]      = { "rs_channel_mode",     0x4248b0u, 4, pre_rs_ch_any, post_rs_ch_any, rep_rs_ch_any },
    [H_HUD_TEXT]        = { "hud_text",            0x444040u, 0, NULL, NULL, rep_hud_text },
    [H_HUD_TIME]        = { "hud_time",            0x444090u, 0, NULL, NULL, rep_hud_time, .fret = 1 },
    [H_HUD_DRAW]        = { "hud_draw",            0x4450b0u, 4, NULL, NULL, rep_hud_draw },
    [H_RS_CH_UV]        = { "rs_channel_uv",       0x424860u, 16, pre_rs_ch_uv, post_rs_ch_uv, rep_rs_ch_uv },
    [H_RS_CH_RECT]      = { "rs_channel_rect",     0x424630u, 24, pre_rs_ch_rect, post_rs_ch_rect, rep_rs_ch_rect },
    [H_RM_ICON15]       = { "rm_icon15",           0x49b950u, 0, NULL, post_rm_icon, rep_rm_icon },
    [H_RM_ICON20]       = { "rm_icon20",           0x49b970u, 0, NULL, post_rm_icon, rep_rm_icon },
    [H_PS_ITEM_PRICE]   = { "ps_item_price",       0x445960u, 0, NULL, post_ps_item_price, rep_ps_item_price },
    [H_RS_CH_TEXT]      = { "rs_channel_text",     0x4248c0u, 8, pre_rs_ch_any, post_rs_ch_any, rep_rs_ch_any },
    [H_SH_CGRID12]      = { "sh_cgrid12",          0x4230e0u, 0, NULL, NULL, rep_sh },
    [H_SH_CGRID4]       = { "sh_cgrid4",           0x423b70u, 0, NULL, NULL, rep_sh },
    [H_SH_LIST]         = { "sh_list",             0x421ef0u, 0, NULL, NULL, rep_sh },
    [H_SH_PANEL]        = { "sh_panel",            0x4243f0u, 0, NULL, NULL, rep_sh },
    [H_SH_PANEL2]       = { "sh_panel2",           0x4210b0u, 0, NULL, NULL, rep_sh },
    [H_SH_QTY]          = { "sh_qty",              0x420da0u, 0, NULL, NULL, rep_sh },
    [H_SH_UPGRADE]      = { "sh_upgrade",          0x40e9b0u, 0, NULL, NULL, rep_sh },
    [H_SH_UPANEL]       = { "sh_upanel",           0x40d570u, 0, NULL, NULL, rep_sh },
    [H_SH_URESULT]      = { "sh_uresult",          0x40cc20u, 0, NULL, NULL, rep_sh },
    [H_SH_DRAW]         = { "sh_draw",             0x49d520u, 0, NULL, NULL, rep_sh_draw, .entry = 1 },
    [H_RS_VB_QUADS_VS3] = { "rs_bind_vb_quads_vs3", 0x4dad80u, 0, NULL, NULL, rep_rs_vb_quads_vs3 },
    [H_VB_PUT2]         = { "d3dvbuf_put2",        0x428720u, 12, NULL, NULL, rep_vb_put2 },
    [H_HUD_QUADS]       = { "hud_quads",           0x4444e0u, 8, NULL, NULL, rep_hud },
    [H_HUD_GAUGE]       = { "hud_gauge",           0x444c10u, 8, NULL, NULL, rep_hud },
    [H_HUD_BAR]         = { "hud_bar",             0x444d60u, 0, NULL, NULL, rep_hud },
    [H_HUD_TASK]        = { "hud_task",            0x437d30u, 0, NULL, NULL, rep_hud, .entry = 1 },
    [H_CREDITS_DRAW]    = { "credits_draw",        0x40bd20u, 0, NULL, NULL, rep_credits_draw, .entry = 1 },   /* the frame's gate */
    [H_RS_CH_TEX_ID]    = { "rs_channel_tex_id",   0x424880u, 4, pre_rs_ch_any, post_rs_ch_any, rep_rs_ch_any },
    [H_PIC_DRAW]        = { "pic_draw",            0x4a5f50u, 0, NULL, NULL, rep_pic_draw, .entry = 1 },
    [H_APPROACH]        = { "approach",            0x4c6460u, 0, pre_approach, post_approach, rep_approach },
    [H_FMT_TIME]        = { "fmt_time",            0x4459a0u, 0, NULL, post_fmt_time, rep_fmt_time },
    [H_TITLE_RANK]      = { "title_rank",          0x4a0590u, 0, NULL, NULL, rep_title },
    [H_TITLE_DRAW]      = { "title_draw",          0x498a20u, 0, NULL, NULL, rep_title, .entry = 1 },
    [H_RS_GLOW]         = { "rs_upload_glow",      0x4d8fc0u, 0, NULL, NULL, rep_rs_glow },
    [H_RS_VB_TRIS_VS17] = { "rs_bind_vb_tris_vs17", 0x4dad00u, 0, NULL, NULL, rep_rs_vb_tris_vs17 },
    [H_BOSS1_DRAW]      = { "boss1_draw",          0x46f900u, 0, NULL, NULL, rep_boss1_draw, .entry = 1 },
    [H_FX_SPIN]         = { "fx_spin_draw",        0x4b7b10u, 0, NULL, NULL, rep_fx_spin, .entry = 1 },
    [H_FX_RIBBON]       = { "fx_ribbon_draw",      0x4bb280u, 0, NULL, NULL, rep_fx_ribbon, .entry = 1 },
    [H_SKY_DRAW]        = { "sky_draw",            0x498010u, 0, NULL, NULL, rep_sky_draw, .entry = 1 },
    [H_EFFECT_UPDATE]   = { "effect_update",       0x4284b0u, 0, NULL, NULL, rep_effect_update, .entry = 1 },   /* GoEffect's slot 2 */
    [H_POPUP_UPDATE]    = { "popup_update",        0x490800u, 0, NULL, NULL, rep_popup_update, .entry = 1 },   /* GoPopup's slot 2 */
    [H_SKY_UPDATE]      = { "sky_update",          0x4981a0u, 0, NULL, NULL, rep_sky_update, .entry = 1 },   /* GoSkyBox's slot 2: virtual calls */
    [H_ANIM_POSE]       = { "anim_pose",           0x4e3b80u, 0x18, NULL, NULL, rep_anim_pose },
    [H_ACTOR_DRAW]      = { "actor_draw",          0x429a00u, 0, NULL, NULL, rep_actor_draw, .entry = 1 },
    [H_BOSS1_PART]      = { "boss1_part_draw",     0x46fa20u, 0, NULL, NULL, rep_boss1_part, .entry = 1 },
    [H_FX_PARTICLE]     = { "fx_particle_draw",    0x4a47c0u, 0, NULL, NULL, rep_fx_particle, .entry = 1 },
    [H_POPUP_DRAW]      = { "popup_draw",          0x4905b0u, 0, NULL, NULL, rep_popup, .entry = 1 },
    [H_FX_BILL]         = { "fx_bill_draw",        0x4a4a00u, 0, NULL, NULL, rep_fx_bill, .entry = 1 },
    [H_FX_BILL_SHADOW]  = { "fx_bill_shadow_draw", 0x4a4c20u, 0, NULL, NULL, rep_fx_bill, .entry = 1 },
    [H_RS_FIT_WIDE]     = { "rs_fit_wide",         0x4d7570u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_RS_FIT_WIDE_Y]   = { "rs_fit_wide_y",       0x4d7850u, 0, NULL, post_fit, rep_fit, .fret = 1 },
    [H_TITLE_PREVIEW]   = { "title_preview_draw",  0x499010u, 0, NULL, NULL, rep_title_preview, .entry = 1 },
    [H_FLASH_DRAW]      = { "flash_draw",          0x4429d0u, 0, NULL, NULL, rep_flash, .entry = 1 },
    [H_BANNER_DRAW]     = { "banner_draw",         0x4b7780u, 0, NULL, NULL, rep_banner, .entry = 1 },
    [H_LOCUS_DRAW]      = { "locus_draw",          0x48de70u, 0, NULL, NULL, rep_locus, .entry = 1 },
    [H_LOCUS_TRAIL]     = { "locus_trail",         0x4ba860u, 0x14, NULL, NULL, rep_locus },
    [H_DIALOG_DRAW]     = { "dialog_draw",         0x49a9f0u, 0, NULL, NULL, rep_dialog, .entry = 1 },
    [H_DIALOG_CUE]      = { "dialog_cue_draw",     0x49dde0u, 0, NULL, NULL, rep_dialog },
    [H_RIPPLES_DRAW]    = { "particles_draw",      0x43bd80u, 0, NULL, NULL, rep_ripples, .entry = 1 },
    [H_VEC3_LEN]        = { "vec3_length",         0x403940u, 0, pre_vec3, post_vec3, rep_vec3, .fret = 1 },
    [H_VEC3_NORM]       = { "vec3_normalize",      0x4039a0u, 0, pre_vec3, post_vec3, rep_vec3, .fret = 1 },
    [H_GOXX_TRAIL]      = { "goxx_trail_draw",     0x4a5410u, 0, NULL, NULL, rep_goxx, .entry = 1 },
    [H_GOXX_FLARE]      = { "goxx_flare_draw",     0x4a5960u, 0, NULL, NULL, rep_goxx, .entry = 1 },
    [H_ANI_GET]         = { "ani_get",             0x401cd0u, 0, NULL, NULL, rep_ani_get },
    [H_ANI_LOAD]        = { "ani_load",            0x401540u, 4, pre_ani_load, post_ani_load, rep_vfs, .entry = 1 },   /* GC_ANIL */
    [H_ANI_FIND]        = { "ani_find",            0x4010e0u, 4, NULL, post_ani_find, rep_ani_find },
    [H_ANI_FRAME]       = { "ani_frame_index",     0x401120u, 12, NULL, post_ani_frame, rep_ani_frame },
    [H_ANITEX_CREATE]   = { "anitex_create",       0x4018f0u, 16, NULL, NULL, rep_anitex },
    [H_ANITEX_UPLOAD]   = { "anitex_upload",       0x401ef0u, 12, NULL, NULL, rep_anitex },
    [H_IMG32_CLEAR]     = { "img32_clear",         0x4c24c0u, 4, NULL, NULL, rep_img_clear },
    [H_IMG16_CLEAR]     = { "img16_clear",         0x4c4750u, 4, NULL, NULL, rep_img_clear },
    [H_IMG32_RLE]       = { "img32_rle",           0x401960u, 8, pre_img_rle, post_img_rle, rep_img_rle },
    [H_IMG16_RLE]       = { "img16_rle",           0x401ab0u, 8, pre_img_rle, post_img_rle, rep_img_rle },
    [H_WNDTEXT_DRAW]    = { "wndtext_draw",        0x49e040u, 0, NULL, NULL, rep_wndtext, .entry = 1 },
    [H_RD_ENUM]         = { "rd_enum_devices",     0x4f0500u, 4, pre_rd_enum, post_rd_enum, NULL },
    [H_RD_CLAMP]        = { "rd_enum_clamp",       0x4efa80u, 12, pre_rd_clamp, post_rd_clamp, NULL },
    [H_RD_CAPS]         = { "rd_cfg_caps",         0x4d6ed0u, 12, pre_rd_caps, post_rd_caps, NULL },
    [H_RD_INIT]         = { "rd_init",             0x4d8800u, 0, NULL, NULL, rep_rd_init },
    [H_FRAME_PRE]       = { "frame_pre",           0x4461d0u, 0, NULL, NULL, rep_frame_pre, .entry = 1 },   /* the frame's gate */
    [H_RS_SCENE_RESET]  = { "rs_scene_reset",      0x4d9110u, 0, pre_scene, post_scene, rep_scene },
    [H_RS_C3_RESET]     = { "rs_c3_reset",         0x4d91e0u, 0, pre_scene, post_scene, rep_scene },
    [H_RS_LIGHTS_RESET] = { "rs_lights_reset",     0x4dab30u, 0, pre_scene, post_scene, rep_scene },
    [H_GLOAD]           = { "gload",               0x4405c0u, 0, NULL, NULL, rep_gload, .entry = 1 },   /* frame_pre's gate */
    [H_GLOAD_CKPT]      = { "gload_ckpt",          0x4457f0u, 0, pre_gckpt, post_gckpt, rep_gckpt },
    [H_NNK_ENCRYPT]     = { "nnk_encrypt",         0x4e5070u, 0, pre_nnk_decrypt, post_nnk_encrypt, rep_nnk_encrypt },
    [H_FPU_SETUP]       = { "fpu_setup",           0x406760u, 0, pre_fpu, post_fpu, rep_fpu },
    [H_FOG_PARAM]       = { "fog_param",           0x43b2d0u, 16, NULL, post_fog_param, rep_fog_param },
    [H_FOG_SLOT]        = { "fog_slot",            0x43b210u, 0, pre_fog, post_fog, rep_fog_slot },
    [H_FOG_PUT]         = { "fog_put",             0x43b340u, 4, pre_fog, post_fog, rep_fog_put },
    [H_ANI_FREE]        = { "ani_free",            0x4010c0u, 0, NULL, NULL, rep_ani_free },
    [H_RV_BUILD]        = { "rv_build",            0x4c5dd0u, 0, pre_rv, post_rv, rep_rv },
    [H_RV_PLANES]       = { "rv_planes",           0x4c5290u, 0, pre_rv, post_rv, rep_rv },
    [H_INV_SQRT]        = { "inv_sqrt",            0x4e2e10u, 0, NULL, post_inv_sqrt, rep_inv_sqrt, .fret = 1 },
    [H_RV_LOOK]         = { "rv_look",             0x4c6150u, 0, pre_rv, post_rv, rep_rv },
    [H_GCAMS_RESET]     = { "gcams_reset",         0x4397e0u, 0, pre_rg, post_rg, rep_rg },
    [H_GCAMS_SLOT]      = { "gcams_slot",          0x439160u, 0, pre_rg, post_rg, rep_rg },
    [H_GCAMS_FIRST]     = { "gcams_first",         0x4391e0u, 0, pre_rg, post_rg, rep_rg },
    [H_FOG_RESET]       = { "fog_reset",           0x43b290u, 0, pre_rg, post_rg, rep_rg },
    [H_GENTRIES_RESET]  = { "gentries_reset",      0x43aaa0u, 0, pre_rg, post_rg, rep_rg },
    [H_GCAM_RESET]      = { "gcam_reset",          0x439940u, 0, NULL, NULL, rep_rg_class, .entry = 1 },
    [H_GZONE_RESET]     = { "gzone_reset",         0x43b8e0u, 0, NULL, NULL, rep_rg_class, .entry = 1 },
    [H_GENTRY_RESET]    = { "gentry_reset",        0x43b110u, 0, NULL, NULL, rep_rg_class, .entry = 1 },
    [H_BOX_TEST]        = { "box_test",            0x495150u, 0, NULL, post_box, rep_box },
    [H_BOX_TEST_ROT]    = { "box_test_rot",        0x4c6d50u, 0, NULL, post_box, rep_box },
    [H_BOX_CLAMP]       = { "box_clamp",           0x4c64d0u, 0, NULL, post_clamp, rep_clamp },
    [H_BOX_CLAMP_ROT]   = { "box_clamp_rot",       0x4c6e10u, 0, NULL, post_clamp, rep_clamp },
    [H_EASE]            = { "ease",                0x4e5650u, 0, NULL, post_ease, rep_ease, .fret = 1 },
    [H_EASE01]          = { "ease01",              0x4393e0u, 0, NULL, post_ease, rep_ease, .fret = 1 },
    [H_GCAM_SUBJECT]    = { "gcam_subject",        0x448f30u, 4, NULL, post_subject, rep_subject },
    [H_GSHAPE_XFORM]    = { "gshape_xform",        0x4394c0u, 8, pre_xform, post_xform, rep_xform },
    [H_GCAM_SPEC_EVAL]  = { "gcam_spec_eval",      0x439ac0u, 0x18, pre_xform, post_xform, rep_xform },
    [H_GCAM_TERMS]      = { "gcam_terms_update",   0x439d80u, 4, pre_cam, post_cam, rep_cam },
    [H_GCAMS_PICK]      = { "gcams_pick",          0x439e90u, 4, pre_cam, post_cam, rep_cam },
    [H_GCAMS_UPDATE]    = { "gcams_update",        0x43a240u, 0, pre_cam, post_cam, rep_cam, .tail = 1 },   /* 0x435a5b: jmp */
    [H_FOG_COLOR]       = { "fog_color",           0x43b430u, 0, pre_env, post_env, rep_env },
    [H_FOG_BLEND]       = { "fog_blend",           0x43b520u, 0, pre_env, post_env, rep_env },
    [H_GENTRY_EXIT]     = { "gentry_exit",         0x43acd0u, 4, pre_env, post_env, rep_env },
    [H_GENTRIES_UPDATE] = { "gentries_update",     0x43aeb0u, 0, NULL, NULL, rep_env },
    [H_GENV_UPDATE]     = { "genv_update",         0x435a30u, 0, NULL, NULL, rep_env, .entry = 1 },   /* 0x448f20's table: jmp edx */
    [H_GSTEP]           = { "gstep_update",        0x4390c0u, 0, NULL, NULL, rep_step, .entry = 1 },   /* the frame's gate */
    [H_FADE_UPDATE]     = { "fade_update",         0x443080u, 0, NULL, NULL, rep_step },
    [H_FADE_DONE]       = { "fade_done",           0x43ded0u, 0, NULL, NULL, rep_step },
    [H_GAME_UPDATE]     = { "game_update",         0x438230u, 0, NULL, NULL, rep_step, .entry = 1 },   /* the step's gate */
    [H_PUMP]            = { "pump_frame",          0x40ae90u, 0, NULL, NULL, rep_step },
    [H_RENDER_SETUP]    = { "rs_render_setup",     0x4dd770u, 0, NULL, NULL, rep_u10 },
    [H_RS_CLEAR]        = { "rs_clear",            0x4d7bc0u, 0, NULL, NULL, rep_u10 },
    [H_RIPPLES_UPDATE]  = { "ripples_update",      0x43c1e0u, 0, NULL, NULL, rep_u10 },
    [H_LIGHTS_UPLOAD]   = { "rs_lights_upload",    0x4daf50u, 0, NULL, NULL, rep_u10 },
    [H_MESH_HOME]       = { "mesh_home",           0x4362f0u, 0, pre_mesh, post_mesh, rep_u10 },
    [H_MESH_XFORM]      = { "mesh_xform",          0x48efd0u, 0, pre_mesh, post_mesh, rep_u10, .tail = 1 },   /* 0x43637c / 0x43641d: jmp */
    [H_INPUT_POLL]      = { "input_poll",          0x4d3fe0u, 0, NULL, NULL, rep_inp, .entry = 1 },   /* the frame's gate */
    [H_STICK_ANGLE]     = { "stick_angle",         0x4d3f00u, 0, pre_stick, post_stick, rep_inp },
    [H_CURSOR_UPDATE]   = { "cursor_update",       0x4352c0u, 0, NULL, NULL, rep_cur },
    [H_CURSOR_DRAW]     = { "cursor_draw",         0x435040u, 0, NULL, NULL, rep_cur, .entry = 1 },   /* its record */
    [H_CURSOR_PLACE]    = { "cursor_place",        0x434d00u, 0, pre_cur, post_cur, rep_cur },
    [H_ADD_CLAMP01]     = { "add_clamp01",         0x4c63e0u, 0, pre_cur, post_cur, rep_cur },
    [H_DEC_COUNTS]      = { "obj_dec_counts",      0x448da0u, 0, pre_cur, post_cur, rep_cur },
    [H_PARTICLE_UPDATE] = { "particle_update",     0x48ff70u, 0, NULL, NULL, rep_particle_update, .entry = 1 },   /* GoParticle's slot 2 */
    [H_DIALOG_UPDATE]   = { "dialog_update",       0x49b390u, 0, NULL, NULL, rep_dialog_update, .entry = 1 },   /* GoWndDialog's slot 2 */
    [H_WNDZZZ_UPDATE]   = { "wndzzz_update",       0x4a0ad0u, 0, NULL, NULL, rep_wndzzz_update, .entry = 1 },   /* GoWndZzz's slot 2 */
    [H_TA_START]        = { "ta_start",            0x4a0a20u, 0, NULL, NULL, rep_ta_start, .entry = 1 },   /* the game update's 0x438300 */
    [H_TITLE_EXTRA]     = { "title_extra",         0x49f300u, 0, NULL, NULL, rep_title_extra, .entry = 1 },   /* title_draw's 0x498d75 */
    [H_WNDZZZ_DRAW]     = { "wndzzz_draw",         0x49f0b0u, 0, NULL, NULL, rep_wndzzz_draw, .entry = 1 },   /* a draw callback */
    [H_TA_REC_STAGE]    = { "ta_rec_stage",        0x49eef0u, 0, NULL, NULL, rep_ta_rec, .entry = 1 },   /* the stage advance's 0x4a0a38 */
    [H_TA_REC_RUN]      = { "ta_rec_run",          0x49efa0u, 0, NULL, NULL, rep_ta_rec, .entry = 1 },   /* … 0x4a0a54 */
    [H_TITLE_PICK]      = { "title_mode_pick",     0x499bb0u, 0, NULL, NULL, rep_title_pick, .entry = 1 },   /* calls + tail jumps */
    [H_WNDZZZ_NEW]      = { "wndzzz_new",          0x49ead0u, 0, NULL, NULL, rep_wndzzz_class, .entry = 1 },
    [H_WNDZZZ_OPEN]     = { "wndzzz_open",         0x49ebb0u, 0, NULL, NULL, rep_wndzzz_class, .entry = 1 },
    [H_WNDZZZ_DEL]      = { "wndzzz_delete",       0x49f040u, 4, NULL, NULL, rep_wndzzz_class, .entry = 1 },   /* the vtable's slot 1 */
    [H_XX_DRIFT]        = { "xx_drift_update",     0x4a7bf0u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* GoXx sub 0 */
    [H_XX_FLOOR]        = { "xx_floor_update",     0x4a32a0u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 4 */
    [H_XX_BANNER]       = { "xx_banner_update",    0x4b7d00u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 14 */
    [H_XX_SPIN]         = { "xx_spin_update",      0x4b7d80u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 15 */
    [H_XX_ATTACK]       = { "xx_attack_update",    0x4b73d0u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 16 */
    [H_XX_PUFF]         = { "xx_puff_update",      0x4a7250u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 19 */
    [H_XX_LIGHT]        = { "xx_light_update",     0x4a3eb0u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 20 */
    [H_XX_SPRING]       = { "xx_spring_update",    0x4a19d0u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 18 */
    [H_XX_TRAIL]        = { "xx_trail_update",     0x4a9a20u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 3 */
    [H_XX_FLARE]        = { "xx_flare_update",     0x4aaf70u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 5 */
    [H_XX_PIC]          = { "xx_pic_update",       0x4ab220u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 8 */
    [H_XX_CLIMB]        = { "xx_climb_update",     0x4a4100u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 22 */
    [H_XX_ITEM]         = { "xx_item_update",      0x4ad530u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 1 (GC_XX1) */
    [H_XX_WAKES]        = { "xx_wakes_update",     0x4ac700u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 23 */
    [H_XX_MIRROR]       = { "xx_mirror_update",    0x4a20d0u, 0, NULL, NULL, rep_xx, .entry = 1 },   /* sub 26 (GC_XX26) */
    [H_RIPPLE_TURNED]   = { "ripple_spawn_turned", 0x43bbc0u, 0, NULL, NULL, rep_xx },
    [H_RIPPLE]          = { "ripple_spawn",        0x43bcf0u, 0, NULL, NULL, rep_xx },
    [H_ASTATE1]         = { "actor_state1",        0x44e870u, 0, NULL, NULL, rep_actor, .entry = 1 },   /* GoActor state 1 */
    [H_ASTATE0]         = { "actor_state0",        0x452730u, 0, NULL, NULL, rep_actor, .entry = 1 },   /* state 0 (the player) */
    [H_AMOVE]           = { "actor_move",          0x44a810u, 0, NULL, NULL, rep_ga, .entry = 1 },
    [H_APUSH]           = { "act_push",            0x44c4b0u, 0, NULL, NULL, rep_ga, .entry = 1 },
    [H_ADRAW]           = { "actor_draw_step",     0x452c10u, 0, NULL, NULL, rep_ga, .entry = 1 },
    [H_ATICK]           = { "act_tick",            0x44b810u, 0, NULL, NULL, rep_ga, .entry = 1 },
    [H_HIT]             = { "hit_test",            0x46f0a0u, 0, NULL, NULL, rep_hit, .entry = 1 },
    [H_HIT_PLAYER]      = { "hit_player",          0x46ee90u, 0, NULL, NULL, rep_hit, .entry = 1 },
    [H_HIT_ACTOR]       = { "hit_actor",           0x46efb0u, 0, NULL, NULL, rep_hit, .entry = 1 },
    [H_HIT_START]       = { "hit_start",           0x44c3c0u, 0x28, pre_hstart, post_hstart, rep_hit },
    [H_HIT_OBJECT]      = { "hit_object",          0x46d370u, 0, NULL, NULL, rep_hit, .entry = 1 },
    [H_ANG_WRAP]        = { "ang_wrap",            0x4e5b30u, 0, NULL, post_ang, rep_hit, .fret = 1 },
    [H_ANG_DELTA]       = { "ang_delta",           0x4e5b90u, 0, NULL, post_ang, rep_hit, .fret = 1 },
    [H_ANG_TURN]        = { "ang_turn",            0x4e5c00u, 0, NULL, post_ang, rep_hit, .fret = 1 },
    [H_ANG_NORM]        = { "ang_norm",            0x46f570u, 0, NULL, post_ang, rep_hit, .fret = 1 },
    [H_RAY_INIT]        = { "ray_init",            0x429160u, 8, pre_ga, post_ga, rep_ga },
    [H_SWEEP_INIT]      = { "sweep_init",          0x4497c0u, 12, pre_ga, post_ga, rep_ga },
    [H_COLL_TEST]       = { "coll_test",           0x46c450u, 0, pre_ga, post_ga, rep_ga },
    [H_CONTACT_SEEN]    = { "contact_seen",        0x46ca80u, 8, pre_ga, post_ga, rep_ga },
    [H_CHAN_BIAS]       = { "chan_bias",           0x4023c0u, 0, pre_ga, post_ga, rep_ga, .fret = 1 },
    [H_CHAN_UPLOAD]     = { "chan_upload",         0x4024a0u, 0, NULL, NULL, rep_ga },   /* D3D: replace only */
    [H_CHAN_QUAD]       = { "chan_quad",           0x4025b0u, 0x18, pre_ga, post_ga, rep_ga },
    [H_CHAN_FACE]       = { "chan_face",           0x403a70u, 4, pre_ga, post_ga, rep_ga },
    [H_SCREEN_UNSCALE]  = { "rs_screen_unscale",   0x4d9300u, 0, pre_ga, post_ga, rep_ga },
    [H_FALL_CURVE]      = { "actor_fall_curve",    0x434b60u, 0, pre_ga, post_ga, rep_ga, .fret = 1 },
    [H_ACTOR_SQRT]      = { "actor_sqrt",          0x402460u, 0, pre_ga, post_ga, rep_ga, .fret = 1 },
    [H_VEC3_EQ]         = { "actor_vec3_eq",       0x449780u, 0, pre_ga, post_ga, rep_ga },
    [H_MOT_VALUE]       = { "mot_value",           0x448ca0u, 0, pre_ga, post_ga, rep_ga },
    [H_RAY_CAST_A]      = { "ray_cast_a",          0x437aa0u, 0, pre_cast, post_cast, rep_cast },
    [H_RAY_CAST_C]      = { "ray_cast_c",          0x437bd0u, 0, pre_cast, post_cast, rep_cast },
    [H_RAY_TO_LOCAL]    = { "ray_to_local",        0x435f00u, 0xc, pre_cast, post_cast, rep_cast },
    [H_RAY_SET]         = { "ray_set",             0x435f90u, 8, pre_cast, post_cast, rep_cast },
    [H_RAY_HIT_WORLD]   = { "ray_hit_to_world",    0x4376b0u, 4, pre_cast, post_cast, rep_cast },
    [H_TRI_FINISH]      = { "tri_finish",          0x4375f0u, 0, pre_cast, post_cast, rep_cast },
    [H_PLANE_SET]       = { "plane_set",           0x437540u, 4, pre_cast, post_cast, rep_cast },
    [H_TRI_CENTER]      = { "tri_center",          0x435e90u, 0, pre_cast, post_cast, rep_cast, .tail = 1 },   /* 0x4375f0's jmp */
    [H_MESH_RAY_A]      = { "mesh_ray_a",          0x48ed20u, 4, pre_cast, post_cast, rep_cast },
    [H_MESH_RAY_C]      = { "mesh_ray_c",          0x48ed60u, 4, pre_cast, post_cast, rep_cast },
    [H_CNODE_RAY]       = { "cnode_ray",           0x4e9810u, 4, pre_cast, post_cast, rep_cast },
    [H_CPAIRS_PUSH]     = { "cpairs_push",         0x4e8c00u, 0, NULL, NULL, rep_cast },
    [H_CPAIRS_GROW]     = { "cpairs_grow",         0x4cc540u, 0, NULL, NULL, rep_cast },
    [H_CBOX_ENDS]       = { "cbox_ends_in",        0x4e8d10u, 8, pre_cast, post_cast, rep_cast },
    [H_CBOX_SEG]        = { "cbox_seg",            0x4e9090u, 0, pre_cast, post_cast, rep_cast },
    [H_CPAIRS_RAY]      = { "cpairs_ray",          0x4cd0e0u, 0, pre_cast, post_cast, rep_cast },
    [H_PLANE_RAY]       = { "plane_ray",           0x4cc9e0u, 8, pre_cast, post_cast, rep_cast },
    [H_TRI_HAS_POINT]   = { "tri_has_point",       0x4ccb80u, 8, pre_cast, post_cast, rep_cast },
    [H_RAY_TRI]         = { "ray_tri",             0x4e8140u, 0, pre_cast, post_cast, rep_cast },
    [H_VIEW_SEES]       = { "view_sees",           0x456380u, 0, NULL, post_vc, rep_vc },
    [H_VIEW_CONE]       = { "view_cone",           0x456210u, 0, NULL, post_vc, rep_vc },
    [H_PLAYER_DIE]      = { "player_die",          0x44ecf0u, 0, NULL, NULL, rep_pl },
    [H_PLAYER_LIVE]     = { "player_live",         0x452550u, 0, NULL, NULL, rep_pl },
    [H_PLAYER_LIVE1]    = { "player_live1",        0x452680u, 0, NULL, NULL, rep_pl },
    [H_XN_NEW]         = { "xx_new",            0x4a12e0u, 0, NULL, NULL, rep_xn },
    [H_XN_RANDOM_MOD]  = { "random_mod",        0x47e840u, 0, NULL, NULL, rep_xn },
    [H_XN_RAND_DIR]    = { "rand_dir_xz",       0x449bb0u, 0, NULL, NULL, rep_xn },
    [H_XN_RAND_RING]   = { "rand_ring_xz",      0x449c30u, 0, NULL, NULL, rep_xn },
    [H_XN_MAT_AXIS]    = { "mat_axis_angle",    0x4a2720u, 0, NULL, NULL, rep_xn },
    [H_XN_DRIFT]       = { "xx_drift_setup",    0x4a1390u, 4, NULL, NULL, rep_xn },
    [H_XN_ITEM]        = { "xx_item_setup",     0x4a8250u, 4, NULL, NULL, rep_xn },
    [H_XN_TRAIL]       = { "xx_trail_setup",    0x4a1540u, 4, NULL, NULL, rep_xn },
    [H_XN_FLOOR]       = { "xx_floor_setup",    0x4aa2c0u, 4, NULL, NULL, rep_xn },
    [H_XN_PUFF]        = { "xx_puff_setup",     0x4a1d30u, 4, NULL, NULL, rep_xn },
    [H_XN_DUST]        = { "xx_dust",           0x4a7dd0u, 0, NULL, NULL, rep_xn },
    [H_XN_SPARKLE]     = { "xx_sparkle",        0x4a80b0u, 0, NULL, NULL, rep_xn },
    [H_XN_BOUNCE]      = { "xx_bounce_burst",   0x4a9f90u, 0, NULL, NULL, rep_xn },
    [H_XN_SPLASH]      = { "xx_splash",         0x4aa710u, 0, NULL, NULL, rep_xn },
    [H_XN_BLOOD]       = { "xx_blood",          0x4aaa60u, 0, NULL, NULL, rep_xn },
    [H_XN_DRIP]        = { "xx_drip",           0x4aace0u, 0, NULL, NULL, rep_xn },
    [H_XN_PRINT]       = { "xx_footprint",      0x4aae70u, 0, NULL, NULL, rep_xn },
    [H_XN_ITEMS]       = { "xx_items",          0x4a8460u, 0, NULL, NULL, rep_xn },
    [H_XN_PICKUPS]     = { "xx_pickups",        0x4a87a0u, 0, NULL, NULL, rep_xn },
    [H_XN_PICKUPS_RGB] = { "xx_pickups_rgb",    0x4a8850u, 0, NULL, NULL, rep_xn },
    [H_XN_PUFFS]       = { "xx_puffs",          0x4ab970u, 0, NULL, NULL, rep_xn },
    [H_XN_BLOW]        = { "xx_blow_setup",     0x4ae9d0u, 4, NULL, NULL, rep_xn },
    [H_XN_PROJ]        = { "xx_projectile",     0x4b1fd0u, 0, NULL, NULL, rep_xn },
    [H_STEP_SE]         = { "act_step_se",         0x44b710u, 4, NULL, NULL, rep_pl },
    [H_GSH_PUT]        = { "shadow_put",        0x426b50u, 0, NULL, NULL, rep_gshadow },
    [H_GSH_DECAL]      = { "shadow_decal",      0x431990u, 0, NULL, NULL, rep_gshadow },
    [H_GSH_BLOB]       = { "shadow_blob",       0x4307e0u, 0, NULL, NULL, rep_gshadow },
    [H_GSH_MESH]       = { "mesh_decal",        0x48ece0u, 4, NULL, NULL, rep_gshadow },
    [H_GSH_CNODE]      = { "cnode_decal",       0x4e99f0u, 4, NULL, NULL, rep_gshadow },
    [H_GSH_CBOX]       = { "cbox_grown",        0x4e98b0u, 12, NULL, NULL, rep_gshadow },
    [H_GSH_TO_LOCAL]   = { "decal_to_local",    0x4300a0u, 12, NULL, NULL, rep_gshadow },
    [H_GSH_SET]        = { "decal_set",         0x430130u, 8, NULL, NULL, rep_gshadow },
    [H_GSH_TRIS]       = { "decal_tris",        0x430bc0u, 0, NULL, NULL, rep_gshadow, .entry = 1 },
    [H_PLS_STATE]      = { "pl_state",          0x450ad0u, 16, NULL, NULL, rep_pls },
    [H_PLS_ATTACK]     = { "pl_attack",         0x4501a0u, 4, NULL, NULL, rep_pls },
    [H_PLS_STATUS]     = { "pl_status",         0x4506b0u, 0, NULL, NULL, rep_pls },
    [H_PLS_SKIN]       = { "pl_skin",           0x44eb00u, 0, NULL, NULL, rep_pls },
    [H_PLS_ASO]        = { "aso_get",           0x4020a0u, 0, NULL, NULL, rep_pls },
    [H_PLS_ENV]        = { "snd_env_set",       0x4d5d90u, 0, NULL, NULL, rep_pls },
    [H_PLS_SWORD]      = { "pl_sword_pick",     0x44eb70u, 4, NULL, NULL, rep_pls },
    [H_PLS_COMBO]      = { "pl_combo_clear",    0x44eb50u, 0, NULL, NULL, rep_pls },
    [H_PLS_FOLLOW]     = { "xx_follow_set",     0x4a26a0u, 4, NULL, NULL, rep_pls },
    [H_XNL_TRIS]       = { "xx_decal_tris",     0x4a2dd0u, 0, NULL, NULL, rep_gxxnew, .entry = 1 },
    [H_XNL_AIM]        = { "mat_aim",           0x41fad0u, 0, NULL, NULL, rep_gxxnew },
    [H_XNL_ATK]        = { "xx_attack_setup",   0x4b75f0u, 4, NULL, NULL, rep_gxxnew },
    [H_XNL_PROJ]       = { "xx_proj_setup",     0x4b1a10u, 4, NULL, NULL, rep_gxxnew },
    [H_XNL_WADE]       = { "xx_wade_setup",     0x4ae810u, 4, NULL, NULL, rep_gxxnew },
    [H_PT_STEP]        = { "particle_step",     0x42a760u, 4, NULL, NULL, rep_gparticle },
    [H_PT_CSCALE]      = { "curve_scale",       0x426c50u, 0, NULL, post_gparticle, rep_gparticle, .fret = 1 },
    [H_PT_CURVE]       = { "ptcurve_at",        0x427b90u, 0, NULL, post_gparticle, rep_gparticle, .fret = 1 },
    [H_PT_ALPHA]       = { "rgba_alpha_mul",    0x427540u, 0, NULL, post_gparticle, rep_gparticle },
    [H_PLI_STADD]      = { "status_add",        0x44f620u, 0, NULL, NULL, rep_pli },
    [H_PLI_CURE]       = { "status_cure",       0x44e990u, 0, NULL, NULL, rep_pli },
    [H_PLI_REVIVE]     = { "pl_revive",         0x44ef90u, 0, NULL, NULL, rep_pli },
    [H_PLI_ITEM]       = { "item_use",          0x446590u, 0, NULL, NULL, rep_pli },
    [H_PLI_RETRY]      = { "game_retry",        0x437710u, 0, NULL, NULL, rep_pli, .entry = 1 },
    [H_PLI_TITLE]      = { "game_title",        0x436480u, 0, NULL, NULL, rep_pli, .entry = 1 },
    [H_PLI_BANNER]     = { "banner_setup",      0x4b7180u, 4, NULL, NULL, rep_pli },
    [H_PLI_DNEW]       = { "dialog_new",        0x49a7e0u, 0, NULL, NULL, rep_pli },
    [H_PLI_DSETUP]     = { "dialog_setup",      0x49a2f0u, 12, NULL, NULL, rep_pli },
    [H_PLI_DADD]       = { "dialog_add",        0x49a4a0u, 8, NULL, NULL, rep_pli },
    [H_PLI_DLAYOUT]    = { "dialog_layout",     0x49a500u, 0, NULL, NULL, rep_pli },
    [H_PLI_DINPUT]     = { "dialog_input",      0x49a7b0u, 4, NULL, NULL, rep_pli },
    [H_PLI_RTINIT]     = { "rt_init",           0x4df220u, 0, NULL, NULL, rep_pli },
    [H_PLI_PNEW]       = { "popup_new",         0x490520u, 0, NULL, NULL, rep_pli },
    [H_PLI_PSET]       = { "popup_set",         0x4901f0u, 16, NULL, NULL, rep_pli },
    [H_PLI_FLASH]      = { "flash_out",         0x4426e0u, 0, NULL, NULL, rep_pli },
    [H_AN_NEW]         = { "actor_new",         0x449c80u, 0, NULL, NULL, rep_actnew },
    [H_AN_ID]          = { "actor_id",          0x43ec30u, 0, NULL, NULL, rep_actnew },
    [H_AN_INIT]        = { "actor_init",        0x449d20u, 20, NULL, NULL, rep_actnew },
    [H_AN_ANIM]        = { "actor_anim_init",   0x449b20u, 0, NULL, NULL, rep_actnew },
    [H_AN_CHAN]        = { "chan_init",         0x4042c0u, 4, NULL, NULL, rep_actnew },
    [H_AN_CHANREL]     = { "chan_release",      0x402390u, 0, NULL, NULL, rep_actnew, .tail = 1 },
    [H_AN_PRELOAD]     = { "actor_preload",     0x449050u, 0, NULL, NULL, rep_actnew },
    [H_AN_FXPRE]       = { "fx_preload",        0x443270u, 0, NULL, NULL, rep_actnew },
    [H_AN_RIBBON]      = { "xx_ribbon_setup",   0x4a7610u, 4, NULL, NULL, rep_actnew },
    [H_AN_SPAWNC]      = { "actor_spawn_child", 0x453e80u, 20, NULL, NULL, rep_actnew },
    [H_AN_SPAWN]       = { "actor_spawn",       0x453bf0u, 0, NULL, NULL, rep_actnew },
    [H_AN_PLPLACE]     = { "player_place",      0x43f4a0u, 0, NULL, NULL, rep_actnew },
    [H_AN_MAPPLACE]    = { "map_place",         0x43f670u, 0, NULL, NULL, rep_actnew },
    [H_AN_KIND]        = { "kind_find",         0x440ac0u, 0, NULL, NULL, rep_actnew },
    [H_AN_PATHSET]     = { "actor_path_set",    0x448fb0u, 12, NULL, NULL, rep_actnew },
    [H_AN_PATHPICK]    = { "actor_path_pick",   0x44b650u, 4, NULL, NULL, rep_actnew },
    [H_AN_CURTURN]     = { "cursor_turn",       0x434c40u, 4, NULL, NULL, rep_actnew },
    [H_AN_DTOR]        = { "actor_dtor",        0x448e20u, 0, NULL, NULL, rep_actnew },
    [H_AN_DELETE]      = { "actor_delete",      0x4498a0u, 4, NULL, NULL, rep_actnew, .entry = 1 },
    [H_GL_UPDATE]      = { "locus_update",      0x48dfd0u, 0, NULL, NULL, rep_glocus, .entry = 1 },
    [H_GL_KEY]         = { "locus_key",         0x4ba760u, 12, pre_glocus, post_glocus, rep_glocus },
    [H_GL_SPARK]       = { "spark_burst",       0x4aa130u, 0, NULL, NULL, rep_glocus },
    [H_GL_CHORD]       = { "rand_chord",        0x4def10u, 0, pre_glocus, post_glocus, rep_glocus },
    [H_GL_AIM]         = { "xx_aim_setup",      0x4b0680u, 4, NULL, NULL, rep_glocus },
    [H_GL_GROUND]      = { "aim_ground",        0x4afa30u, 0, pre_glocus, post_glocus, rep_glocus },
    [H_GL_RANK]        = { "aim_rank",          0x4ae7f0u, 0, NULL, NULL, rep_glocus, .entry = 1 },
    [H_SCB_XSO_PTR]    = { "xso_ptr",           0x490a80u, 8, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_SCR_VAR]    = { "scr_var",           0x490af0u, 8, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_SCR_UNLOCK] = { "scr_unlock",        0x490db0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_NAME_FREE] = { "scr_name_free",     0x491140u, 4, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_BOSS_IDLE]  = { "boss_idle",         0x496660u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_NO_WINDOW]  = { "no_window",         0x497470u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_FLASH_AT_TARGET] = { "flash_at_target",   0x490a50u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_CAMS_LERP_SET] = { "cams_lerp_set",     0x490990u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_CAM_LERP_TO] = { "cam_lerp_to",       0x490e20u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_CAM_LERP_BACK] = { "cam_lerp_back",     0x490e60u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_CAM_FORCE_BLEND] = { "cam_force_blend",   0x490f00u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_LANTERN_SET] = { "lantern_set",       0x43d540u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_CLIP_SET]   = { "clip_set",          0x43d560u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_RGBA_UNPACK] = { "rgba_unpack",       0x4c7560u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_LIGHT_AMB_SET] = { "light_amb_set",     0x4458a0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_LIGHT_DIR_SET] = { "light_dir_set",     0x446d10u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_GS_FADE_OUT] = { "gs_fade_out",       0x443340u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_ACH_HP]     = { "ach_hp",            0x4c01c0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_ACH_1]      = { "ach_1",             0x4c0250u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_ACH_3]      = { "ach_3",             0x4c02b0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_ACH_5]      = { "ach_5",             0x4c0310u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_ACTOR_BY_SID] = { "actor_by_sid",      0x43ebf0u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_SCR_ACTOR_KILL] = { "scr_actor_kill",    0x4947d0u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_TALK] = { "scr_actor_talk",    0x4947f0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_JUMP] = { "scr_actor_jump",    0x4949a0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_WALKING] = { "scr_actor_walking", 0x494b90u, 4, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_SCR_ACTOR_FLAG10] = { "scr_actor_flag10",  0x494bd0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_FLAG40] = { "scr_actor_flag40",  0x494d00u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_POSE] = { "scr_actor_pose",    0x494d40u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_ATTACK] = { "scr_actor_attack",  0x494da0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_TURN] = { "scr_actor_turn",    0x494ed0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_MODE400] = { "scr_actor_mode400", 0x495020u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_PLAIN] = { "scr_actor_plain",   0x495080u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_KIND_PRELOAD] = { "scr_kind_preload",  0x4950e0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_NEW] = { "scr_actor_new",     0x4952a0u, 16, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ACTOR_IN_BOX] = { "scr_actor_in_box",  0x495500u, 12, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_SCR_ACTOR_POPUP] = { "scr_actor_popup",   0x495580u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_PL_RESET]   = { "pl_reset",          0x4504c0u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_PL_LEVEL_SET] = { "pl_level_set",      0x42f310u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_KILL] = { "scr_mesh_kill",     0x495b50u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_FADE] = { "scr_mesh_fade",     0x495bb0u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_ALPHA] = { "scr_mesh_alpha",    0x495c00u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_HOME] = { "scr_mesh_home",     0x495cb0u, 16, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_MOVE] = { "scr_mesh_move",     0x495d10u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_DROP] = { "scr_mesh_drop",     0x495d40u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_COLL] = { "scr_mesh_coll",     0x495d70u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MESH_STILL] = { "scr_mesh_still",    0x495da0u, 4, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_PATH_SLASHES] = { "path_slashes",      0x4c3640u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_PATH_DIR]   = { "path_dir",          0x4c3c20u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_BOX_ORDER]  = { "box_order",         0x4c6580u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_DEG_WRAP_RAD] = { "deg_wrap_rad",      0x445700u, 0, pre_gscrb, post_gscrb, rep_gscrb, .fret = 1 },
    [H_SCB_MAP_FIND]   = { "map_find",          0x440b30u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_ANIM_CTL_NEW] = { "anim_ctl_new",      0x4e8ae0u, 0, NULL, NULL, rep_gscrb, .entry = 1 },
    [H_SCB_SKY_NEW]    = { "sky_new",           0x497f80u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_MESH_NEW]   = { "mesh_new",          0x48f090u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_MESH_COLL_SET] = { "mesh_coll_set",     0x48ec70u, 16, NULL, NULL, rep_gscrb },
    [H_SCB_MAP_OBJS_LOAD] = { "map_objs_load",     0x43ecd0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_MAP_FX_LOAD] = { "map_fx_load",       0x43f110u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_REGION_BOUNDS] = { "region_bounds",     0x43ae30u, 16, NULL, NULL, rep_gscrb },
    [H_SCB_GENTRY_SETUP] = { "gentry_setup",      0x43aad0u, 36, NULL, NULL, rep_gscrb },
    [H_SCB_GENTRIES_ADD] = { "gentries_add",      0x43b070u, 24, NULL, NULL, rep_gscrb },
    [H_SCB_MAP_EXITS_LOAD] = { "map_exits_load",    0x4402c0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_WARP]   = { "scr_warp",          0x42e4f0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_XX_BANNER_BY_NAME] = { "xx_banner_by_name", 0x4914a0u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_FX_MOVE_SET] = { "fx_move_set",       0x426dc0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_FX_MOVING]  = { "fx_moving",         0x491190u, 16, NULL, NULL, rep_gscrb },
    [H_SCB_FX_AT]      = { "fx_at",             0x491240u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_MODEL_NODE] = { "model_node",        0x4e67d0u, 4, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_MESH_NODE]  = { "mesh_node",         0x48eda0u, 4, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_XX_SPRITE_SETUP] = { "xx_sprite_setup",   0x4a3810u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_XX_NODE_SPRITE] = { "xx_node_sprite",    0x495730u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_XX_ITEM_DROP] = { "xx_item_drop",      0x4a88f0u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_XX_FLARE_SETUP] = { "xx_flare_setup",    0x4a1730u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_XX_S24_SETUP] = { "xx_s24_setup",      0x4a1f90u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_XX_SHADE_SETUP] = { "xx_shade_setup",    0x4a1ff0u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_XX_CLIMB_SETUP] = { "xx_climb_setup",    0x4a4070u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_XX_MIRROR_SETUP] = { "xx_mirror_setup",   0x4a7a30u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_PIC_FIND]   = { "pic_find",          0x497860u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_PIC_MOVE]   = { "pic_move",          0x4978e0u, 20, NULL, NULL, rep_gscrb },
    [H_SCB_PIC_ORDER]  = { "pic_order",         0x4979a0u, 8, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_WND_OPENING] = { "scr_wnd_opening",   0x496de0u, 0, pre_gscrb, post_gscrb, rep_gscrb },
    [H_SCB_SCR_WND_PICK] = { "scr_wnd_pick",      0x496f60u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_DIALOG_CANCEL_LABEL] = { "dialog_cancel_label", 0x49a360u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_WND_CANCEL] = { "scr_wnd_cancel",    0x496f90u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_DIALOG_PROMPT] = { "dialog_prompt",     0x49a950u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MSG]    = { "scr_msg",           0x497490u, 12, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_ASK]    = { "scr_ask",           0x497770u, 0, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_SHOP]   = { "scr_shop",          0x496fc0u, 4, NULL, NULL, rep_gscrb },
    [H_SCB_SCR_MENU]   = { "scr_menu",          0x496fd0u, 0, NULL, NULL, rep_gscrb },
    [H_SA_LOOKOBJ]  = { "sa_look_obj",      0x494820u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_LOOKAT]   = { "sa_look_at",       0x494870u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_LOOKYAW]  = { "sa_look_yaw",      0x4948b0u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_HEADING]  = { "sa_heading",       0x494900u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_HEADTO]   = { "sa_head_to",       0x494940u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_PLACE]    = { "sa_place",         0x494a00u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_SHADOW]   = { "sa_shadow",        0x494a30u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_WALK]     = { "sa_walk_to",       0x494a70u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_SA_WALK3]    = { "sa_walk3_to",      0x494ad0u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_SA_ALIVE]    = { "sa_alive",         0x494b50u, 4,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_EXITS]    = { "sa_exits",         0x494c10u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_MOTION]   = { "sa_motion",        0x494c50u, 8,    NULL, NULL, rep_gscra },
    [H_SA_EMOTION]  = { "sa_emotion",       0x494cd0u, 0xc,  NULL, NULL, rep_gscra },
    [H_SA_STEPS]    = { "sa_steps",         0x494d70u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_NOHIT]    = { "sa_no_hit",        0x494dd0u, 8,    NULL, NULL, rep_gscra },
    [H_SA_WANDER]   = { "sa_wander",        0x494e00u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_SA_SOLID]    = { "sa_solid",         0x494e70u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_SHOT]     = { "sa_shot",          0x494ef0u, 0x58, NULL, NULL, rep_gscra },
    [H_SA_FADE]     = { "sa_fade",          0x494fb0u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_SA_U394]     = { "sa_unk394",        0x495060u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_TINT]     = { "sa_tint",          0x4950b0u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SA_NEW]      = { "sa_new",           0x4951d0u, 8,    NULL, NULL, rep_gscra },
    [H_SA_NEAR]     = { "sa_near",          0x495400u, 0xc,  pre_gscra, post_gscra, rep_gscra },
    [H_SA_NEARCYL]  = { "sa_near_cyl",      0x495470u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_SA_EFFECT]   = { "sa_effect",        0x4912b0u, 0x1c, NULL, NULL, rep_gscra },
    [H_SA_SE]       = { "sa_se",            0x443e10u, 0,    NULL, NULL, rep_gscra },
    [H_PL_AURASOFF] = { "pl_auras_off",     0x44e9c0u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_PL_REVIVEALL]= { "pl_revive_all",    0x446d90u, 0,    NULL, NULL, rep_gscra },
    [H_STATS_TINT]  = { "stats_tint",       0x42e810u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_EMO_NEW]     = { "emotion_new",      0x449a00u, 8,    NULL, NULL, rep_gscra },
    [H_EMO_CTOR]    = { "emotion_ctor",     0x48db50u, 0,    NULL, NULL, rep_gscra },
    [H_EMO_EXPIRE]  = { "emotion_expire",   0x48d730u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_EMO_SET]     = { "emotion_set",      0x48d750u, 0xc,  pre_gscra, post_gscra, rep_gscra },
    [H_EMO_DELETE]  = { "emotion_delete",   0x48d780u, 4,    NULL, NULL, rep_gscra, .entry = 1 },
    [H_SM_COLLIDES] = { "sm_collides",      0x495b80u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SM_ANIM]     = { "sm_anim",          0x495c20u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_SM_NODEFX]   = { "sm_node_fx",       0x496590u, 0xc,  NULL, NULL, rep_gscra },
    [H_ANIM_SEEK]   = { "anim_seek",        0x4e8610u, 4,    pre_gscra, post_gscra, rep_gscra },
    [H_SX_FADEOUT]  = { "sx_fade_out",      0x4978c0u, 4,    pre_gscra, post_gscra, rep_gscra },
    [H_SX_COLORS]   = { "sx_colors",        0x497960u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SX_FADESPD]  = { "sx_fade_speed",    0x4979c0u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SX_PICTURE]  = { "sx_picture",       0x4979e0u, 8,    NULL, NULL, rep_gscra },
    [H_PIC_SETUP]   = { "pic_setup",        0x4a3bf0u, 4,    NULL, NULL, rep_gscra },
    [H_IMG_KIND]    = { "img_kind",         0x4a17e0u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_IMG_V2]      = { "img_v2",           0x4a1870u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_IMG_BIND]    = { "img_bind",         0x495650u, 4,    NULL, NULL, rep_gscra },
    [H_SX_SUB9]     = { "sx_sub9",          0x4958c0u, 0,    NULL, NULL, rep_gscra },
    [H_XX_SUB9]     = { "xx_sub9_setup",    0x4a18b0u, 4,    pre_gscra, post_gscra, rep_gscra },
    [H_XX_WAKESSET] = { "xx_wakes_setup",   0x4a1f30u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_SB_CMD]      = { "sb_cmd",           0x4967a0u, 8,    NULL, NULL, rep_gscra },
    [H_SB_IDLE]     = { "sb_idle",          0x496700u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_BOSS7_MOVING]= { "boss7_moving",     0x495b10u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_SCENE_CHAIN] = { "scene_chain",      0x43d460u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_MAP_GOTO]    = { "map_goto",         0x490df0u, 8,    NULL, NULL, rep_gscra },
    [H_LABEL_SET]   = { "label_set",        0x43d000u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_SET_57A118]  = { "set_57a118",       0x43d410u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_BGM_STOP]    = { "bgm_stop",         0x43d430u, 0,    NULL, NULL, rep_gscra },
    [H_MUSIC_FADE]  = { "music_fade",       0x4d4e30u, 0,    NULL, NULL, rep_gscra, .tail = 1 },
    [H_MUSIC_CMD]   = { "music_cmd",        0x43d450u, 0,    NULL, NULL, rep_gscra },
    [H_SE_CMD7]     = { "se_cmd7",          0x443350u, 0,    NULL, NULL, rep_gscra },
    [H_SE_DONE]     = { "se_done",          0x496e80u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SE_PLAYING]  = { "se_playing",       0x4d55e0u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_BANK_BUSY]   = { "bank_busy",        0x4d6000u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_MAP_SFO]     = { "map_sfo",          0x43f2e0u, 0,    NULL, NULL, rep_gscra },
    [H_FOG_ZONE]    = { "fog_zone_new",     0x43b370u, 0x18, pre_gscra, post_gscra, rep_gscra },
    [H_MAP_SCM]     = { "map_scm",          0x440940u, 0,    NULL, NULL, rep_gscra },
    [H_GCAM_SPAWN]  = { "gcam_spawn",       0x439200u, 4,    pre_gscra, post_gscra, rep_gscra },
    [H_RD_ASPECTW]  = { "rd_aspect_w",      0x4d7170u, 0,    pre_gscra, post_gscra, rep_gscra, .fret = 1 },
    [H_RD_ASPECT0]  = { "rd_aspect0",       0x4d71d0u, 0,    pre_gscra, post_gscra, rep_gscra, .fret = 1 },
    [H_MAP_SBE]     = { "map_sbe",          0x43f980u, 0,    NULL, NULL, rep_gscra },
    [H_SET_5797B0]  = { "set_5797b0",       0x490ed0u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_SWORD_LEVEL] = { "sword_level",      0x42f3e0u, 0,    NULL, NULL, rep_gscra },
    [H_ACHV_0]      = { "achv_0",           0x4c0220u, 0,    NULL, NULL, rep_gscra },
    [H_ACHV_2]      = { "achv_2",           0x4c0280u, 0,    NULL, NULL, rep_gscra },
    [H_ACHV_4]      = { "achv_4",           0x4c02e0u, 0,    NULL, NULL, rep_gscra },
    [H_ACHV_6]      = { "achv_6",           0x4c0340u, 0,    NULL, NULL, rep_gscra },
    [H_ACHV_7]      = { "achv_7",           0x4c0390u, 0,    NULL, NULL, rep_gscra },
    [H_ACHV_RANK]   = { "achv_rank",        0x4c0150u, 0,    NULL, NULL, rep_gscra },
    [H_GAME_CLEARED]= { "game_cleared",     0x40c2b0u, 0,    NULL, NULL, rep_gscra },
    [H_SCR_LOCK]    = { "scr_lock",         0x491020u, 4,    pre_gscra, post_gscra, rep_gscra },
    [H_WND_DROP]    = { "wnd_drop",         0x496d90u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_WND_CHOICE]  = { "wnd_choice",       0x496eb0u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_WND_MSG]     = { "wnd_msg",          0x496ee0u, 4,    NULL, NULL, rep_gscra },
    [H_WND_WAIT]    = { "wnd_wait",         0x4973c0u, 0,    NULL, NULL, rep_gscra },
    [H_WND_TEXT]    = { "wnd_text",         0x497190u, 0x10, NULL, NULL, rep_gscra },
    [H_WND_DIALOG]  = { "wnd_dialog",       0x497590u, 0xc,  NULL, NULL, rep_gscra },
    [H_MENU_OPEN]   = { "menu_open",        0x496fe0u, 4,    NULL, NULL, rep_gscra },
    [H_DLG_ENTRY]   = { "dialog_entry",     0x49a3d0u, 8,    pre_gscra, post_gscra, rep_gscra },
    [H_STR_ESCAPES] = { "str_escapes",      0x49d960u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_WT_NEW]      = { "wndtext_new",      0x49d800u, 0,    NULL, NULL, rep_gscra },
    [H_WT_INIT]     = { "wndtext_init",     0x49d700u, 0,    NULL, NULL, rep_gscra },
    [H_WT_SET]      = { "wndtext_set",      0x49dbc0u, 8,    NULL, NULL, rep_gscra },
    [H_RT_FORMAT]   = { "rt_format",        0x4c3f70u, 0,    pre_gscra, post_gscra, rep_gscra },
    [H_RT_ERROR]    = { "rt_error",         0x4c4420u, 0xc,  pre_gscra, post_gscra, rep_gscra },
    [H_RT_TEXT]     = { "rt_error_text",    0x4c42b0u, 0x10, pre_gscra, post_gscra, rep_gscra },
    [H_X3_HOMING]      = { "xx_homing_update",  0x4a90a0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_SPRITE]      = { "xx_sprite_update",  0x4a3980u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_GLOW]        = { "xx_glow_update",    0x4ab420u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_BLOW]        = { "xx_blow_update",    0x4af3e0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_WADE]        = { "xx_wade_update",    0x4af1c0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_SHADE]       = { "xx_shade_update",   0x4a7980u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_SHADEDRAW]   = { "xx_shade_draw",     0x4a44e0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_GLOB]        = { "xx_glob_update",    0x4acbb0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_RIPPLES]     = { "xx_ripples_update", 0x4acd60u, 0, NULL, NULL, rep_gxx3, .entry = 1 },
    [H_X3_LINE]        = { "xx_line_update",    0x4aca30u, 0, NULL, NULL, rep_gxx3, .entry = 1 },   /* GoXx sub 24 */
    [H_X3_AURA]        = { "xx_aura_update",    0x4a45a0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },   /* GoXx sub 29 */
    [H_X3_EXPIRE]      = { "xx_expire_update",  0x4a26e0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },   /* GoXx sub 32 */
    [H_X3_HOMINGDRAW]  = { "xx_homing_draw",    0x4a4dd0u, 0, NULL, NULL, rep_gxx3, .entry = 1 },   /* sub 2's record callback */
    [H_X17_PROJ]       = { "xx_proj_update",    0x4b2150u, 0, NULL, NULL, rep_gxx17, .entry = 1 },   /* GoXx sub 17 (GC_XX17) */
    [H_X3_OWNER]       = { "fx_owner_set",      0x426eb0u, 8, pre_gxx3, post_gxx3, rep_gxx3 },
    [H_SVM_RUN]         = { "script_run",          0x491660u, 0, NULL, NULL, rep_gscript_vm, .tail = 1 },   /* 0x494712's jmp */
    [H_ACT_DIE1]        = { "actor_die1",          0x44d0e0u, 0, NULL, NULL, rep_pl },
    [H_SWEEP_MESHES]   = { "sweep_meshes",      0x437020u, 0, pre_sweep, post_sweep, rep_sweep },
    [H_SWEEP_TO_LOCAL] = { "sweep_to_local",    0x436040u, 0xc, NULL, NULL, rep_sweep },
    [H_SWEEP_TO_WORLD] = { "sweep_to_world",    0x4360d0u, 4, NULL, NULL, rep_sweep },
    [H_SWEEP_SET]      = { "sweep_set",         0x436130u, 8, NULL, NULL, rep_sweep },
    [H_MESH_SWEEP_A]   = { "mesh_sweep_a",      0x48ed40u, 4, NULL, NULL, rep_sweep },
    [H_CNODE_SWEEP]    = { "cnode_sweep",       0x4e9740u, 4, NULL, NULL, rep_sweep },
    [H_CBOX_ENDS_R]    = { "cbox_ends_in_r",    0x4e9620u, 0xc, pre_sweep, post_sweep, rep_sweep },
    [H_SWEEP_SLIDE]    = { "sweep_slide",       0x4ce4d0u, 0, NULL, NULL, rep_sweep },
    [H_SWEEP_CONTACTS] = { "sweep_contacts",    0x4cd810u, 0, NULL, NULL, rep_sweep },
    [H_TRI_SCALE]      = { "tri_scale",         0x4cca70u, 8, NULL, NULL, rep_sweep },
    [H_SKIP_PUSH]      = { "skip_push",         0x4cc5a0u, 0, NULL, NULL, rep_sweep },
    [H_HITS_PUSH]      = { "hits_push",         0x4ccf50u, 0, NULL, NULL, rep_sweep },
    [H_SEG_UNIT]       = { "seg_unit",          0x4cc950u, 0, NULL, NULL, rep_sweep },
    [H_SEG_UD]         = { "seg_ud",            0x4cd2c0u, 0, pre_sweep, post_sweep, rep_sweep, .fret = 1 },
    [H_PLANE_DIST]     = { "plane_dist",        0x4cd350u, 4, pre_sweep, post_sweep, rep_sweep, .fret = 1 },
    [H_PLANE_PROJECT]  = { "plane_project",     0x4cd3e0u, 8, NULL, NULL, rep_sweep },
    [H_SEG_PLANE_RAY]  = { "seg_plane_ray",     0x4cd5f0u, 8, NULL, NULL, rep_sweep },
    [H_SEG_PLANE_DIST] = { "seg_plane_dist",    0x4cd6c0u, 4, pre_sweep, post_sweep, rep_sweep, .fret = 1 },
    [H_SEG_PLANE_PROJECT] = { "seg_plane_project", 0x4cd770u, 8, NULL, NULL, rep_sweep },
    [H_SEG_INIT]       = { "seg_init",          0x427590u, 8, NULL, NULL, rep_sweep },
    [H_SEG_SPHERE]     = { "seg_sphere",        0x4ccfe0u, 0, NULL, NULL, rep_sweep },
    [H_LINE_NEAR]      = { "line_near",         0x4cc840u, 0, NULL, NULL, rep_sweep },
    [H_SEG_NEAR]       = { "seg_near",          0x4cc6f0u, 0, NULL, NULL, rep_sweep },
    [H_TRI_EDGE_NEAR]  = { "tri_edge_near",     0x4ccdb0u, 0x10, NULL, NULL, rep_sweep },
    [H_SEG_WITHIN]     = { "seg_within",        0x4cc660u, 0, pre_sweep, post_sweep, rep_sweep },
    [H_TRI_SPHERE_NEAR] = { "tri_sphere_near",   0x4cd4e0u, 0, NULL, NULL, rep_sweep },
    [H_ACT_MOTION]      = { "act_motion",          0x44d380u, 0, NULL, NULL, rep_am2, .entry = 1 },   /* only jmps reach it; gated: replace only */
    [H_ACT_IDLE]        = { "act_idle",            0x44e4c0u, 0, NULL, NULL, rep_am2, .entry = 1 },
    [H_ACT_AI_MOVE]     = { "act_ai_move",         0x453b60u, 0, NULL, NULL, rep_am2, .entry = 1 },
    [H_ACT_WANDER]      = { "act_wander",          0x44e320u, 0, pre_am2, post_am2, rep_am2 },
    [H_ACT_HOVER]       = { "act_hover",           0x44cfd0u, 0, pre_am2, post_am2, rep_am2 },
    [H_ACT_NEAR_GROUND] = { "act_near_ground",     0x44fdb0u, 0, pre_am2, post_am2, rep_am2 },
    [H_ANG_TOWARD]      = { "ang_toward",          0x4e5f10u, 0, pre_am2, post_am2, rep_am2, .fret = 1 },
    [H_ACT_ROT_Y]       = { "act_rot_y",           0x44ec80u, 4, pre_am2, post_am2, rep_am2 },
    [H_MOT_STEP]        = { "mot_step",            0x404790u, 4, NULL, NULL, rep_mo },      /* gated: replace only */
    [H_MOT_START]       = { "mot_start",           0x405d30u, 8, NULL, NULL, rep_mo },
    [H_MOT_FXA]         = { "mot_fx_a",            0x403530u, 0xc, NULL, NULL, rep_mo },
    [H_MOT_FXB]         = { "mot_fx_b",            0x4035e0u, 0xc, NULL, NULL, rep_mo },
    [H_MOT_SE]          = { "mot_se",              0x403ec0u, 8, NULL, NULL, rep_mo },
    [H_ACT_SE]          = { "act_se",              0x449020u, 8, NULL, NULL, rep_mo, .tail = 1 },   /* 0x403ec0's jmp */
    [H_MOT_FRAMES]      = { "mot_frames",          0x402980u, 0xc, pre_mo, post_mo, rep_mo },
    [H_MOT_ENTRY]       = { "mot_entry",           0x402160u, 4, pre_mo, post_mo, rep_mo },
    [H_MOT_SHIFT]       = { "mot_shift",           0x4021b0u, 0, pre_mo, post_mo, rep_mo },
    [H_MOT_FLAG]        = { "mot_flag",            0x402220u, 8, pre_mo, post_mo, rep_mo },
    [H_CHAN_CLEAR]      = { "chan_clear",          0x402240u, 0, pre_mo, post_mo, rep_mo },
    [H_ACT_BLEND]       = { "act_blend",           0x402320u, 0x10, pre_mo, post_mo, rep_mo },
    [H_MOT_TAKEOFF]     = { "mot_take_off",        0x4033e0u, 8, pre_mo, post_mo, rep_mo },
    [H_MOT_DUST]        = { "mot_dust",            0x403440u, 8, pre_mo, post_mo, rep_mo },
    [H_MOT_ATTACK]      = { "mot_attack",          0x403460u, 8, pre_mo, post_mo, rep_mo },
    [H_MOT_PUSH]        = { "mot_push",            0x403c40u, 8, pre_mo, post_mo, rep_mo },
    [H_MOT_CMP]         = { "mot_cmp",             0x490f40u, 0, pre_mo, post_mo, rep_mo },
    [H_PS_EQUIPPED]     = { "ps_equipped",         0x445750u, 0, pre_mo, post_mo, rep_mo },
    [H_EN5]            = { "enemy5_ai",         0x45f270u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN11]           = { "enemy11_ai",        0x460a30u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN50]           = { "enemy50_ai",        0x457400u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN51]           = { "enemy51_ai",        0x4578f0u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN52]           = { "enemy52_ai",        0x457b00u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN55]           = { "enemy55_ai",        0x457e70u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN60]           = { "enemy60_ai",        0x4587d0u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN14]           = { "enemy_ai14",        0x461520u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN15]           = { "enemy_ai15",        0x461850u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN16]           = { "enemy_ai16",        0x461b30u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN17]           = { "enemy_ai17",        0x461d80u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN31]           = { "enemy_ai31",        0x466890u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN32]           = { "enemy_ai32",        0x466d70u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN36]           = { "enemy_ai36",        0x4675c0u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN39]           = { "enemy_ai39",        0x4680e0u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN44]           = { "enemy_ai44",        0x469480u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN4]            = { "enemy_ai4",         0x45ee60u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN8]            = { "enemy_ai8",         0x45fa20u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN22]           = { "enemy_ai22",        0x463770u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN23]           = { "enemy_ai23",        0x463c50u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN33]           = { "enemy_ai33",        0x455d20u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN48]           = { "enemy_ai48",        0x455f70u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN64]           = { "enemy_ai64",        0x45b670u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN65]           = { "enemy_ai65",        0x45beb0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN66]           = { "enemy_ai66",        0x45c560u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN67]           = { "enemy_ai67",        0x45cc60u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN61]           = { "enemy_ai61",        0x458ab0u, 0, NULL, NULL, rep_en, .entry = 1 },   /* the fairies' body (Ernst) */
    [H_XN_HSHOTS]      = { "xx_homing_shots",   0x4a96e0u, 0, NULL, NULL, rep_eh, .entry = 1 },   /* from 0x458ab0, 0x469bb0 */
    [H_EN59]           = { "enemy_ai59",        0x458170u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN68]           = { "enemy_ai68",        0x45d3d0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN69]           = { "enemy_ai69",        0x45dc50u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN70]           = { "enemy_ai70",        0x45e310u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN18]           = { "enemy_ai18",        0x462250u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN28]           = { "enemy_ai28",        0x4657f0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN29]           = { "enemy_ai29",        0x465eb0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN27]           = { "enemy_ai27",        0x465160u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN20]           = { "enemy_ai20",        0x462f90u, 0, pre_en, post_en, rep_en, .entry = 1 },
    [H_EN41]           = { "enemy_ai41",        0x468910u, 0, NULL, NULL, rep_en, .entry = 1 },   /* the summoner: as 0x45d3d0 */
    [H_EN37]           = { "enemy_ai37",        0x4678b0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN47]           = { "enemy_ai47",        0x46af10u, 0, NULL, NULL, rep_en, .entry = 1 },   /* Kishcarin */
    [H_EN46]           = { "enemy_ai46",        0x469bb0u, 0, NULL, NULL, rep_en, .entry = 1 },   /* Majunun */
    [H_ASTATE73]       = { "actor_state73",     0x44e520u, 0, NULL, NULL, rep_actor, .entry = 1 },   /* state 73: Olha */
    [H_AIM_TURN]       = { "aim_turn",          0x41f8a0u, 0, pre_aim, post_aim, rep_aim },
    [H_AIM_THROW]      = { "aim_throw",         0x41fdc0u, 0, pre_aim, post_aim, rep_aim },
    [H_ATAN2_F]        = { "atan2_f",           0x434ba0u, 0, NULL, post_atan2, rep_aim, .fret = 1 },
    [H_CH_TARGET]      = { "rs_channel_target", 0x424670u, 0x20, pre_ch, post_ch, rep_aim },
    [H_CH_OFFSET]      = { "rs_channel_offset", 0x4246e0u, 0x10, pre_ch, post_ch, rep_aim },
    [H_CH_RETARGET]    = { "rs_channel_retarget", 0x424740u, 0x18, pre_ch, post_ch, rep_aim },
    [H_LANTERN_DRAW]   = { "lantern_draw",      0x437f50u, 0, NULL, NULL, rep_lantern, .entry = 1 },
    [H_CH_BLINK]       = { "rs_channel_blink",  0x424800u, 8, pre_shr, post_shr, rep_shr },
    [H_SH_URES_RESET]  = { "sh_ures_reset",     0x40d600u, 0, pre_shr, post_shr, rep_shr },
    [H_SH_ICON_RESET]  = { "sh_icon_reset",     0x416c70u, 0, pre_shr, post_shr, rep_shr },
    [H_CH_STEP]        = { "rs_channel_step",   0x424ee0u, 0, pre_ch, post_chs, rep_chs },
    [H_CH_FLASH]       = { "rs_channel_flash",  0x424830u, 8, pre_ch, post_chs, rep_chs },
    [H_CH_HIT]         = { "rs_channel_hit",    0x424940u, 8, pre_ch, post_chs, rep_chs },
    [H_MG_U9] = { "rm_grid9_update", 0x414a90u, 0x38, NULL, NULL, rep_mg, .entry = 1 },
    [H_MG_U8] = { "rm_grid8_update", 0x4156d0u, 0x38, NULL, NULL, rep_mg, .entry = 1 },
    [H_MG_U15] = { "rm_grid15_update", 0x416480u, 0x38, NULL, NULL, rep_mg, .entry = 1 },
    [H_MG_U20] = { "rm_grid20_update", 0x413110u, 0x38, NULL, NULL, rep_mg, .entry = 1 },
    [H_MG_U12] = { "rm_cgrid12_update", 0x413c90u, 0x38, NULL, NULL, rep_mg, .entry = 1 },
    [H_MG_T9] = { "rm_grid9_tint", 0x4144b0u, 0x8, NULL, NULL, rep_mg },
    [H_MG_T8] = { "rm_grid8_tint", 0x415120u, 0x8, NULL, NULL, rep_mg },
    [H_MG_T15] = { "rm_grid15_tint", 0x415d20u, 0x4, NULL, NULL, rep_mg },
    [H_MG_T15S] = { "rm_grid15_tint_sel", 0x415da0u, 0x8, NULL, NULL, rep_mg },
    [H_MG_T20] = { "rm_grid20_tint", 0x412b90u, 0x8, NULL, NULL, rep_mg },
    [H_MG_T12] = { "rm_cgrid12_tint", 0x4137c0u, 0x8, NULL, NULL, rep_mg },
    [H_MG_R9] = { "rm_grid9_reset", 0x414670u, 0x0, NULL, NULL, rep_mg },
    [H_MG_R8] = { "rm_grid8_reset", 0x4152e0u, 0x0, NULL, NULL, rep_mg },
    [H_MG_R15] = { "rm_grid15_reset", 0x416130u, 0x0, NULL, NULL, rep_mg },
    [H_MG_R20] = { "rm_grid20_reset", 0x412d80u, 0x0, NULL, NULL, rep_mg },
    [H_MG_R12] = { "rm_cgrid12_reset", 0x413930u, 0x0, NULL, NULL, rep_mg },
    [H_MG_C9] = { "rm_grid9_cursor", 0x4150c0u, 0x4, NULL, NULL, rep_mg },
    [H_MG_C8] = { "rm_grid8_cursor", 0x415cc0u, 0x4, NULL, NULL, rep_mg },
    [H_MG_C15] = { "rm_grid15_cursor", 0x4169f0u, 0x4, NULL, NULL, rep_mg },
    [H_MG_C20] = { "rm_grid20_cursor", 0x413760u, 0x4, NULL, NULL, rep_mg },
    [H_MG_C12] = { "rm_cgrid12_cursor", 0x414450u, 0x4, NULL, NULL, rep_mg },
    [H_MP_TABS_U] = { "rm_tabs_update", 0x41eb70u, 0x38, NULL, NULL, rep_mp, .entry = 1 },
    [H_MP_TABS_R] = { "rm_tabs_reset", 0x41e650u, 0, NULL, NULL, rep_mp },
    [H_MP_TABS_C] = { "rm_tabs_rect", 0x41f1d0u, 4, NULL, NULL, rep_mp },
    [H_MP_SAVE_NAME] = { "rm_save_name", 0x41d1a0u, 4, NULL, NULL, rep_mp },
    [H_MP_SAVE_C] = { "rm_save_rect", 0x41e510u, 4, NULL, NULL, rep_mp },
    [H_MP_STATUS_C] = { "rm_status_rect", 0x41bf20u, 8, NULL, NULL, rep_mp },
    [H_MN_SAVES_U] = { "rm_saves_update", 0x41dc20u, 0x38, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_SAVES_R] = { "rm_saves_reset", 0x41d300u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_STATUS_U] = { "rm_status_update", 0x41b940u, 0x38, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_SLIDER_U] = { "rm_slider_update", 0x41f340u, 0x38, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_SLIDER_D] = { "rm_slider_default", 0x41f5e0u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_INFO_U] = { "rm_infobar_update", 0x417570u, 0x1c, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_INFO_ITEM] = { "rm_infobar_item", 0x416f50u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_PICK_U] = { "rm_pick_update", 0x41aea0u, 0x38, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_PICK_R] = { "rm_pick_reset", 0x41abc0u, 0xc, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_STATUS_R] = { "rm_status_reset", 0x41b4e0u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_SLIDER_SET] = { "rm_slider_set", 0x41f220u, 0x14, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_FRAME] = { "rm_menu_frame", 0x40b1f0u, 0x48, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P3A_U] = { "rm_panel3a_update", 0x40f8d0u, 0x44, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P3B_U] = { "rm_panel3b_update", 0x4101b0u, 0x44, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P2_U] = { "rm_panel2_update", 0x40f090u, 0x40, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P3A_R] = { "rm_panel3a_reset", 0x40f710u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P3B_R] = { "rm_panel3b_reset", 0x40fff0u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P2_R] = { "rm_panel2_reset", 0x40ef00u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P3A_C] = { "rm_panel3a_rect", 0x40fe50u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P3B_C] = { "rm_panel3b_rect", 0x4106d0u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_P2_C] = { "rm_panel2_rect", 0x40f570u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_FLAGS_U] = { "rm_flags_update", 0x411910u, 0x40, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_FLAGS_R] = { "rm_flags_reset", 0x410cd0u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_FLAGS_W] = { "rm_flags_warp", 0x410760u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_FLAGS_REL] = { "rm_flags_release", 0x4118e0u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_FLAGS_C] = { "rm_flags_rect", 0x412b30u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_CG32_U] = { "rm_cgrid32_update", 0x418300u, 0x38, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_CG24_U] = { "rm_cgrid24_update", 0x419b20u, 0x38, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_CG32_R] = { "rm_cgrid32_reset", 0x417b30u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_CG24_R] = { "rm_cgrid24_reset", 0x419320u, 0x0, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_CG32_C] = { "rm_cgrid32_rect", 0x419140u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_CG24_C] = { "rm_cgrid24_rect", 0x41a9c0u, 0x4, NULL, NULL, rep_mn, .entry = 1 },
    [H_MN_STEP] = { "rm_menu_step", 0x49bd50u, 0, NULL, NULL, rep_mn, .entry = 1 },
    [H_SH_TOGGLE] = { "shop_toggle", 0x446490u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_NEW] = { "sh_wnd_new", 0x49c8d0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_OPEN] = { "sh_open", 0x49ca70u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_STEP] = { "sh_step", 0x49d0a0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_INFO] = { "sh_infobar", 0x4177e0u, 24, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_INFO_R] = { "sh_infobar_reset", 0x416b90u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_STATS_R] = { "sh_stats_reset", 0x41c0f0u, 12, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_QTY_T] = { "sh_qty_tint", 0x4201c0u, 12, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_QTY_R] = { "sh_qty_reset", 0x420330u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_QTY_U] = { "sh_qty_update", 0x420520u, 68, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_P2_C] = { "sh_panel2_cursor", 0x421100u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_P2_R] = { "sh_panel2_reset", 0x421170u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_P2_U] = { "sh_panel2_update", 0x4212c0u, 68, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_LIST_T] = { "sh_list_tint", 0x421930u, 8, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_LIST_R] = { "sh_list_reset", 0x421b20u, 8, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_LIST_U] = { "sh_list_update", 0x422190u, 56, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_C12_C] = { "sh_cgrid12_cursor", 0x422840u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_C12_R] = { "sh_cgrid12_reset", 0x4228d0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_C12_U] = { "sh_cgrid12_update", 0x422ad0u, 60, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_C4_C] = { "sh_cgrid4_rect", 0x4232e0u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_C4_R] = { "sh_cgrid4_reset", 0x423360u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_C4_U] = { "sh_cgrid4_update", 0x423560u, 60, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_PN_R] = { "sh_panel_reset", 0x423cc0u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_PN_U] = { "sh_panel_update", 0x423f10u, 56, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_PN_C] = { "sh_panel_rect", 0x424460u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_TEXT] = { "sh_chantext_init", 0x424500u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_SPR] = { "sh_sprite_load", 0x424af0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_TOP_S] = { "sh_top_set", 0x40b1a0u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_TOP_U] = { "sh_top_update", 0x40b910u, 32, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_URF] = { "sh_ures_frame", 0x40c7f0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_UFREE] = { "sh_ures_free", 0x40caa0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_URES_R] = { "sh_uresult_reset", 0x40caf0u, 0, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_URES_U] = { "sh_uresult_update", 0x40cff0u, 64, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_UP_U] = { "sh_upanel_update", 0x40d780u, 60, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_UP_C] = { "sh_upanel_rect", 0x40dc50u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_UG_R] = { "sh_upgrade_reset", 0x40dcd0u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_UG_U] = { "sh_upgrade_update", 0x40e250u, 56, NULL, NULL, rep_gsh, .entry = 1 },
    [H_SH_UG_C] = { "sh_upgrade_rect", 0x40ed70u, 4, NULL, NULL, rep_gsh, .entry = 1 },
    [H_BS_B1UPD] = { "boss1_update", 0x4700a0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B1THINK] = { "boss1_think", 0x46fbc0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_STATS] = { "stats_by_kind", 0x446af0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_KSCALE] = { "stat_k_scale", 0x42e7d0u, 0, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_SPIN] = { "xx_spin_setup", 0x4b7460u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_RSHIFT] = { "ribbon_shift", 0x4bb070u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_RHEAD] = { "ribbon_head", 0x4bb120u, 12, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_RCENTER] = { "ribbon_center", 0x4bb230u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_COLL] = { "boss1_coll", 0x46f4c0u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_NODE] = { "model_node_world", 0x4e6850u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B2UPD] = { "boss2_update", 0x473600u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B2PICK] = { "boss2_pick_target", 0x473240u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B2SETUP] = { "boss2_setup", 0x472c60u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_BLUR] = { "blur_centre_at", 0x4dd8d0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_FSIN] = { "boss2_fsin", 0x472a20u, 4, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_FCOS] = { "boss2_fcos", 0x472a30u, 4, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_AWARD] = { "boss_award", 0x46c9e0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_MIRROR] = { "mirror_pass", 0x4ba010u, 20, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3UPD] = { "boss3_update", 0x4779b0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3THINK] = { "boss3_think", 0x476860u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3NEXT] = { "boss3_next", 0x4767c0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3AIM] = { "boss3_aim", 0x475580u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3CRACK] = { "boss3_crack", 0x475f30u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3TX] = { "boss3_tile_x", 0x4754d0u, 0, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_B3TZ] = { "boss3_tile_z", 0x475540u, 0, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_B3FLOOR] = { "boss3_floor", 0x475dc0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3SETUP] = { "boss3_setup", 0x475930u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3NEW] = { "boss3_new", 0x476700u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3DTOR] = { "boss3_dtor", 0x4756f0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3DEL] = { "boss3_delete", 0x476690u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B1NEW] = { "boss1_new", 0x46fb10u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B1SETUP] = { "boss1_setup", 0x472170u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B1DTOR] = { "boss1_dtor", 0x46f710u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B1DEL] = { "boss1_delete", 0x46fa90u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B2NEW] = { "boss2_new", 0x473180u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B2DTOR] = { "boss2_dtor", 0x472ae0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B2DEL] = { "boss2_delete", 0x473110u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4UPD] = { "boss4_update", 0x47ac50u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4THINK] = { "boss4_think", 0x4795c0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4SUMS] = { "boss4_summons", 0x479090u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4SUM] = { "boss4_summon", 0x478770u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4ROCKS] = { "boss4_rocks", 0x479360u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4GUARD] = { "boss4_guard", 0x4786f0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4DRAW] = { "boss4_draw", 0x478ee0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3DRAW] = { "boss3_draw", 0x476610u, 0, NULL, NULL, rep_bs, .entry = 1 },   /* the type-0 record's callback */
    [H_BS_B5UPD] = { "boss5_update", 0x480af0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5THINK] = { "boss5_think", 0x47f040u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5PICK] = { "boss5_pick", 0x47efa0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5SUMS] = { "boss5_summons", 0x47e960u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5SHELL] = { "boss5_shell_burst", 0x47d960u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5GLOB] = { "boss5_glob", 0x4a2460u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5FSIN] = { "boss5_fsin", 0x47d920u, 4, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_B5FCOS] = { "boss5_fcos", 0x47d930u, 4, NULL, NULL, rep_bs, .entry = 1, .fret = 1 },
    [H_BS_B5DRAW] = { "boss5_draw", 0x47e2e0u, 0, NULL, NULL, rep_bs, .entry = 1 },   /* the type-0 record's callback */
    [H_BS_B5SETUP] = { "boss5_setup", 0x47dd80u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5NEW] = { "boss5_new", 0x47e8a0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5DTOR] = { "boss5_dtor", 0x47db00u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5DEL] = { "boss5_delete", 0x47e7d0u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5TEXR] = { "boss5_tex_reset", 0x47da60u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B5CMD] = { "boss5_cmd", 0x495ab0u, 8, NULL, NULL, rep_bs, .entry = 1 },
    [H_GAUGE_DRAW] = { "actor_gauge_draw", 0x452b00u, 0, NULL, NULL, rep_gauge, .entry = 1 },   /* the gauge record's callback */
    [H_RESOLVE] = { "rs_resolve", 0x4f17f0u, 0, NULL, NULL, rep_resolve, .entry = 1 },           /* the flush's gate */
    [H_RESOLVE_FLUSH] = { "rs_resolve_flush", 0x4f1330u, 0, NULL, NULL, rep_resolve, .entry = 1 },
    [H_BS_B4SETUP] = { "boss4_setup", 0x478a70u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4NEW] = { "boss4_new", 0x478fe0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4DTOR] = { "boss4_dtor", 0x478870u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4DEL] = { "boss4_delete", 0x478f60u, 4, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4LOST] = { "boss4_tex_lost", 0x478760u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4TEXR] = { "boss4_tex_reset", 0x4787c0u, 0, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B4CMD] = { "boss4_cmd", 0x495a90u, 8, NULL, NULL, rep_bs, .entry = 1 },
    [H_BS_B3CMD] = { "boss3_cmd", 0x495a50u, 8, NULL, NULL, rep_bs, .entry = 1 },
    [H_SV_DEL] = { "sv_delete", 0x43c2c0u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_SAVE] = { "sv_save", 0x43c3d0u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_INFO] = { "sv_info", 0x43c740u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_LOAD] = { "sv_load", 0x43ca80u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_RESET] = { "game_reset", 0x42f400u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_CRCT] = { "crc32_table", 0x4e4f60u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_CRCW] = { "crc32_with", 0x4e4ff0u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_CRC] = { "crc32_of", 0x4e5030u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_SV_SEED] = { "random_bits", 0x4e5a30u, 0, NULL, NULL, rep_sv, .entry = 1 },
    [H_DW_NEW] = { "demo_new", 0x498350u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_END] = { "demo_end", 0x498940u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_START] = { "demo_start", 0x498da0u, 8, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_TITLE] = { "title_start", 0x499520u, 4, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_MOVIE] = { "demo_movie_step", 0x499a80u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_TSTEP] = { "demo_title_step", 0x499cb0u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_STEAM] = { "steam_stats", 0x498670u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_TAUNL] = { "ta_unlocked", 0x42e760u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_PICS] = { "title_pics_free", 0x4a3bc0u, 0, NULL, NULL, rep_dw, .entry = 1 },
    [H_DW_MESH] = { "mesh_setup", 0x48f1c0u, 40, NULL, NULL, rep_dw, .entry = 1 },
    [H_GT_INIT] = { "game_tables_init", 0x445db0u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_EFFECTS] = { "effect_table_load", 0x443630u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_PRELOAD] = { "effect_preload", 0x443db0u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_SUBST] = { "text_subst_load", 0x4486f0u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_TFONT] = { "timer_font_init", 0x42d4c0u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_MFONT] = { "menu_font_init", 0x42d010u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_ENTRIES] = { "entries_init", 0x43b140u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_FOG] = { "fog_init", 0x43b910u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_CAMS] = { "cams_init", 0x43a920u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_IMG] = { "img_table_load", 0x443f40u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_GT_MODEL] = { "model_table_load", 0x443eb0u, 0, NULL, NULL, rep_gt, .entry = 1 },
    [H_CC_LOAD] = { "rc_load", 0x4dccd0u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_REL] = { "rc_release", 0x4dc450u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_FIND] = { "rc_find", 0x4dc000u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_RES] = { "rc_res", 0x4dc0c0u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_TEXFREE] = { "rc_tex_free", 0x4de620u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_TEXLOAD] = { "rc_tex_load", 0x4de640u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_MDLGET] = { "mdl_get", 0x4e7f80u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_ENTFREE] = { "mdl_entry_free", 0x4e7fc0u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_CC_MATSFLAG] = { "mdl_mats_flag", 0x4e6870u, 0, NULL, NULL, rep_cc, .entry = 1 },
    [H_WG_M2NEW] = { "main2_new", 0x49ba10u, 0, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_M2OPEN] = { "main2_open", 0x49bb60u, 4, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_SNEW] = { "script_new", 0x490b30u, 0, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_SSETUP] = { "script_setup", 0x490bf0u, 16, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_SDUMMY] = { "script_dummy", 0x490bc0u, 0, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_BQUEUE] = { "boss_script_cmd", 0x48d520u, 12, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_MAPGO] = { "map_change_start", 0x43dcb0u, 0, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_XX31] = { "xx_plunge_update", 0x4ad210u, 0, NULL, NULL, rep_wg, .entry = 1 },
    [H_WG_XXDTOR] = { "xx_dtor", 0x4a2a00u, 0, NULL, NULL, rep_wg, .entry = 1 },
    [H_DL_SCN] = { "scn_data_load", 0x440c00u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_SL] = { "scene_list_load", 0x4418f0u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_BGM] = { "bgm_table_load", 0x443390u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_TA] = { "ta_records_load", 0x440e90u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_TAC] = { "ta_records_cat_load", 0x441130u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_TA2] = { "ta2_records_load", 0x4413e0u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_TA2C] = { "ta2_records_cat_load", 0x441670u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_EFTN] = { "eft_names_load", 0x427ed0u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_DL_EFTL] = { "eft_table_load", 0x42a070u, 0, NULL, NULL, rep_dl, .entry = 1 },
    [H_GP_BUILD] = { "pools_build", 0x4347d0u, 0, NULL, NULL, rep_gp, .entry = 1 },
    [H_GB_CMDLINE_PARSE] = { "cmdline_parse", 0x406270u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_IME_DISABLE] = { "ime_disable", 0x406840u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_IME_ATTACH] = { "ime_attach", 0x4067b0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_CURSOR_SCALE] = { "cursor_scale", 0x434e80u, 4, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_PAD_FX_CREATE] = { "pad_fx_create", 0x4edbe0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_PAD_FX_DESC] = { "pad_fx_desc", 0x4eda50u, 4, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_EXE_DIR_CWD] = { "exe_dir_cwd", 0x4c76e0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_RD_ASPECT] = { "rd_aspect", 0x4d6ff0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_MAKE_DIRS] = { "make_dirs", 0x4d8c40u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_SCENE_FLAG_SET] = { "scene_flag_set", 0x4456f0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_WINDOW_ORIGIN] = { "window_origin", 0x4cf230u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_DINPUT_INIT] = { "dinput_init", 0x4d0670u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_PAD_OPEN] = { "pad_open", 0x4d0500u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_MOUSE_OPEN] = { "mouse_open", 0x4d02f0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_KBD_OPEN] = { "kbd_open", 0x4d03b0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_PAD_ENUM_DEV] = { "pad_enum_dev", 0x4d0420u, 8, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_PAD_ENUM_AXIS] = { "pad_enum_axis", 0x4d0490u, 8, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_INPUT_CONFIG] = { "input_config", 0x4d3e60u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_STICK_DEADZONE] = { "stick_deadzone", 0x4d3b30u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_RC_INIT] = { "rc_init", 0x4dcc20u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_RC_LIST_INIT] = { "rc_list_init", 0x4dcb10u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_RC_LIST_RESERVE] = { "rc_list_reserve", 0x4dc8d0u, 4, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_FRAME_QUANTUM] = { "frame_quantum", 0x4cfae0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_PACER_QUANTUM] = { "pacer_quantum", 0x4dcec0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_RENDERER_INIT] = { "renderer_init", 0x4da100u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_VIEW_DEFAULTS] = { "view_defaults", 0x4c5850u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_RD_STRETCH_OFF] = { "rd_stretch_off", 0x4d6fd0u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_GLYPH_INIT] = { "glyph_init", 0x4ec970u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GB_MEM_TRIM] = { "mem_trim", 0x4cfc60u, 0, NULL, NULL, rep_gb, .entry = 1 },
    [H_GD_POST_INIT] = { "gd_post_init", 0x40ad10u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_RESET] = { "gd_reset", 0x40ae30u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_BUF_CREATE] = { "rs_buffers_create", 0x4da4b0u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_BUF_RELEASE] = { "rs_buffers_release", 0x4daa60u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_TEX_RESTORE_ALL] = { "rc_tex_restore_all", 0x4dbd60u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_TEX_LOSE_ALL] = { "rc_tex_lose_all", 0x4dbe30u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_TEX_RESTORE] = { "rc_tex_restore", 0x4ded60u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_TEX_LOSE] = { "rc_tex_lose", 0x4de5f0u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_TEX_LOST] = { "tex_lost", 0x430370u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_B1_LOST] = { "boss1_tex_lost", 0x46f500u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_B2_LOST] = { "boss2_tex_lost", 0x472a10u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_B3_LOST] = { "boss3_tex_lost", 0x4754c0u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_B5_LOST] = { "boss5_tex_lost", 0x47d940u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_B7_LOST] = { "boss7_tex_lost", 0x481dd0u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_XX_LOST] = { "xx_tex_lost", 0x4a20c0u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_MODE_SET] = { "eng_mode_set", 0x4cfb10u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_SWAP_BTN] = { "swap_btn_poll", 0x4d3c20u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_RD_RESET] = { "rd_reset", 0x4d8560u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_SCR_SCALES] = { "rs_screen_scales", 0x4d9210u, 0, NULL, NULL, rep_gd, .entry = 1 },
    [H_GD_VIEW_VP] = { "view_vp_matrix", 0x4c5140u, 0, NULL, NULL, rep_gd, .entry = 1 },
    /* draws-misc: the mirror re-hooks (gdevice.c), the transition's / FPS draw records (rfx.c / rhud.c), the scripts' ini
     * path and funcid 278 (gscrini.c) — rh_dmisc.inc */
    [H_DM_B1_RESET] = { "boss1_tex_reset", 0x46f650u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_B2_RESET] = { "boss2_tex_reset", 0x472a40u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_B3_RESET] = { "boss3_tex_reset", 0x475650u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_B7_RESET] = { "boss7_tex_reset", 0x482090u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_XX_RESET] = { "xx_tex_reset", 0x4a4550u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_TRANS_DRAW] = { "transition_draw", 0x442af0u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_FPS_DRAW] = { "fps_draw", 0x437440u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_INI_PATH] = { "ini_user_path", 0x406890u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_DM_SUKUMIZU] = { "ini_sukumizu", 0x42e600u, 0, NULL, NULL, rep_dm, .entry = 1 },
    [H_GE_SUBSYS] = { "subsys_startup", 0x4cff00u, 0, NULL, NULL, rep_ge, .entry = 1 },
    [H_GE_CAST_TABLES] = { "cast_tables_init", 0x4cd460u, 0, NULL, NULL, rep_ge, .entry = 1 },
    [H_GE_DS_INIT] = { "ds_init", 0x4d6570u, 0, NULL, NULL, rep_ge, .entry = 1 },
    [H_GE_DS_ENUM_DEV] = { "ds_enum_dev", 0x4d5d00u, 16, NULL, NULL, rep_ge, .entry = 1 },
    [H_GE_PAD_WANT] = { "pad_want_set", 0x4d0470u, 0, NULL, NULL, rep_ge, .entry = 1 },
    [H_GE_KEY_COUNT] = { "key_count", 0x4d0a30u, 0, NULL, NULL, rep_ge, .entry = 1 },
    [H_GE_STRIP_WS] = { "str_strip_ws", 0x4c3680u, 0, NULL, NULL, rep_ge, .entry = 1 },
    [H_MV_INIT] = { "mv_init", 0x425940u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_RELEASE] = { "mv_release", 0x425980u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_FREE] = { "mv_free", 0x425d70u, 0, NULL, NULL, rep_mv, .entry = 1 },              /* jmp 0x425980 */
    [H_MV_CRED] = { "credits_update", 0x40bfc0u, 0, NULL, NULL, rep_mv, .entry = 1 },       /* GC_MVCRED */
    [H_MV_PLAY] = { "mv_play", 0x425a10u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_DONE] = { "mv_done", 0x425a60u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_STEP] = { "mv_step", 0x425ab0u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_POW2] = { "next_pow2", 0x425d50u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_UPLOAD] = { "mv_upload", 0x425e00u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_TEXTURE] = { "mv_texture", 0x426000u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_CF_TAKE] = { "mv_cf_take", 0x426380u, 4, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_FLT_TAKE] = { "mv_flt_take", 0x426450u, 4, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_CF_FROM] = { "mv_cf_from", 0x426520u, 4, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_FLT_FROM] = { "mv_flt_from", 0x4265b0u, 4, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_DLL] = { "mv_dll_object", 0x426640u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_OPEN] = { "mv_open", 0x426770u, 8, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_IMG32] = { "img32_init", 0x40c490u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_IMG16] = { "img16_init", 0x40c4f0u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_IMG32V] = { "img32_init_view", 0x401340u, 16, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_IMG32F] = { "img32_fini", 0x4013f0u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_IMG16F] = { "img16_fini", 0x4014f0u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_IMGRESET] = { "img_reset", 0x4c2270u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_BLIT32] = { "img32_blit", 0x4c2520u, 20, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_BLIT16] = { "img16_blit", 0x4c4660u, 20, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_TO565] = { "img16_from32", 0x4c47b0u, 4, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_TEXCREATE] = { "tex_create", 0x401230u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_INFOBAR] = { "infobar_reset", 0x416ab0u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_CURSET] = { "cursor_set_pos", 0x4d3c40u, 0, NULL, NULL, rep_mv, .entry = 1 },
    [H_MV_CURWARP] = { "cursor_warp", 0x434c00u, 16, NULL, NULL, rep_mv, .entry = 1 },
    [H_ZI_UNPACK] = { "unpack_inflate", 0x4c1df0u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_RESET] = { "z_inflate_reset", 0x4f2900u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_END] = { "z_inflate_end", 0x4f2940u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_INIT2] = { "z_inflate_init2", 0x4f2990u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_INIT] = { "z_inflate_init", 0x4f2a90u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_INFLATE] = { "z_inflate", 0x4f2ab0u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_BRESET] = { "z_blocks_reset", 0x4f2fe0u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_BNEW] = { "z_blocks_new", 0x4f3060u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_BLOCKS] = { "z_blocks", 0x4f3100u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_BFREE] = { "z_blocks_free", 0x4f3d30u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_ADLER] = { "z_adler32", 0x4f3dc0u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_ZCALLOC] = { "z_zcalloc", 0x4f3f10u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_ZCFREE] = { "z_zcfree", 0x4f3f30u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_CNEW] = { "z_codes_new", 0x4f3f40u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_CODES] = { "z_codes", 0x4f3f80u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_CFREE] = { "z_codes_free", 0x4f4650u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_TBITS] = { "z_trees_bits", 0x4f4670u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_HUFT] = { "z_huft_build", 0x4f4720u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_TDYN] = { "z_trees_dynamic", 0x4f4bd0u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_TFIXED] = { "z_trees_fixed", 0x4f4d30u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_FLUSH] = { "z_flush", 0x4f4d60u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_ZI_FAST] = { "z_fast", 0x4f4e90u, 0, NULL, NULL, rep_zi, .entry = 1 },
    [H_CPU_DETECT] = { "cpu_detect", 0x4ed790u, 0, NULL, NULL, rep_cpu, .entry = 1 },
    [H_CPU_HAS_CPUID] = { "cpu_has_cpuid", 0x4ecdf0u, 0, NULL, NULL, rep_cpu, .entry = 1 },
    [H_CPU_CACHES] = { "cpu_caches", 0x4ecea0u, 0, NULL, NULL, rep_cpu, .entry = 1 },
    [H_CPU_BRAND] = { "cpu_brand", 0x4ed520u, 0, NULL, NULL, rep_cpu, .entry = 1 },
    [H_CPU_CPUID] = { "cpu_cpuid", 0x4ece20u, 0, NULL, NULL, rep_cpu, .entry = 1 },   /* rh_cpuid_ref: the reference table */
    [H_AM_INIT] = { "gam_init", 0x4d5b90u, 0, NULL, NULL, rep_am, .entry = 1 },
    [H_AM_PRIO] = { "gam_thread_prio", 0x4edd10u, 4, NULL, NULL, rep_am, .entry = 1 },
    [H_AM_START] = { "gam_thread_start", 0x4edc70u, 12, NULL, NULL, rep_am, .entry = 1 },
    [H_AM_VORBIS] = { "gam_vorbis_load", 0x4ede50u, 0, NULL, NULL, rep_am, .entry = 1 },
    [H_AM_WU_LOAD] = { "gam_wu_load", 0x4f2530u, 0, NULL, NULL, rep_am, .entry = 1 },
    [H_AM_WU_UNLOAD] = { "gam_wu_unload", 0x4f2440u, 0, NULL, NULL, rep_am, .entry = 1 },
    [H_GI_INIT] = { "gini_init", 0x4cbfe0u, 4, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_LOAD] = { "gini_load", 0x4cc310u, 0, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_SAVE] = { "gini_save", 0x4c98e0u, 0, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_FREE] = { "gini_free", 0x40a2a0u, 0, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_SELECT] = { "gini_select", 0x4cc2f0u, 4, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_FIND] = { "gini_find", 0x4c8b90u, 4, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_ITEM] = { "gini_item", 0x4cb110u, 4, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_BYTE] = { "gini_byte", 0x4c91d0u, 8, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_GUID] = { "gini_guid", 0x4c9060u, 8, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_SET_STR] = { "gini_set_str", 0x4cb2f0u, 12, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_SET_INT] = { "gini_set_int", 0x4cb480u, 12, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_GAMECFG] = { "game_config", 0x407c70u, 0, NULL, NULL, rep_gi, .entry = 1 },
    [H_GI_ENGCFG] = { "engine_config", 0x406960u, 0, NULL, NULL, rep_gi, .entry = 1 },
    [H_X21_UPDATE] = { "xx_ribbon_update", 0x4abff0u, 0, NULL, NULL, rep_gxx21, .entry = 1 },   /* GoXx sub 21 (GC_XX21) */
    [H_X21_POINT] = { "spr_point", 0x4040d0u, 0, NULL, post_gxx21, rep_gxx21 },               /* cdecl, 5 (GC_SPRPT) */
    [H_X21_DRAW] = { "xx_ribbon_draw", 0x4a7860u, 0, NULL, NULL, rep_gxx21, .entry = 1 },     /* sub 21's record callback */
    [H_BL_AIM] = { "xx_aim_update", 0x4b1350u, 0, NULL, NULL, rep_gbolt, .entry = 1 },       /* GoXx sub 11 (GC_BL_AIM) */
    [H_BL_SWEEP] = { "aim_sweep", 0x4aec40u, 0, NULL, NULL, rep_gbolt },                     /* thiscall (GC_BL_SWEEP) */
    [H_BL_PUSH] = { "bolt_push", 0x4b0510u, 8, NULL, NULL, rep_gbolt },                      /* thiscall, 2 */
    [H_BL_DRIFT] = { "bolt_drift", 0x4af9b0u, 4, NULL, NULL, rep_gbolt },                    /* thiscall, 1 */
    [H_BL_SETUP] = { "xx_bolt_setup", 0x4afb30u, 4, NULL, NULL, rep_gbolt },                 /* thiscall, 1: sub 13's set-up */
    [H_BL_UPDATE] = { "xx_bolt_update", 0x4b00e0u, 0, NULL, NULL, rep_gbolt, .entry = 1 },   /* GoXx sub 13 */
    [H_BL_DRAW] = { "xx_bolt_draw", 0x4aed90u, 0, NULL, NULL, rep_gbolt, .entry = 1 },       /* sub 13's record callback */
    [H_BL_RAY] = { "ray_sphere", 0x4c6fd0u, 0, NULL, post_gbolt, rep_gbolt },                /* cdecl, 5; pure */
    [H_GF_VDTOR] = { "file_vdtor", 0x401190u, 4, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_CTOR] = { "file_ctor", 0x401170u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_YIELD] = { "io_yield", 0x4c1840u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_CREATE] = { "file_create", 0x4c1870u, 8, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_OPEN] = { "file_open_read", 0x4c18f0u, 8, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_OPENW] = { "file_open_write", 0x4c1960u, 8, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_CLOSE] = { "file_close", 0x4c19b0u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_TELL] = { "file_tell", 0x4c19e0u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_SEEK] = { "file_seek", 0x4c1a00u, 8, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_DONE] = { "file_done", 0x4c1a80u, 12, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_READ] = { "file_read", 0x4c1aa0u, 12, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_WRITE] = { "file_write", 0x4c1ba0u, 12, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_FLUSH] = { "file_flush", 0x4c1c90u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_SIZE] = { "file_size", 0x4c1cc0u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_EXISTS] = { "gfile_exists", 0x4c1cf0u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_MTIME] = { "file_mtime", 0x4c1d30u, 4, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_DTOR] = { "file_dtor", 0x4c1da0u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_GF_MKDIRS] = { "path_mkdirs", 0x4c7740u, 0, NULL, NULL, rep_gfile, .entry = 1 },
    [H_VF_MBASE] = { "nnk_mount_base", 0x4d3450u, 12, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_MOVER] = { "nnk_mount_overlay", 0x4d3850u, 12, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_LINDEX] = { "nnk_load_index", 0x4d2d80u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_SOPEN] = { "nnk_slot_open", 0x4d3020u, 8, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_GROW] = { "nnk_grow", 0x4d2f50u, 8, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_CMP] = { "nnk_cmp_hash", 0x4d2f40u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_REL] = { "nnk_release", 0x4d30f0u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_TAKE] = { "scratch_take", 0x4cf8f0u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_GIVE] = { "scratch_give", 0x4cf920u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_ULOAD] = { "unpack_load", 0x4c1f00u, 4, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_UFREE] = { "scene_file_free", 0x4c1de0u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_PATHZ] = { "path_z", 0x4c36d0u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_AOPEN] = { "aso_open", 0x4017b0u, 4, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_ALOAD] = { "aso_load", 0x401e90u, 4, NULL, NULL, rep_vfs, .entry = 1 },
    [H_VF_SCNF] = { "scene_file_load", 0x43d210u, 0, NULL, NULL, rep_vfs, .entry = 1 },
    [H_GP_SAVE] = { "user_save_path", 0x4c72b0u, 0, NULL, NULL, rep_gpath, .entry = 1 },
    [H_GP_FOLDER] = { "app_data_dir", 0x4d8b40u, 0, NULL, NULL, rep_gpath, .entry = 1 },
    [H_GP_KNOWN] = { "roaming_app_data", 0x4f1050u, 0, NULL, NULL, rep_gpath, .entry = 1 },
    [H_WP_PROC] = { "wndproc", 0x408820u, 16, NULL, NULL, rep_gwndproc, .entry = 1 },     /* stdcall: the OS's */
    [H_WP_ACTIVE] = { "app_set_active", 0x408720u, 0, NULL, NULL, rep_gwndproc, .entry = 1 },
    [H_WP_PAUSE] = { "app_pause", 0x4cfb70u, 0, NULL, NULL, rep_gwndproc, .entry = 1 },
    [H_WP_NUMPAD] = { "numpad_key", 0x407690u, 0, NULL, NULL, rep_gwndproc, .entry = 1 },
    [H_WP_RESETREQ] = { "reset_request", 0x40ae20u, 0, NULL, NULL, rep_gwndproc, .entry = 1 },
    [H_WP_CURCLR] = { "input_cursor_clear", 0x407930u, 0, NULL, NULL, rep_gwndproc, .entry = 1 },
    [H_SY_STARTUP] = { "system_startup", 0x4cfcf0u, 0, NULL, NULL, rep_gsystem, .entry = 1 },
    [H_SY_OS] = { "os_identify", 0x4cf300u, 0, NULL, NULL, rep_gsystem, .entry = 1 },
    [H_SY_PERIOD] = { "time_init_period", 0x4cf1e0u, 0, NULL, NULL, rep_gsystem, .entry = 1 },
    [H_SY_HANDLERS] = { "sys_handlers", 0x4cfc00u, 0, NULL, NULL, rep_gsystem, .entry = 1 },
    [H_AP_PUMP] = { "app_pump", 0x40b0a0u, 0, NULL, NULL, rep_gapp, .entry = 1 },          /* the run plays inside it */
    [H_AP_EINI] = { "engine_ini", 0x4068e0u, 0, NULL, NULL, rep_gapp, .entry = 1 },
    [H_AP_WINDOW] = { "app_window", 0x408f40u, 0, NULL, NULL, rep_gapp, .entry = 1 },
    [H_AP_INIT] = { "app_init", 0x40a320u, 0, NULL, NULL, rep_gapp_init, .entry = 1 },
    [H_AP_MAIN] = { "app_main", 0x40aa50u, 0, NULL, NULL, rep_gapp_init, .entry = 1 },
    [H_AP_BEGIN] = { "d3d_begin", 0x4078d0u, 0, NULL, NULL, rep_gapp_init, .entry = 1 },
    [H_AP_END] = { "d3d_end", 0x4078f0u, 0, NULL, NULL, rep_gapp_init, .entry = 1 },
    [H_AP_PRESENT] = { "d3d_present", 0x407910u, 0, NULL, NULL, rep_gapp_init, .entry = 1 },
    [H_AP_WINMAIN] = { "app_winmain", 0x40abe0u, 16, NULL, NULL, rep_gapp_init, .entry = 1 },   /* the CRT's start calls it */
    [H_AP_WMTRY] = { "app_main_try", 0x40abd0u, 16, NULL, NULL, rep_gapp_init, .entry = 1 },
    [H_SM_LAG] = { "input_lag_reset", 0x4d3bf0u, 0, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_TOP] = { "top_set0", 0x40b180u, 4, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_EXT] = { "path_set_ext", 0x4c3de0u, 0, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_TRIS] = { "trilist_alloc", 0x4f12e0u, 4, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_NOVID] = { "rd_no_video", 0x4d6fe0u, 0, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_STUB] = { "store_stub", 0x4bb5b0u, 0, NULL, NULL, rep_gsmall, .entry = 1 },     /* 1 byte + padding */
    [H_SM_AST2] = { "actor_state2", 0x44cfc0u, 0, NULL, NULL, rep_gsmall, .entry = 1 },   /* 1 byte + padding */
    [H_SM_XX28] = { "xx_ripples_setup", 0x4a2600u, 4, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_XX30] = { "xx_fade_update", 0x4a7a90u, 0, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_XX30D] = { "xx_fade_draw", 0x4a4750u, 0, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_PATHC] = { "path_compose", 0x4c3c90u, 0, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_COLL] = { "col_load", 0x4eb2c0u, 8, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_SM_COLP] = { "col_parse", 0x4eb110u, 8, NULL, NULL, rep_gsmall, .entry = 1 },
    [H_GA_VOL_MB] = { "ga_vol_mb", 0x4d4a40u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_FADE_ALL] = { "ga_fade_all", 0x4d54f0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_VOL_MUSIC] = { "ga_vol_music", 0x4d56f0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_VOL_SE] = { "ga_vol_se", 0x4d5720u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_INIT_STREAMS] = { "ga_init_streams", 0x4d4b20u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_CHAN_SET] = { "ga_chan_set", 0x4d5820u, 4, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_CHAN_FADE] = { "ga_chan_fade", 0x4d5870u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_CMD_PLAY] = { "ga_cmd_play", 0x4d5910u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_CMD_VOLUME] = { "ga_cmd_volume", 0x4d5960u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_COMMIT] = { "ga_commit", 0x4d5db0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_BANK_CTOR] = { "ga_bank_ctor", 0x4d5dd0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_VOICE_PICK] = { "ga_voice_pick", 0x4d5de0u, 4, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_BANK_PLAY] = { "ga_bank_play", 0x4d6090u, 16, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_BANK_FADE] = { "ga_bank_fade", 0x4d61b0u, 16, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_BANK_VOLUME] = { "ga_bank_volume", 0x4d6230u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_BANK_TICK] = { "ga_bank_tick", 0x4d6290u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_TAG] = { "ga_ogg_tag", 0x4ee0c0u, 4, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_VOLUME] = { "ga_ogg_volume", 0x4ee170u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_PLAY] = { "ga_ogg_play", 0x4ee2a0u, 4, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_STOP] = { "ga_ogg_stop", 0x4ee2d0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_STREAM_CTOR] = { "ga_stream_ctor", 0x4ee5e0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_CTOR] = { "ga_ogg_ctor", 0x4ee6e0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_MUSIC_PLAY] = { "ga_music_play", 0x4d50a0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_CLOSE] = { "ga_ogg_close", 0x4ee180u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_DECODE] = { "ga_ogg_decode", 0x4ee210u, 16, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_REFILL] = { "ga_ogg_refill", 0x4ee320u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_OPEN] = { "ga_ogg_open", 0x4ee780u, 8, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_CB_READ] = { "ga_cb_read", 0x4ee070u, 0, NULL, NULL, rep_gau, .entry = 1 },     /* the vorbisfile callbacks (cdecl): */
    [H_GA_CB_SEEK] = { "ga_cb_seek", 0x4ee080u, 0, NULL, NULL, rep_gau, .entry = 1 },     /* the DLL calls retail's VAs */
    [H_GA_CB_CLOSE] = { "ga_cb_close", 0x4ee0a0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_CB_TELL] = { "ga_cb_tell", 0x4ee0b0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_THREAD] = { "ga_thread", 0x4d59b0u, 4, NULL, NULL, rep_gau, .entry = 1 },      /* the sound fiber's body: never returns */
    [H_GA_THCHECK] = { "ga_thread_check", 0x4edcc0u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_OGG_EXT] = { "ga_ogg_ext", 0x4ee710u, 0, NULL, NULL, rep_gau, .entry = 1 },
    [H_GA_PAUSE] = { "ga_snd_pause", 0x4d4a60u, 0, NULL, NULL, rep_gau, .entry = 1 },   /* app_pause's gate (focus loss): src/gaudpause.c */
    [H_GA_OGG_RESUME] = { "ga_ogg_resume", 0x4ee2f0u, 0, NULL, NULL, rep_gau, .entry = 1 },   /* vt + 0x14 (the pause walk's) */
    [H_G2_TITLE_PICK_NEW] = { "title_pick_new", 0x498490u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_PICK_TA] = { "title_pick_ta", 0x4984b0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_PICK_LOAD] = { "title_pick_load", 0x4987d0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_PICK_OPT] = { "title_pick_opt", 0x498860u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_DIFF0] = { "title_diff0", 0x4993b0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_DIFF1] = { "title_diff1", 0x4993d0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_DIFF2] = { "title_diff2", 0x4993f0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_MODE_PICK2] = { "title_mode_pick2", 0x4992a0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_PICK_STANDARD] = { "title_pick_standard", 0x499200u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TA_STAGE_BEGIN] = { "ta_stage_begin", 0x4989e0u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_DEMO_MAP_SET] = { "demo_map_set", 0x498440u, 4, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_DIALOG_PICK] = { "dialog_pick", 0x49a750u, 4, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_DIALOG_MSG] = { "dialog_msg", 0x49a0f0u, 12, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_EFFECTS_SL2_LOAD] = { "effects_sl2_load", 0x42fe00u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_SL2_LOAD] = { "sl2_load", 0x4ba650u, 4, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TEX_REHOOK] = { "tex_rehook", 0x430270u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_RC_PURGE] = { "rc_purge", 0x4dc250u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_PARTICLE_HIT_START] = { "particle_hit_start", 0x42a260u, 16, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_SKYBOX_SETUP] = { "skybox_setup", 0x497bd0u, 12, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_BOSS2_DRAW] = { "boss2_draw", 0x473090u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_MAIN2_CLEAR0_A] = { "main2_clear0_a", 0x49bb30u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_MAIN2_CLEAR0_B] = { "main2_clear0_b", 0x49c890u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_PICK_CATA] = { "title_pick_cata", 0x499250u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_DIFF_AGAIN] = { "title_diff_again", 0x499410u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_G2_TITLE_BACK] = { "title_back", 0x498470u, 0, NULL, NULL, rep_g2, .entry = 1 },
    [H_GR_ANIM_CTL_INIT] = { "anim_ctl_init", 0x4e8b10u, 8, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_ANIM_CTL_RESET] = { "anim_ctl_reset", 0x4e85a0u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_MIRROR_FMT_OK] = { "mirror_fmt_ok", 0x4b9d00u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_MIRROR_TARGET] = { "mirror_target", 0x4b9e00u, 24, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_MIRROR_RELEASE] = { "mirror_release", 0x4b9cc0u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_RIBBON_MESH] = { "ribbon_mesh", 0x4bae50u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_RIBBON_INIT] = { "ribbon_init", 0x4bafc0u, 12, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_COCT_FREE] = { "coct_free", 0x4e8c60u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_COCT_TREE_FREE] = { "coct_tree_free", 0x4e9560u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_CPART_FREE] = { "cpart_free", 0x4ead20u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_COCT_LOAD] = { "coct_load", 0x4eaef0u, 8, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_RT_TEX_CLEAR] = { "rt_tex_clear", 0x4df2a0u, 0, NULL, NULL, rep_gr, .entry = 1 },
    [H_GR_RT_SETUP] = { "rt_setup", 0x4df590u, 16, NULL, NULL, rep_gr, .entry = 1 },
    [H_DT_RT_RELEASE] = { "rt_release", 0x4df270u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_CHAN_TEXT_FREE] = { "chan_text_free", 0x4245b0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_SPRITE_TEX_FREE] = { "sprite_tex_free", 0x424eb0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_INFOBAR_TEX_FREE] = { "infobar_tex_free", 0x416f30u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_EFFECT_CHECK] = { "effect_check", 0x426e10u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_EFFECT_DTOR] = { "effect_dtor", 0x428110u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_EFFECT_DELETE] = { "effect_delete", 0x429030u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_LOCUS_DTOR] = { "locus_dtor", 0x48dc40u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_LOCUS_DELETE] = { "locus_delete", 0x48df00u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_MESH_DTOR] = { "mesh_dtor", 0x48eee0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_MESH_DELETE] = { "mesh_delete", 0x48f1a0u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_PARTICLE_DTOR] = { "particle_dtor", 0x48fc50u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_PARTICLE_DELETE] = { "particle_delete", 0x48fd90u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_POPUP_DTOR] = { "popup_dtor", 0x490120u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_POPUP_DELETE] = { "popup_delete", 0x4901c0u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_SCRIPT_DTOR] = { "script_dtor", 0x491570u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_SCRIPT_DELETE] = { "script_delete", 0x491640u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_SKY_DELETE] = { "sky_delete", 0x497b50u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_DEMO_DTOR] = { "demo_dtor", 0x4986b0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_DEMO_DELETE] = { "demo_delete", 0x498920u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_DIALOG_DTOR] = { "dialog_dtor", 0x49a8c0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_DIALOG_DELETE] = { "dialog_delete", 0x49a9d0u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_MAIN2_DTOR] = { "main2_dtor", 0x49baa0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_MAIN2_DELETE] = { "main2_delete", 0x49bb40u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_SHOP2_DTOR] = { "shop2_dtor", 0x49c990u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_SHOP2_DELETE] = { "shop2_delete", 0x49d600u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_WNDTEXT_DTOR] = { "wndtext_dtor", 0x49d8c0u, 0, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_WNDTEXT_DELETE] = { "wndtext_delete", 0x49ddc0u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_DT_XX_DELETE] = { "xx_delete", 0x4a47a0u, 4, NULL, NULL, rep_dt, .entry = 1 },
    [H_GM_0] = { "rm_tabs_ctor", 0x41e5e0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_1] = { "rm_grid9_ctor", 0x4145f0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_2] = { "rm_grid8_ctor", 0x415260u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_3] = { "rm_grid15_ctor", 0x4160b0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_4] = { "rm_grid20_ctor", 0x412d00u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_5] = { "rm_cgrid12_ctor", 0x4138c0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_6] = { "rm_cgrid32_ctor", 0x417a90u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_7] = { "rm_cgrid24_ctor", 0x419280u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_8] = { "rm_flags_ctor", 0x410be0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_9] = { "rm_saves_ctor", 0x41d2a0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_10] = { "rm_panel3a_ctor", 0x40f6d0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_11] = { "rm_panel3b_ctor", 0x40ffb0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_12] = { "rm_panel2_ctor", 0x40eec0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_13] = { "rm_status_ctor", 0x41b430u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_14] = { "rm_gauge_ctor", 0x41ab80u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_15] = { "rm_pair_ctor", 0x41f200u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_16] = { "rm_infobar_ctor", 0x416a50u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_17] = { "sh_upgrade_ctor", 0x40e1b0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_18] = { "sh_upanel_ctor", 0x40d5c0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_19] = { "sh_uresult_ctor", 0x40c3d0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_20] = { "sh_panel_ctor", 0x424490u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_21] = { "sh_cgrid12_ctor", 0x422880u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_22] = { "sh_cgrid4_ctor", 0x423310u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_23] = { "sh_panel2_ctor", 0x421130u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_24] = { "sh_list_ctor", 0x421aa0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_25] = { "sh_qty_ctor", 0x4202d0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_26] = { "rbmfont_ctor", 0x42cfc0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_27] = { "nnk_vfs_ctor", 0x4d33a0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_28] = { "gm_thread_ctor", 0x4edc50u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GM_29] = { "gm_eaxl_ctor", 0x4eefa0u, 0, NULL, NULL, rep_gm, .entry = 1 },
    [H_GMS_TFONT] = { "timer_font_static_init", 0x529a00u, 0, NULL, NULL, rep_gms, .entry = 1 },   /* the CRT's initializers */
    [H_GMS_MFONT] = { "menu_font_static_init", 0x529a20u, 0, NULL, NULL, rep_gms, .entry = 1 },
    [H_GMS_VFS] = { "vfs_static_init", 0x529c30u, 0, NULL, NULL, rep_gms, .entry = 1 },
    [H_GMS_THREAD] = { "thread_static_init", 0x529d60u, 0, NULL, NULL, rep_gms, .entry = 1 },
    [H_GMS_EAXL] = { "eaxl_static_init", 0x529da0u, 0, NULL, NULL, rep_gms, .entry = 1 },
    [H_PL_START] = { "platform_startup", 0x408180u, 0, NULL, NULL, rep_gplatform, .entry = 1 },   /* rh_gplatform.inc */
    [H_PL_OS] = { "os_at_least", 0x406670u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_PL_STATS] = { "platform_stats", 0x4c03c0u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_PL_ACH] = { "platform_ach_get", 0x4bfc80u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_MDL_MDTOR] = { "mdl_model_dtor", 0x4e62a0u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_MDL_TDTOR] = { "mdl_track_dtor", 0x4e6170u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_CTL_RESET_J] = { "anim_ctl_reset", 0x46f600u, 0, NULL, NULL, rep_gplatform, .entry = 1 },   /* jmp 0x4e85a0 */
    [H_TR_SAVE] = { "ta_records_save", 0x441b40u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_TR_CSAVE] = { "ta_records_cat_save", 0x441e10u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    [H_TR_KEY] = { "ta_key_decode", 0x4c7520u, 0, NULL, NULL, rep_gplatform, .entry = 1 },
    /* endgame (rh_gcredits.inc) */
    [H_CR_START] = { "credits_start", 0x40c0c0u, 0, NULL, NULL, rep_gcredits, .entry = 1 },     /* 0x40c2b0's tail jmps */
    [H_CR_END] = { "credits_end", 0x40bda0u, 0, NULL, NULL, rep_gcredits, .entry = 1 },         /* 0x40bfc0's tail jmp, 0x40c0c0 */
    [H_CR_TICK] = { "credits_tick", 0x40c070u, 0x14, NULL, NULL, rep_gcredits, .entry = 1 },    /* the timer's callback (by VA) */
    [H_CR_INI] = { "ini_path", 0x406890u, 0, NULL, NULL, rep_gcredits, .entry = 1 },            /* 0x40bda0, 0x42e600 */
    [H_CR_TA2] = { "ta2_records_save", 0x4420e0u, 0, NULL, NULL, rep_gcredits, .entry = 1 },    /* 0x40bda0 */
    [H_CR_PACER] = { "pacer_elapsed_ms", 0x4dcfc0u, 0, NULL, NULL, rep_gcredits, .entry = 1 },  /* 0x40bfc0, 0x491660 */
    [H_EN38]           = { "enemy_ai38",        0x467d10u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN45]           = { "enemy_ai45",        0x4696d0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN49]           = { "enemy_ai49",        0x46b910u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_GS_PLAY]        = { "gs_play",           0x4432a0u, 0, NULL, NULL, rep_gsd },
    [H_GS_PLAY_AT]     = { "gs_play_at",        0x4432f0u, 0, NULL, NULL, rep_gsd },
    [H_GS_LOAD]        = { "gs_effect_load",    0x4431a0u, 0, NULL, NULL, rep_gsd },
    [H_GS_QUEUE]       = { "gs_queue_play",     0x4d5370u, 0, NULL, NULL, rep_gsd },
    [H_GS_QUEUE_AT]    = { "gs_queue_play_at",  0x4d53f0u, 0, NULL, NULL, rep_gsd },
    [H_GS_SLOT]        = { "gs_slot_alloc",     0x4d4ce0u, 0, NULL, NULL, rep_gsd },
    [H_GS_RESTORE]     = { "gs_bank_restore",   0x4d5eb0u, 0, NULL, NULL, rep_gsd },
    [H_GS_BANK_LOAD]   = { "gs_bank_load",      0x4d5610u, 0, NULL, NULL, rep_gsd },
    [H_GS_BANK_CREATE] = { "gs_bank_create",    0x4d69b0u, 8, NULL, NULL, rep_gsd },
    [H_GS_VOICE_CTOR]  = { "gs_voice_ctor",     0x4d68d0u, 0, NULL, NULL, rep_gsd, .entry = 1 },   /* the CRT vector constructor calls it by pointer */
    [H_GS_VOICE_INIT]  = { "gs_voice_init",     0x4d6840u, 0, NULL, NULL, rep_gsd },
    [H_GS_EAX]         = { "gs_eax_query",      0x4eef40u, 8, NULL, NULL, rep_gsd },
    [H_GS_WAVE_LOAD]   = { "gs_wave_load",      0x4ef110u, 4, NULL, NULL, rep_gsd },
    [H_GS_WAVE_FREE]   = { "gs_wave_free",      0x4ef230u, 0, NULL, NULL, rep_gsd },
    [H_GS_WAVE_UPLOAD] = { "gs_wave_upload",    0x4ef250u, 8, NULL, NULL, rep_gsd },
    [H_FX_PLACE]       = { "fx_place",          0x4281f0u, 0xc, NULL, NULL, rep_fxi },
    [H_PSYS_INIT]      = { "psys_init",         0x4294c0u, 0x10, NULL, NULL, rep_fxi },
    [H_PSYS_RING]      = { "psys_ring",         0x427c80u, 0, NULL, NULL, rep_fxi },
    [H_RAND_CONE]      = { "rand_cone",         0x429270u, 0, NULL, NULL, rep_fxi },
    [H_VEC_TURN]       = { "vec_turn",          0x427b10u, 0, NULL, NULL, rep_fxi },
    [H_BASIS_FROM]     = { "basis_from",        0x427830u, 0, NULL, NULL, rep_fxi },
    [H_ROT_AXES]       = { "rot_axes",          0x427a20u, 0, NULL, NULL, rep_fxi },
    [H_FX_RSCALE]      = { "fx_rscale",         0x429440u, 0, NULL, NULL, rep_fxi, .fret = 1 },
    [H_EFFECT_NEW]     = { "effect_new",        0x428fa0u, 0, NULL, NULL, rep_fxi },
    [H_PARTICLE_NEW]   = { "particle_new",      0x48fdc0u, 0, NULL, NULL, rep_fxi },
    [H_GOBASE_INIT]    = { "gobase_init",       0x46c310u, 8, NULL, NULL, rep_fxi },
    [H_DMG_ROLL]       = { "dmg_roll",          0x46ce00u, 0, NULL, NULL, rep_dmgh },
    [H_DMG_PLAYER]     = { "dmg_player",        0x46cfd0u, 0, NULL, NULL, rep_dmgh },
    [H_DMG_ALLY]       = { "dmg_ally",          0x46d1e0u, 0, NULL, NULL, rep_dmgh },
    [H_HURT_PLAYER]    = { "hurt_player",       0x46e930u, 0, NULL, NULL, rep_dmgh },
    [H_HURT_ACTOR]     = { "hurt_actor",        0x46db80u, 0, NULL, NULL, rep_dmgh },
    [H_BOOST_ADD]      = { "boost_add",         0x44fea0u, 0, NULL, NULL, rep_dmgh },
    [H_DMG_NUMBER]     = { "dmg_number",        0x46cd10u, 0, NULL, NULL, rep_dmgh },
    [H_PAD_CUE]        = { "pad_cue",           0x4d3dc0u, 0, NULL, NULL, rep_dmgh },
    [H_PARTICLE_HIT]   = { "particle_hit",      0x48fb20u, 12, NULL, NULL, rep_dmgh },
    [H_EXP_AWARD]      = { "exp_award",         0x46c980u, 0, NULL, NULL, rep_dmgh, .fret = 1 },
    [H_HP_ADD]         = { "hp_add",            0x46c7a0u, 0, NULL, NULL, rep_dmgh },
    [H_HP_HUD]         = { "hp_hud",            0x46c760u, 0, NULL, NULL, rep_dmgh },
    [H_HIT_STOP]       = { "hit_stop",          0x449ac0u, 4, NULL, NULL, rep_dmgh },
    [H_FX_SPAWN]       = { "fx_spawn",          0x429a20u, 0, NULL, NULL, rep_fxs },
    [H_AI_PRESTEP]     = { "ai_prestep",        0x454f10u, 0, NULL, NULL, rep_gst, .entry = 1 },
    [H_AI_EVENT]       = { "ai_event",          0x454e90u, 4, NULL, NULL, rep_gst },
    [H_AI_HIT]         = { "ai_hit",            0x454a00u, 8, NULL, NULL, rep_gst },
    [H_AI_DIE]         = { "ai_die",            0x4556d0u, 0, NULL, NULL, rep_gst, .entry = 1 },
    [H_ACTORS_FELL]    = { "actors_fell",       0x42e590u, 0, NULL, NULL, rep_gst },
    [H_EN3]            = { "enemy_ai3",         0x45e990u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN7]            = { "enemy_ai7",         0x45f660u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN9]            = { "enemy_ai9",         0x460260u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN10]           = { "enemy_ai10",        0x4605f0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN21]           = { "enemy_ai21",        0x4632e0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN26]           = { "enemy_ai26",        0x464c50u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN30]           = { "enemy_ai30",        0x4663c0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN35]           = { "enemy_ai35",        0x467250u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN42]           = { "enemy_ai42",        0x469210u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN12]           = { "enemy_ai12",        0x460e80u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN13]           = { "enemy_ai13",        0x461160u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN19]           = { "enemy_ai19",        0x462cd0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN24]           = { "enemy_ai24",        0x464360u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN25]           = { "enemy_ai25",        0x464680u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN40]           = { "enemy_ai40",        0x468450u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN62]           = { "enemy_ai62",        0x45aca0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN63]           = { "enemy_ai63",        0x45b370u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN71]           = { "enemy_ai71",        0x4563c0u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_EN72]           = { "enemy_ai72",        0x456720u, 0, NULL, NULL, rep_en, .entry = 1 },
    [H_RAY_CAST_B]     = { "ray_cast_b",        0x437970u, 0, pre_cast, post_cast, rep_cast },
    [H_MESH_RAY_B]     = { "mesh_ray_b",        0x48ed00u, 4, pre_cast, post_cast, rep_cast },
    [H_AI_TAKE_OFF]    = { "ai_take_off",       0x4539f0u, 4, NULL, NULL, rep_ec },
    [H_AI_CHILDREN]    = { "ai_children",       0x453fe0u, 0, NULL, NULL, rep_ec },
    [H_ANG_FROM_DEG]   = { "ang_from_deg",      0x446eb0u, 0, NULL, NULL, rep_ec, .fret = 1 },
    [H_ESTATS]         = { "enemy_stats",       0x42f5e0u, 0, NULL, NULL, rep_ec },
    [H_EMEL_ADD]       = { "emel_add",          0x46c840u, 0, NULL, NULL, rep_ec },
    [H_GOLD_ADD]       = { "gold_add",          0x46c880u, 0, NULL, NULL, rep_ec },
    [H_FX_END_OWNED]   = { "fx_end_owned",      0x4286d0u, 0, NULL, NULL, rep_ec },
    [H_VEC_XZ_UNIT]    = { "vec_xz_unit",       0x41f810u, 0, NULL, NULL, rep_ec },
    [H_ACTOR_PLACE]    = { "actor_place",       0x44a590u, 8, NULL, NULL, rep_ec },
    [H_FX_ATTACH]      = { "fx_attach",         0x4283c0u, 0x14, NULL, NULL, rep_ec },
    [H_AI_RESET]        = { "ai_reset",            0x453700u, 0, pre_ai, post_ai, rep_ai },
    [H_AI_RESET2]       = { "ai_reset2",           0x453730u, 0, pre_ai, post_ai, rep_ai },
    [H_AI_STOP]         = { "ai_stop",             0x453a20u, 4, pre_ai, post_ai, rep_ai },
    [H_AI_MOVEP]        = { "ai_move_params",      0x453b00u, 4, pre_ai, post_ai, rep_ai },
    [H_AI_HOVERP]       = { "ai_hover_params",     0x453b30u, 4, pre_ai, post_ai, rep_ai },
    [H_AI_INIT]         = { "ai_init",             0x4540b0u, 0, pre_ai, post_ai, rep_ai },
    [H_AI_FACE]         = { "ai_face",             0x453770u, 8, pre_ai, post_ai, rep_ai },
    [H_AI_HOVER]        = { "ai_hover",            0x4537e0u, 4, pre_ai, post_ai, rep_ai },
    [H_AI_FLOAT]        = { "ai_float",            0x453920u, 0, pre_ai, post_ai, rep_ai },
    [H_AI_ATTACK]       = { "ai_attack",           0x453a50u, 0x28, NULL, NULL, rep_ai },   /* the id counter 0x56ec80: replace only */
    [H_AI_AIM]          = { "ai_aim",              0x453d40u, 4, pre_ai, post_ai, rep_ai },
    [H_AI_PROBE]        = { "ai_probe",            0x454700u, 0xc, NULL, NULL, rep_ai },   /* gated: replace only */
    [H_AI_WALK]         = { "ai_walk",             0x454830u, 8, NULL, NULL, rep_ai },
    [H_AI_WANDER]       = { "ai_wander",           0x4554b0u, 0, NULL, NULL, rep_ai },
    [H_AI_IDLE]         = { "ai_idle",             0x455c10u, 0, NULL, NULL, rep_ai },
    [H_AI_SEES]         = { "ai_sees",             0x4541c0u, 0x10, pre_ai, post_ai, rep_ai },
    [H_AI_CHASE]        = { "ai_chase",            0x454310u, 0x10, pre_ai, post_ai, rep_ai },
    [H_AI_STEP]         = { "ai_step_ahead",       0x454570u, 8, pre_ai, post_ai, rep_ai },
    [H_CHAN_SET]        = { "chan_set",            0x402930u, 4, pre_ai, post_ai, rep_ai },
    [H_CHAN_MOTION]     = { "chan_motion",         0x403b10u, 8, pre_ai, post_ai, rep_ai },
    [H_RANDOM_RANGE]    = { "random_range",        0x429130u, 0, pre_ai, post_ai, rep_ai, .fret = 1 },
    [H_RV_DEPTH]        = { "rv_depth_in",         0x4c5720u, 0, pre_xx, post_xx, rep_xx },
    [H_RS_LIGHT_SET]    = { "rs_light_set",        0x436240u, 0, pre_xx, post_xx, rep_xx },
    [H_EMOTION_UPDATE]  = { "emotion_update",      0x48d800u, 0, NULL, NULL, rep_emotion_update, .entry = 1 },   /* GoEmotion's slot 2 */
    [H_WNDTEXT_UPDATE]  = { "wndtext_update",      0x49e700u, 0, NULL, NULL, rep_wndtext_update, .entry = 1 },   /* GoWndText's slot 2 */
    [H_SCRIPT_UPDATE]   = { "script_update",       0x494700u, 0, NULL, NULL, rep_disp, .entry = 1 },   /* the classes' slot 2 */
    [H_DEMO_UPDATE]     = { "demo_update",         0x49a050u, 0, NULL, NULL, rep_disp, .entry = 1 },
    [H_ACTOR_UPDATE]    = { "actor_update",        0x448f20u, 0, NULL, NULL, rep_disp, .entry = 1 },
    [H_XX_UPDATE]       = { "xx_update",           0x4ae610u, 0, NULL, NULL, rep_disp, .entry = 1 },
    [H_MESH_UPDATE]     = { "mesh_update",         0x48f8d0u, 0, NULL, NULL, rep_mesh_update, .entry = 1 },   /* GoMesh's slot 2 */
    [H_INPUT_CLEAR]     = { "input_clear",         0x4d3bc0u, 0, pre_cur, post_cur, rep_cur },
    [H_MAIN2_UPDATE]    = { "main2_update",        0x49c730u, 0, NULL, NULL, rep_wnd, .entry = 1 },   /* GoWndMain2's slot 2 */
    [H_SHOP2_UPDATE]    = { "shop2_update",        0x49d620u, 0, NULL, NULL, rep_wnd, .entry = 1 },   /* GoWndShop2's slot 2 */
    [H_CURSOR_STICK]    = { "cursor_stick",        0x434e50u, 0, pre_cur, post_cur, rep_cur },
    [H_HUD_UPDATE]      = { "hud_update",          0x4442c0u, 0, pre_hudu, post_hudu, rep_hudu },
    [H_MAP_LOAD]        = { "map_load",            0x43fac0u, 0, NULL, NULL, rep_ml },
    [H_MAP_DIR]         = { "map_dir",             0x43d020u, 0, pre_ml, post_ml, rep_ml },
    [H_FLASH_RESET]     = { "flash_reset",         0x442980u, 0, pre_ml, post_ml, rep_ml },
    [H_FLASH_LAYOUT]    = { "flash_layout",        0x442810u, 0, pre_ml, post_ml, rep_ml, .tail = 1 },   /* 0x4429c5: jmp */
    [H_FLASH_UNIT]      = { "flash_unit",          0x4426d0u, 0, pre_ml, post_ml, rep_ml },
    [H_RV_CLIP]         = { "rv_clip",             0x4c5100u, 0, pre_ml, post_ml, rep_ml },
    [H_HUD_SET]         = { "hud_set",             0x444270u, 16, pre_ml, post_ml, rep_ml },
    [H_ITEM_CAP]        = { "ps_item_cap",         0x445990u, 0, NULL, post_ml, rep_ml },
    [H_PS_UPDATE]       = { "ps_update",           0x42ecf0u, 0, NULL, NULL, rep_ml },
    [H_SCRIPT_START]    = { "script_start",        0x43e070u, 0, NULL, NULL, rep_ml },
    [H_PS_AURAS]        = { "ps_auras",            0x44f1b0u, 0, NULL, NULL, rep_ml },
    [H_BGM_PLAY]        = { "bgm_play",            0x43df10u, 0, NULL, NULL, rep_ml },
    [H_BGM_FIND]        = { "bgm_find",            0x43d1d0u, 0, NULL, post_ml, rep_ml },
    [H_HUD_GAUGE_SET]   = { "hud_gauge_set",       0x44ea80u, 0, pre_ml, post_ml, rep_ml },
    [H_PAUSE]           = { "pause_toggle",        0x446380u, 0, NULL, NULL, rep_ml, .entry = 1 },   /* the frame's gate */
    [H_HUD_COLOR]       = { "hud_color",           0x444190u, 0, pre_hudu, post_hudu, rep_hudu, .tail = 1 },   /* 0x4444a4 / 0x4444ca: jmp */
    [H_RV_FOLLOW]       = { "rv_follow",           0x439580u, 0, pre_rv, post_rv, rep_rv },
    [H_ACTOR_KILL]      = { "actor_kill",          0x448ed0u, 0, pre_actor_kill, post_actor_kill, rep_actor_kill },
    /* the AniScript's object handlers (src/gmotobj.c), the animation controller (src/ranimstep.c), the mesh's draw, the
     * listener (rh_gmotobj.inc) */
    [H_MO_OBJECT]       = { "mot_object",          0x4044c0u, 0xc, NULL, NULL, rep_mob },   /* gated: replace only */
    [H_MO_LOCUS]        = { "mot_locus",           0x44fb50u, 8, NULL, NULL, rep_mob },
    [H_MO_EFFECT]       = { "mot_effect",          0x403ca0u, 8, NULL, NULL, rep_mob },
    [H_MO_SHOT]         = { "mot_shot",            0x403f30u, 0xc, NULL, NULL, rep_mob },
    [H_LOCUS_NEW]       = { "locus_new",           0x48df40u, 0, pre_mob, post_mob, rep_mob },
    [H_LOCUS_SETUP]     = { "locus_setup",         0x48dca0u, 0x34, pre_mob, post_mob, rep_mob },
    [H_ANIM_SET]        = { "anim_set",            0x4e8650u, 0x10, pre_mob, post_mob, rep_mob },
    [H_ANIM_SNAP]       = { "anim_snap_blend",     0x4e3100u, 0, pre_mob, post_mob, rep_mob },
    [H_ANIM_STEP]       = { "anim_step",           0x4e8850u, 4, pre_mob, post_mob, rep_mob },
    [H_ANIM_CPOSE]      = { "anim_ctl_pose",       0x4e8a00u, 8, pre_mob, post_mob, rep_mob },
    [H_ANIM_COPY]       = { "anim_copy",           0x4e3050u, 8, pre_mob, post_mob, rep_mob },
    [H_ANIM_PTS]        = { "anim_points",         0x4e3c30u, 0, pre_mob, post_mob, rep_mob },
    [H_ANIM_PTS_OUT]    = { "anim_points_out",     0x4e2fd0u, 4, pre_mob, post_mob, rep_mob },
    [H_MESH_DRAW]       = { "mesh_draw",           0x48f050u, 0, NULL, NULL, rep_mob, .entry = 1 },   /* the records' callback */
    [H_LISTENER]        = { "snd_listener",        0x4d67c0u, 0, pre_mob, post_mob, rep_mob },
    [H_OBJS_SWEEP]      = { "objs_sweep",          0x436500u, 0, NULL, NULL, rep_objs_sweep, .entry = 1 },   /* the frame's gate */
    [H_OBJS_RESET]      = { "objs_reset",          0x436900u, 0, NULL, NULL, rep_objs_reset, .entry = 1 },   /* frame_pre's gate */
    /* H_POOL_ALLOC / H_POOL_FREE: rh_hooks_install fills them (POOL_ALLOC_VA, POOL_FREE_VA) */
};

void rh_hooks_install(void)
{
    for (int i = 0; i < 25; i++) {
        H[H_POOL_ALLOC + i] = (hook_t){ "pool_alloc", POOL_ALLOC_VA[i], 4, pre_pool, post_pool, rep_pool };
        H[H_POOL_FREE + i] = (hook_t){ "pool_free", POOL_FREE_VA[i], 4, pre_pool, post_pool, rep_pool };
    }
    msvccrt_rows();                         /* the ported CRT (rh_msvccrt_rows.h) */
    static const struct { int first, n; const mc_row *rows; void (*rep)(hframe *); } ROWSETS[] = {   /* rh_*_rows.h row sets */
        { H_GQUIT_FIRST, GQUIT_N, GQUIT_ROWS, rep_gquit }, { H_GQUITDEV_FIRST, GQUITDEV_N, GQUITDEV_ROWS, rep_gquitdev },
        { H_GTEARDOWN_FIRST, GTEARDOWN_N, GTEARDOWN_ROWS, rep_gteardown }, { H_GSHOT_FIRST, GSHOT_N, GSHOT_ROWS, rep_gshot },
        { H_GB7U_FIRST, GB7U_N, GB7U_ROWS, rep_gb7u }, { H_GB7S_FIRST, GB7S_N, GB7S_ROWS, rep_gb7s }, { H_GB8A_FIRST, GB8A_N, GB8A_ROWS, rep_gb8a }, { H_GB8M_FIRST, GB8M_N, GB8M_ROWS, rep_gb8m }, { H_GB8U_FIRST, GB8U_N, GB8U_ROWS, rep_gb8u }, { H_GB8S_FIRST, GB8S_N, GB8S_ROWS, rep_gb8s },
    };
    for (size_t s = 0; s < sizeof ROWSETS / sizeof *ROWSETS; s++)
        for (int k = 0; k < ROWSETS[s].n; k++)
            H[ROWSETS[s].first + k] = (hook_t){ ROWSETS[s].rows[k].name, ROWSETS[s].rows[k].va, ROWSETS[s].rows[k].pops, NULL, NULL,
                                                ROWSETS[s].rep, .entry = 1, .fret = ROWSETS[s].rows[k].batch == 1 };   /* a row
                                           * set's 4th field: 1 = returns st0 (the CRT's own rows keep it as the batch) */
    for (int k = 0; k < GM_ATEXIT_N; k++)   /* the CRT's atexit-only initializers (src/gminit.c) */
        H[H_GMAX_FIRST + k] = (hook_t){ "static_atexit", gm_atexit_thunk_va(k), 0, NULL, NULL, rep_gmax, .entry = 1 };
    for (int k = 0; k < GM_CTOR_N; k++)     /* the CRT's ctor-only initializers (src/gminit.c) */
        H[H_GMCT_FIRST + k] = (hook_t){ "static_ctor", gm_ctor_thunks[k].va, 0, NULL, NULL, rep_gmct, .entry = 1 };
    if (GI2_N != H_GI2_LAST - H_GI2_FIRST + 1) rh_fatal("rh_gminit.inc: GI2 has %d rows, the enum %d", GI2_N, H_GI2_LAST - H_GI2_FIRST + 1);
    for (int k = 0; k < GI2_N; k++)         /* the CRT's other game initializers + their constructors (src/gminit.c) */
        H[H_GI2_FIRST + k] = (hook_t){ GI2[k].name, GI2[k].va, GI2[k].pops, NULL, NULL, rep_gi2, .entry = 1 };
    for (int k = 0; k < AS_N; k++)   /* GoActor's template states (src/gactor.c) */
        H[H_ASHELL + k] = (hook_t){ "actor_shell", g_actor_shells[k].va, 0, NULL, NULL, rep_actor, .entry = 1 };
    if (strcmp(g_ed->tag, "dx9")) for (int i = 0; i < H_N; i++) H[i].va = 0;   /* dx9 VAs only */
    if (!O.hooks) { if (O.standalone || O.survey) rh_fatal("--standalone / --standalone-survey need the hook spec (rhost.py standalone_hooks())"); return; }
    mbcs_init(O.acp);   /* the port's _mbsupr tables from the ANSI code page retail sees (--acp, else this system's), as retail's CRT */
    bind_port();
    check_port_tables();
    if (!O.standalone) check_actor_shells();   /* (reads retail's code: the standalone maps none) */
    build_common();
    char *b = strdup(O.hooks);   /* a full hybrid spec runs past 1 KB */
    for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); if (!c) rh_fatal("bad hook spec %s", t);
        *c = 0; const char *mode = t; char *name = c + 1;
        uint32_t every = 1; char *at = strchr(name, '@'); if (at) { *at = 0; every = strtoul(at + 1, 0, 0); }
        int found = 0;   /* a template's copies: one row each, one name */
        for (int i = 0; i < H_N; i++) {
            if (!H[i].name || strcmp(H[i].name, name)) continue;
            hook_t *h = &H[i];
            found++;
            if (!h->va) { rh_log("hook %s: no VA for edition %s — skipped\n", name, g_ed->tag); continue; }
            h->mode = !strcmp(mode, "shadow") ? 1 : !strcmp(mode, "replace") ? 2 : 0;
            if (h->mode == 2 && !h->rep) rh_fatal("hook %s: differential only (no replace mode)", name);
            if (h->mode == 1 && !h->post) rh_fatal("hook %s: replace only (calls Direct3D: gate = hybrid state + --d3d stream)", name);
            h->every = every;
            if (!h->mode) continue;
            void *stub = entry_stub((int)(h - H));
            if (O.standalone) {   /* no retail code: a jmp thunk at the entry is the only way in (calls, slots, by address, gates) */
                if (h->mode != 2) rh_fatal("hook %s: --standalone runs no retail code to shadow", name);
                rh_sa_thunk(h->va, stub, h->name);
                continue;
            }
            int n = redirect_calls_chain(h->va, stub);
            if (h->tail) n += redirect_jumps(h->va, stub);
            if (h->entry && h->mode == 2) {
                /* callers through pointers (retail's flush calls render tasks by register): the stack at the entry is
                 * a call site's, so the stub runs unchanged; retail's body is never entered (replace only) */
                uint8_t *q = (uint8_t *)(uintptr_t)h->va;
                q[0] = 0xE9;
                *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)stub - (h->va + 5));
            }
            if (O.survey && h->mode == 2) rh_sa_thunk(h->va, stub, h->name);   /* the survey: the standalone's entry thunks too */
            rh_log("hook %s:%s @%08x every=%u: %d call sites%s\n", mode, name, h->va, every, n, h->entry && h->mode == 2 ? " + the entry" : "");
            if (!n && !(h->entry && h->mode == 2)) rh_fatal("hook %s: no direct call sites%s", name, h->entry ? " (entry hooks: replace only)" : "");
        }
        if (!found) rh_fatal("unknown hook %s", name);
    }
    free(b);
    if (O.standalone || O.survey) rh_sa_thunks_done();
}

void rh_hooks_report(void)
{
    for (int i = 0; i < H_N; i++) {
        hook_t *h = &H[i];
        if (!h->mode) continue;
        if (h->mode == 1)
            rh_log("hook-result shadow %s calls=%ld diverge=%ld skipped=%ld compared=%ld%s%s\n", h->name, h->calls, h->diverge,
                   h->skipped, h->compared, h->diverge ? " first: " : "", h->diverge ? h->first : "");
        else rh_log("hook-result replace %s calls=%ld\n", h->name, h->calls);
    }
    if (H[H_RS_SELECT].mode == 2)
        rh_log("hook-note rs_select by combiner: %ld %ld %ld %ld %ld %ld %ld %ld; id bits set %08x, clear %08x\n", g_sel_case[0],
               g_sel_case[1], g_sel_case[2], g_sel_case[3], g_sel_case[4], g_sel_case[5], g_sel_case[6], g_sel_case[7], g_sel_or, ~g_sel_and);
    if (H[H_RS_FLUSH].mode == 2)
        rh_log("hook-note rs_flush records by type 0-3: %ld %ld %ld %ld (other %ld); frames with overlay %ld fade %ld blur %ld resolve %ld; "
               "mesh records flat %ld skinned %ld kind26 %ld kind73 %ld other %ld; water %ld wind %ld alpha %ld\n",
               g_fl_type[0], g_fl_type[1], g_fl_type[2], g_fl_type[3], g_fl_type[4], g_fl_fx[0], g_fl_fx[1], g_fl_fx[2], g_fl_fx[3],
               g_fl_mm[0], g_fl_mm[1], g_fl_mm[2], g_fl_mm[3], g_fl_mm[4], g_fl_mm[5], g_fl_mm[6], g_fl_mm[7]);
    if (H[H_RS_FLUSH].mode == 2 && g_fl_cb[0].fn) {
        char buf[64 * 24], *o = buf;
        for (int i = 0; i < FL_CBS && g_fl_cb[i].fn; i++) o += sprintf(o, " %08x=%ld", g_fl_cb[i].fn, g_fl_cb[i].n);
        rh_log("hook-note rs_flush callbacks (fn=records):%s; untallied %ld\n", buf, g_fl_cb_more);
    }
    if (H[H_RS_MESH_MATERIAL].mode == 2)
        rh_log("hook-note rs_mesh_material (hooked calls) flat %ld skinned %ld kind26 %ld kind73 %ld other %ld; water %ld wind %ld alpha %ld\n",
               g_mm[0], g_mm[1], g_mm[2], g_mm[3], g_mm[4], g_mm[5], g_mm[6], g_mm[7]);
    if (H[H_RS_FRUSTUM].mode == 2) rh_log("hook-note rs_frustum_sphere outside %ld inside %ld\n", g_fr[0], g_fr[1]);
    for (int k = 0; k < 2; k++)
        if (H[k ? H_RS_DRAW_TREE_MORPHED : H_RS_DRAW_TREE].mode == 2)
            rh_log("hook-note %s models %ld skinned %ld no-materials %ld frustum-tested %ld; submeshes flag4 %ld alpha %ld mode40 %ld opaque %ld\n",
                   k ? "rs_draw_tree_morphed" : "rs_draw_tree", g_tree[k][0], g_tree[k][1], g_tree[k][2], g_tree[k][3], g_tree[k][4],
                   g_tree[k][5], g_tree[k][6], g_tree[k][7]);
    if (H[H_RS_FIT].mode)
        rh_log("hook-note rs_fit paths: StretchAspect %ld aspect-1 %ld fitted %ld; modes 0-3: %ld %ld %ld %ld other %ld; cover %ld\n",
               g_fit[0], g_fit[1], g_fit[2], g_fit_mode[0], g_fit_mode[1], g_fit_mode[2], g_fit_mode[3], g_fit_mode[4], g_fit_cover);
    if (H[H_RS_CHANNEL_DRAW].mode == 2)
        rh_log("hook-note rs_channel_draw quads %ld text %ld; unscaled %ld x-fitted %ld y-fitted %ld screen-scaled %ld\n",
               g_ch[0], g_ch[1], g_ch[2], g_ch[3], g_ch[4], g_ch[5]);
    if (H[H_RT_DRAW].mode == 2)
        rh_log("hook-note rt_draw scaled %ld unscaled %ld; x-fitted %ld y-fitted %ld screen-scaled %ld; no texture %ld\n",
               g_rt[0], g_rt[1], g_rt[2], g_rt[3], g_rt[4], g_rt[5]);
    if (H[H_RT_LAYOUT].mode == 2)
        rh_log("hook-note rt_layout cached %ld cleared %ld scaled %ld stopped-by-reveal %ld\n", g_lay[0], g_lay[1], g_lay[2], g_lay[3]);
    if (H[H_RF_BUILD].mode == 1) rh_log("hook-note rf_build screen %ld fitted %ld glyphs %ld\n", g_rfb[0], g_rfb[1], g_rfb[2]);
    if (H[H_STR_SUBST_APPLY].mode == 1) rh_log("hook-note str_subst_apply table-on %ld changed %ld\n", g_subst[0], g_subst[1]);
    if (H[H_RS_QUAD].mode == 1) rh_log("hook-note rs_quad fitted %ld of %ld\n", g_rsq[1], g_rsq[0]);
    if (H[H_HUD_TIME].mode == 2) rh_log("hook-note hud_time frames %ld ms %ld\n", g_hudt[0], g_hudt[1]);
    if (H[H_HUD_DRAW].mode == 2) rh_log("hook-note hud_draw calls %ld shown %ld icon %ld time-attack %ld\n", g_hudd[0], g_hudd[1], g_hudd[2], g_hudd[3]);
    if (H[H_RM_MENU].mode == 2) rh_log("hook-note rm_menu_draw tabs %ld %ld %ld %ld %ld %ld %ld other %ld\n", g_rmm[0], g_rmm[1], g_rmm[2], g_rmm[3], g_rmm[4], g_rmm[5], g_rmm[6], g_rmm[7]);
    if (H[H_PS_EQUIP_FX].mode == 1) rh_log("hook-note ps_equip_fx sword %ld armor %ld shield %ld\n", g_psfx[0], g_psfx[1], g_psfx[2]);
    if (H[H_RM_FLAGS_PANEL].mode == 2) rh_log("hook-note rm_flags_panel calls %ld body %ld state3 %ld state4 %ld\n", g_rmfp[0], g_rmfp[1], g_rmfp[2], g_rmfp[3]);
    if (H[H_RM_INFOBAR].mode == 2) rh_log("hook-note rm_infobar_draw calls %ld box %ld price %ld G %ld top %ld\n", g_rmib[0], g_rmib[1], g_rmib[2], g_rmib[3], g_rmib[4]);
    if (H[H_TITLE_DRAW].mode == 2) rh_log("hook-note title_draw calls %ld wide %ld second-overlay %ld ranking %ld\n", g_ttl[0], g_ttl[1], g_ttl[2], g_ttl[3]);
    if (H[H_APPROACH].mode == 1) rh_log("hook-note approach up %ld down %ld there %ld\n", g_appr[0], g_appr[1], g_appr[2]);
    if (H[H_PIC_DRAW].mode == 2) {
        rh_log("hook-note pic_draw calls %ld textured %ld fitted %ld; names:", g_pic[0], g_pic[1], g_pic[2]);
        for (int k = 0; k < g_pic_nn; k++) rh_log(" %s=%ld", g_pic_names[k], g_pic_name_n[k]);
        rh_log("\n");
    }
    if (H[H_CREDITS_DRAW].mode == 2) rh_log("hook-note credits_draw roll on %ld\n", g_cred);
    if (H[H_RS_GLOW].mode == 2) rh_log("hook-note rs_upload_glow (hooked calls) zero %ld above-1 %ld other %ld\n", g_glw[0], g_glw[1], g_glw[2]);
    if (H[H_BOSS1_DRAW].mode == 2) rh_log("hook-note boss1_draw calls %ld glow %ld flat-glow %ld dp3bump %ld\n", g_b1d[0], g_b1d[1], g_b1d[2], g_b1d[3]);
    if (H[H_FX_SPIN].mode == 2) rh_log("hook-note fx_spin_draw calls %ld fading %ld opaque %ld\n", g_fxs[0], g_fxs[1], g_fxs[2]);
    if (H[H_FX_RIBBON].mode == 2) rh_log("hook-note fx_ribbon_draw calls %ld segments %ld saturated %ld\n", g_fxr[0], g_fxr[1], g_fxr[2]);
    if (H[H_SKY_DRAW].mode == 2) rh_log("hook-note sky_draw calls %ld\n", g_sky);
    if (H[H_SKY_UPDATE].mode == 2) rh_log("hook-note sky_update calls %ld\n", g_skyu);
    if (H[H_POPUP_UPDATE].mode == 2) rh_log("hook-note popup_update calls %ld\n", g_ppu);
    if (H[H_EFFECT_UPDATE].mode == 2) rh_log("hook-note effect_update calls %ld checks %ld\n", g_efg[1], g_efg[0]);
    if (H[H_ANIM_POSE].mode == 2) rh_log("hook-note anim_pose (hooked calls) %ld tracks %ld blended %ld\n", g_pose[0], g_pose[1], g_pose[2]);
    if (H[H_ACTOR_DRAW].mode == 2)
        rh_log("hook-note actor_draw models %ld (no context %ld; uv-scrolled %ld, 0xAB %ld) strips %ld camera-facing %ld world quads %ld; "
               "untextured %ld kind-0 %ld\n", g_act[0], g_act[1], g_act[2], g_act[3], g_act[4], g_act[5], g_act[6], g_act[7], g_act[8]);
    if (H[H_BOSS1_PART].mode == 2) rh_log("hook-note boss1_part_draw calls %ld\n", g_b1p);
    if (H[H_FX_BILL].mode == 2 || H[H_FX_BILL_SHADOW].mode == 2)
        rh_log("hook-note fx_bill_draw near %ld far-dimmed %ld far-lit %ld; shadows %ld\n", g_bill[0], g_bill[1], g_bill[2], g_bill[3]);
    if (H[H_TITLE_PREVIEW].mode == 2) rh_log("hook-note title_preview_draw calls %ld\n", g_tprev);
    if (H[H_FLASH_DRAW].mode == 2) rh_log("hook-note flash_draw calls %ld texture-bound %ld\n", g_flash[0], g_flash[1]);
    if (H[H_LANTERN_DRAW].mode == 2) rh_log("hook-note lantern_draw calls %ld\n", g_lantern);
    gmenu_note();
    gshop_note();
    gboss_note();
    gsave_note();
    gwnddemo_note();
    gtables_note();
    gcache_note();
    gmisc_note();
    gdata_note();
    gpools_note();
    gminit_note();
    gminit2_note();
    gplatform_note();
    gdtor_note();
    gres_note();
    gmisc2_note();
    gaudio_note();
    gboot_note();
    gdevice_note();
    gengine_note();
    gmovie_note();
    gcredits_note();
    zinflate_note();
    gcpu_note();
    gaudmgr_note();
    ginifile_note();
    dmisc_note();
    gxx21_note();
    gbolt_note();
    gfile_note();
    gvfs_note();
    gsystem_note();
    gpath_note();
    gwndproc_note();
    gapp_note();
    gapp_init_note();
    gsmall_note();
    if (g_gmax | g_gmct) rh_log("hook-note static initializers: atexit %ld ctor %ld thunks\n", g_gmax, g_gmct);
    if (H[H_MP_TABS_U].mode == 2)
        rh_log("hook-note menu panels: tab updates %ld resets %ld rects %ld; save names %ld rects %ld; status rects %ld\n",
               g_cnt_mp[0], g_cnt_mp[1], g_cnt_mp[2], g_cnt_mp[3], g_cnt_mp[4], g_cnt_mp[5]);
    if (H[H_MG_U9].mode == 2)
        rh_log("hook-note menu grids: updates 9 %ld 8 %ld 15 %ld 20 %ld 12 %ld; tints %ld %ld %ld %ld %ld %ld; resets %ld %ld %ld %ld %ld; cursors %ld %ld %ld %ld %ld\n",
               g_cnt_mg[0], g_cnt_mg[1], g_cnt_mg[2], g_cnt_mg[3], g_cnt_mg[4], g_cnt_mg[5], g_cnt_mg[6], g_cnt_mg[7], g_cnt_mg[8], g_cnt_mg[9], g_cnt_mg[10], g_cnt_mg[11], g_cnt_mg[12], g_cnt_mg[13],
               g_cnt_mg[14], g_cnt_mg[15], g_cnt_mg[16], g_cnt_mg[17], g_cnt_mg[18], g_cnt_mg[19], g_cnt_mg[20]);
    if (H[H_CH_STEP].mode == 2 || H[H_CH_FLASH].mode == 2 || H[H_CH_HIT].mode == 2)
        rh_log("hook-note channel steps %ld (moved %ld) flashes %ld hit tests %ld (inside %ld)\n", g_chs[0], g_chs[1], g_chs[2], g_chs[3], g_chs[4]);
    if (H[H_CH_BLINK].mode == 2) rh_log("hook-note shop resets: blink %ld result panel %ld icons %ld\n", g_shr[0], g_shr[1], g_shr[2]);
    if (H[H_BANNER_DRAW].mode == 2) rh_log("hook-note banner_draw fading-in %ld opaque %ld fading-out %ld alt %ld x-fitted %ld\n", g_ban[0], g_ban[1], g_ban[2], g_ban[3], g_ban[4]);
    if (H[H_LOCUS_DRAW].mode == 2) rh_log("hook-note locus_draw calls %ld no-frames %ld blended %ld dimmed %ld\n", g_loc[0], g_loc[1], g_loc[2], g_loc[4]);
    if (H[H_DIALOG_DRAW].mode == 2)
        rh_log("hook-note dialog_draw calls %ld frameless %ld icon %ld cue %ld choices %ld cursor %ld; cue (hooked) %ld\n", g_dlg[0], g_dlg[1],
               g_dlg[2], g_dlg[3], g_dlg[4], g_dlg[5], g_dlg[6]);
    if (H[H_RIPPLES_DRAW].mode == 2) rh_log("hook-note particles_draw calls %ld ripples %ld fading %ld oriented %ld\n", g_rip[0], g_rip[1], g_rip[2], g_rip[3]);
    if (H[H_GOXX_TRAIL].mode == 2 || H[H_GOXX_FLARE].mode == 2) rh_log("hook-note goxx trails %ld fading %ld flares %ld\n", g_gx[0], g_gx[1], g_gx[2]);
    if (H[H_ANI_GET].mode == 2) rh_log("hook-note ani_get calls %ld loads (gated) %ld\n", g_ag[0], g_ag[1]);
    if (H[H_ANI_LOAD].mode == 1) rh_log("hook-note ani_load loads %ld failed %ld 16-bit palettes %ld\n", g_ald[0], g_ald[1], g_ald[2]);
    if (H[H_ANITEX_CREATE].mode == 2 || H[H_ANITEX_UPLOAD].mode == 2)
        rh_log("hook-note anitex creates %ld (32-bit %ld) uploads %ld (32-bit %ld)\n", g_atx[0], g_atx[1], g_atx[2], g_atx[3]);
    if (H[H_IMG32_RLE].mode == 1 || H[H_IMG16_RLE].mode == 1) rh_log("hook-note img_rle pixels 32-bit %ld 16-bit %ld\n", g_rle[0], g_rle[1]);
    if (H[H_RD_ENUM].mode == 1) rh_log("hook-note rd_enum_devices adapters %ld devices %ld modes %ld\n", g_rde[0], g_rde[1], g_rde[2]);
    if (H[H_FRAME_PRE].mode == 2) rh_log("hook-note frame_pre calls %ld scene changes %ld continue/load %ld\n", g_fp[0], g_fp[1], g_fp[2]);
    if (H[H_GLOAD].mode == 2)
        rh_log("hook-note gload continue %ld load %ld timeattack_init %ld other %ld (player %ld); gates fade %ld/%ld map_load %ld "
               "tex_sweep %ld\n", g_gmc[0], g_gmc[1], g_gmc[2], g_gmc[3], g_gmc[4], g_gl_gates[0], g_gl_gates[1], g_gl_gates[2], g_gl_gates[3]);
    if (H[H_GCAMS_RESET].mode == 2 || H[H_GLOAD].mode == 2)
        rh_log("hook-note regions virtual resets (gated) camera %ld first %ld fog %ld entries %ld\n", g_rg_gates[0], g_rg_gates[1],
               g_rg_gates[2], g_rg_gates[3]);
    if (H[H_GCAMS_RESET].mode == 2 || H[H_GCAM_RESET].mode == 2)
        rh_log("hook-note regions replaced: camera resets %ld slots %ld firsts %ld fog resets %ld entry resets %ld; class resets camera %ld "
               "fog %ld entry %ld\n", g_rg[0], g_rg[1], g_rg[2], g_rg[3], g_rg[4], g_rgc[0], g_rgc[1], g_rgc[2]);
    if (H[H_GSTEP].mode == 2 || H[H_FADE_UPDATE].mode == 2)
        rh_log("hook-note gstep steps %ld fade updates %ld fade-dones %ld game updates %ld; gates game update %ld map change %ld\n", g_stp[0],
               g_stp[1], g_stp[2], g_stp[3], g_stg[0], g_stg[1]);
    if (H[H_RENDER_SETUP].mode == 2 || H[H_RIPPLES_UPDATE].mode == 2 || H[H_LIGHTS_UPLOAD].mode == 2)
        rh_log("hook-note u10 render setups %ld clears %ld ripple updates %ld light uploads %ld (point lights %ld)\n", g_u10[0], g_u10[1], g_u10[2], g_u10[3], g_u10[4]);
    if (H[H_PUMP].mode == 2)
        rh_log("hook-note pump_frame gates device reset %ld frame_pre %ld lag %ld input %ld pause %ld step %ld flush %ld sweep %ld credits %ld/%ld\n",
               g_pfg[0], g_pfg[1], g_pfg[2], g_pfg[3], g_pfg[4], g_pfg[5], g_pfg[6], g_pfg[7], g_pfg[8], g_pfg[9]);
    if (H[H_PS_AURAS].mode == 2)
        rh_log("hook-note ps_auras replaced %ld gates spawn %ld xform %ld\n", g_aug[2], g_aug[0], g_aug[1]);
    if (H[H_BGM_PLAY].mode == 2 || H[H_HUD_GAUGE_SET].mode)
        rh_log("hook-note bgm_play replaced %ld gates fade %ld start %ld; gauge sets %ld\n", g_bgg[2], g_bgg[0], g_bgg[1], g_bgg[3]);
    if (H[H_PAUSE].mode == 2)
        rh_log("hook-note pause_toggle replaced %ld gates new %ld open %ld\n", g_pzg[2], g_pzg[0], g_pzg[1]);
    if (H[H_SCRIPT_START].mode == 2)
        rh_log("hook-note script_start replaced %ld gates new %ld init %ld run %ld\n", g_ssg[3], g_ssg[0], g_ssg[1], g_ssg[2]);
    if (H[H_PS_UPDATE].mode == 2)
        rh_log("hook-note ps_update replaced dirty %ld gates popup %ld fx %ld xform %ld text %ld se %ld heal %ld 46c760 %ld\n",
               g_psg[7], g_psg[0], g_psg[1], g_psg[2], g_psg[3], g_psg[4], g_psg[5], g_psg[6]);
    if (H[H_MAP_LOAD].mode == 2)
        rh_log("hook-note map_load loads %ld gates demo new %ld start %ld title %ld fade %ld region %ld xx new %ld setup %ld place %ld "
               "4c03c0 %ld 4d5d90 %ld\n", g_mls[0], g_mlg[0], g_mlg[1], g_mlg[2], g_mlg[3], g_mlg[4],
               g_mlg[5], g_mlg[6], g_mlg[7], g_mlg[8], g_mlg[13]);
    if (H[H_FLASH_RESET].mode || H[H_RV_CLIP].mode || H[H_HUD_SET].mode || H[H_ITEM_CAP].mode)
        rh_log("hook-note ml flash resets %ld layouts %ld units %ld clip ranges %ld hud sets %ld directories %ld item caps %ld\n",
               g_mls[1], g_mls[2], g_mls[3], g_mls[4], g_mls[5], g_mls[6], g_mls[7]);
    if (H[H_ASHELL].mode == 2 || H[H_ASTATE1].mode == 2)
        rh_log("hook-note actor template %ld state1 %ld; gates dying %ld sub870 %ld cone %ld ai %ld 454f10 %ld 453b60 %ld idle %ld dying0 %ld "
               "alive0 %ld hit %ld (free) %ld land %ld dying1 %ld player1 %ld; hand-overs %ld; state0 %ld effect %ld light %ld state73 %ld\n", g_as[0], g_as[1], g_as[2], g_as[3], g_as[4],
               g_as[5], g_as[6], g_as[7], g_as[8], g_as[9], g_as[10], g_as[11], g_as[12], g_as[13], g_as[14], g_as[15], g_as[16], g_as[18], g_as[17], g_as[19], g_as[20]);
    if (H[H_AMOVE].mode == 2 || H[H_ADRAW].mode == 2)
        rh_log("hook-note actor steps move %ld push %ld draw %ld (direct %ld %ld %ld); motion gates hit-fall %ld hit-head %ld sweep %ld sweep-back %ld "
               "hit-floor %ld tri %ld mot-fall %ld fall-start %ld land1 %ld land2 %ld land2-run %ld land-start %ld; draw shadow %ld\n",
               g_ga[0], g_ga[1], g_ga[2], g_ga[16], g_ga[17], g_ga[18], g_ga[3], g_ga[4], g_ga[5], g_ga[6], g_ga[7], g_ga[8], g_ga[9], g_ga[10],
               g_ga[11], g_ga[12], g_ga[13], g_ga[14], g_ga[15]);
    if (H[H_HIT].mode == 2 || H[H_HIT_START].mode)
        rh_log("hook-note hit starts %ld; hit tests %ld (sub-tests hooked %ld %ld; via the test player %ld actor %ld object %ld); gates boost %ld hurt %ld act-hurt %ld "
               "damage %ld spot-boost %ld blood %ld cue %ld crit-fx %ld crit-se %ld crit-text %ld spark %ld se %ld number %ld particle %ld\n",
               g_hts[20], g_hts[0], g_hts[1], g_hts[2], g_hts[3], g_hts[4], g_hts[5], g_hts[6], g_hts[7], g_hts[8], g_hts[9], g_hts[10], g_hts[11], g_hts[12], g_hts[13],
               g_hts[14], g_hts[15], g_hts[16], g_hts[17], g_hts[18], g_hts[19]);
    if (H[H_AI_RESET].mode || H[H_AI_FACE].mode || H[H_AI_WALK].mode || H[H_CHAN_MOTION].mode || H[H_RANDOM_RANGE].mode)
        rh_log("hook-note ai reset %ld reset2 %ld stop %ld move-params %ld hover-params %ld init %ld face %ld hover %ld float %ld attack %ld aim %ld; "
               "chan_set %ld chan_motion %ld random_range %ld; sees %ld chase %ld step %ld; probe %ld walk %ld wander %ld idle %ld\n", g_ai[0], g_ai[1], g_ai[2], g_ai[3], g_ai[4], g_ai[5], g_ai[6], g_ai[7], g_ai[8], g_ai[9], g_ai[10], g_ai[11],
               g_ai[12], g_ai[13], g_ai[14], g_ai[15], g_ai[23], g_ai[16], g_ai[17], g_ai[18], g_ai[19]);
    if (H[H_EN4].mode)
        rh_log("hook-note enemy ai (e) e4 %ld e8 %ld e22 %ld e23 %ld e33 %ld e48 %ld e64 %ld e65 %ld e66 %ld e67 %ld\n", g_en[35], g_en[36], g_en[37], g_en[38], g_en[39], g_en[40], g_en[41], g_en[42], g_en[43], g_en[44]);
    if (H[H_EN61].mode)
        rh_log("hook-note enemy ai (h) e61 %ld gates %ld %ld %ld %ld %ld %ld %ld %ld %ld homing shots %ld\n", g_en61, g_ehg[0], g_ehg[1],
               g_ehg[2], g_ehg[3], g_ehg[4], g_ehg[5], g_ehg[6], g_ehg[7], g_ehg[8], g_eh_shots);
    if (H[H_EN59].mode)
        rh_log("hook-note enemy ai (f) e59 %ld e68 %ld e69 %ld e70 %ld e18 %ld e28 %ld e29 %ld e38 %ld e45 %ld e49 %ld e27 %ld e20 %ld e41 %ld e37 %ld e47 %ld e46 %ld\n", g_en[45], g_en[46], g_en[47], g_en[48], g_en[49], g_en[50], g_en[51], g_en[52], g_en[53], g_en[54], g_en[55], g_en[56], g_en[57], g_en[58], g_en[59], g_en[60]);
    if (H[H_GS_PLAY].mode)
        rh_log("hook-note sound play %ld at %ld load %ld queue %ld at %ld slot %ld restore %ld bank-load %ld bank-create %ld voice %ld/%ld eax %ld "
               "wave load %ld free %ld upload %ld\n", g_gsd[0], g_gsd[1], g_gsd[2], g_gsd[3], g_gsd[4], g_gsd[5], g_gsd[6], g_gsd[7], g_gsd[8],
               g_gsd[9], g_gsd[10], g_gsd[11], g_gsd[12], g_gsd[13], g_gsd[14]);
    if (H[H_HURT_PLAYER].mode)
        rh_log("hook-note damage roll %ld player %ld ally %ld; hurt player %ld actor %ld; boost %ld number %ld cue %ld particle %ld exp %ld hp %ld/%ld "
               "hit-stop %ld (hooked)\n", g_dmgh[0], g_dmgh[1], g_dmgh[2], g_dmgh[3], g_dmgh[4], g_dmgh[5], g_dmgh[6], g_dmgh[7], g_dmgh[8],
               g_dmgh[9], g_dmgh[10], g_dmgh[11], g_dmgh[12]);
    if (H[H_ASHELL].mode == 2 || H[H_VIEW_SEES].mode || H[H_VIEW_CONE].mode)
        rh_log("hook-note view cone sees %ld cone %ld (hooked)\n", g_vc[2], g_vc[3]);
    if (H[H_ASHELL].mode == 2 || H[H_PLAYER_DIE].mode || H[H_PLAYER_LIVE].mode)
        rh_log("hook-note player die %ld live %ld live1 %ld die1 %ld (hooked); gates game-over %ld stats %ld mot %ld %ld state %ld; die1 fx %ld %ld "
               "blood %ld\n", g_plc[0], g_plc[1], g_plc[2], g_plc[11], g_plc[3], g_plc[4], g_plc[5], g_plc[6], g_plc[7], g_plc[8], g_plc[9], g_plc[10]);
    if (H[H_XN_NEW].mode)
        rh_log("hook-note goxx new %ld; set-ups drift %ld item %ld trail %ld floor %ld puff %ld blow %ld; makers dust %ld sparkle %ld bounce %ld "
               "splash %ld blood %ld drip %ld print %ld items %ld pickups %ld/%ld puffs %ld projectile %ld; gates proj %ld query %ld floor %ld %ld %ld\n",
               g_xnh[0], g_xnh[5], g_xnh[6], g_xnh[7], g_xnh[8], g_xnh[9], g_xnh[21], g_xnh[10], g_xnh[11], g_xnh[12], g_xnh[13], g_xnh[14],
               g_xnh[15], g_xnh[16], g_xnh[17], g_xnh[18], g_xnh[19], g_xnh[20], g_xnh[22], g_xn[0], g_xn[1], g_xn[2], g_xn[3], g_xn[4]);
    note_gshadow();
    note_gxxnew();
    note_gparticle();
    note_glocus();
    note_gxx3();
    note_gxx17();
    note_gscra();
    if (H[H_PLI_ITEM].mode || H[H_ASHELL].mode == 2)
        rh_log("hook-note status add %ld cure %ld revive %ld item %ld retry %ld title %ld banner %ld; dialog new %ld setup %ld add %ld layout %ld "
               "input %ld; text init %ld popup new %ld set %ld flash-out %ld (hooked)\n", g_plih[0], g_plih[1], g_plih[2], g_plih[3], g_plih[4],
               g_plih[5], g_plih[6], g_plih[7], g_plih[8], g_plih[9], g_plih[10], g_plih[11], g_plih[12], g_plih[13], g_plih[14], g_plih[15]);
    if (H[H_PLS_STATE].mode || H[H_ASHELL].mode == 2)
        rh_log("hook-note player state %ld attack %ld status %ld skin %ld aso %ld env %ld sword %ld combo %ld follow %ld (hooked); gates: item %ld "
               "status-add %ld %ld revive %ld env-set %ld aso-load %ld; port calls skin %ld status %ld talk %ld attack %ld %ld\n", g_plsh[0], g_plsh[1],
               g_plsh[2], g_plsh[3], g_plsh[4], g_plsh[5], g_plsh[6], g_plsh[7], g_plsh[8], g_pls[7], g_pls[14], g_pls[15], g_pls[20], g_pls[25],
               g_pls[27], g_pls[1], g_pls[2], g_pls[4], g_pls[5], g_pls[6]);
    if (H[H_FX_SPAWN].mode)
        rh_log("hook-note fx_spawn %ld (hooked); gates %ld %ld %ld %ld %ld %ld; children %ld %ld\n", g_fxsp[0], g_fxn[0], g_fxn[1], g_fxn[2], g_fxn[3],
               g_fxn[4], g_fxn[5], g_fxn[6], g_fxn[7]);
    if (H[H_AI_PRESTEP].mode)
        rh_log("hook-note ai prestep %ld event %ld hit %ld die %ld fell %ld (hooked)\n", g_gst[0], g_gst[1], g_gst[2], g_gst[3], g_gst[4]);
    if (H[H_EN50].mode || H[H_EN5].mode)
        rh_log("hook-note enemy ai (b) e3 %ld e7 %ld e9 %ld e10 %ld e21 %ld e26 %ld e30 %ld e35 %ld e42 %ld e12 %ld e13 %ld e19 %ld e24 %ld e25 %ld e40 %ld e62 %ld e63 %ld e71 %ld e72 %ld; stats %ld (gates pow %ld), take-off %ld children %ld deg %ld place %ld attach %ld\n", g_en[16], g_en[17], g_en[18], g_en[19], g_en[20], g_en[21], g_en[22], g_en[23], g_en[24], g_en[25], g_en[26], g_en[27], g_en[28], g_en[29], g_en[30], g_en[31], g_en[32], g_en[33], g_en[34],
               g_ec[12] + g_ec[6] + g_ec[7] + g_ec[8], g_ec[0] + g_ec[1] + g_ec[2] + g_ec[3] + g_ec[4] + g_ec[5], g_ec[9], g_ec[10], g_ec[11], g_ec[17], g_ec[18]);
    if (H[H_EN50].mode || H[H_EN5].mode)
        rh_log("hook-note enemy ai e5 %ld e11 %ld e50 %ld e51 %ld e52 %ld e55 %ld e60 %ld e14 %ld e15 %ld e16 %ld e17 %ld e31 %ld e32 %ld e36 %ld e39 %ld e44 %ld\n", g_en[0], g_en[1], g_en[2], g_en[3], g_en[4], g_en[5], g_en[6], g_en[7], g_en[8], g_en[9], g_en[10], g_en[11], g_en[12], g_en[13], g_en[14], g_en[15]);
    if (H[H_MOT_STEP].mode || H[H_MOT_FRAMES].mode || H[H_MOT_ENTRY].mode)
        rh_log("hook-note aniscript step %ld start %ld fx-a %ld fx-b %ld se %ld act-se %ld (hooked); via the port fx-a %ld fx-b %ld se %ld step %ld; "
               "gates create %ld locus %ld effect %ld footstep %ld spawn %ld fx-a %ld fx-b %ld se %ld se-at %ld; frames %ld entry %ld shift %ld flag %ld "
               "clear %ld blend %ld take-off %ld dust %ld attack %ld push %ld cmp %ld equipped %ld\n", g_mo[0], g_mo[1], g_mo[2], g_mo[3], g_mo[4],
               g_mo[5], g_mo[6], g_mo[7], g_mo[8], g_mo[9], g_mo[10], g_mo[11], g_mo[12], g_mo[13], g_mo[14], g_mo[15], g_mo[16], g_mo[17], g_mo[18],
               g_mo[19], g_mo[20], g_mo[21], g_mo[22], g_mo[23], g_mo[24], g_mo[25], g_mo[26], g_mo[27], g_mo[28], g_mo[29], g_mo[30]);
    if (H[H_ACT_MOTION].mode || H[H_ACT_WANDER].mode || H[H_ANG_TOWARD].mode)
        rh_log("hook-note motion %ld idle %ld ai-move %ld (via the port %ld %ld); gates frames %ld rise %ld land %ld run %ld; wander %ld hover %ld "
               "near %ld toward %ld rot %ld\n", g_am2[0], g_am2[1], g_am2[2], g_am2[3], g_am2[4], g_am2[5], g_am2[6], g_am2[7], g_am2[8], g_am2[9],
               g_am2[10], g_am2[11], g_am2[12], g_am2[13]);
    if (H[H_SWEEP_MESHES].mode || H[H_SEG_UD].mode)
        rh_log("hook-note sweep %ld; to-local %ld to-world %ld set %ld mesh %ld cnode %ld box-r %ld slide %ld contacts %ld tri-scale %ld skip %ld "
               "hits %ld seg-unit %ld seg-ud %ld plane-dist %ld plane-proj %ld seg-plane-ray %ld seg-plane-dist %ld seg-plane-proj %ld seg-init %ld "
               "seg-sphere %ld line-near %ld seg-near %ld tri-edge %ld seg-within %ld tri-sphere %ld\n", g_sws[0], g_sws[1], g_sws[2], g_sws[3],
               g_sws[4], g_sws[5], g_sws[6], g_sws[7], g_sws[8], g_sws[9], g_sws[10], g_sws[11], g_sws[12], g_sws[13], g_sws[14], g_sws[15],
               g_sws[16], g_sws[17], g_sws[18], g_sws[19], g_sws[20], g_sws[21], g_sws[22], g_sws[23], g_sws[24], g_sws[25]);
    if (H[H_RAY_CAST_A].mode || H[H_RAY_CAST_C].mode || H[H_CPAIRS_RAY].mode || H[H_CBOX_SEG].mode)
        rh_log("hook-note casts a %ld c %ld; to-local %ld set %ld hit-to-world %ld tri-finish %ld plane-set %ld tri-center %ld mesh-a %ld mesh-c %ld "
               "cnode %ld push %ld grow %ld box-ends %ld box-seg %ld pairs %ld plane-ray %ld tri-point %ld\n", g_gcs[0], g_gcs[1], g_gcs[2], g_gcs[3],
               g_gcs[4], g_gcs[5], g_gcs[6], g_gcs[7], g_gcs[8], g_gcs[9], g_gcs[10], g_gcs[11], g_gcs[12], g_gcs[13], g_gcs[14], g_gcs[15], g_gcs[16],
               g_gcs[17]);
    if (H[H_ANG_WRAP].mode == 1 || H[H_ANG_DELTA].mode == 1 || H[H_ANG_TURN].mode == 1 || H[H_ANG_NORM].mode == 1)
        rh_log("hook-note ang_wrap %ld ang_delta %ld ang_turn %ld ang_norm %ld\n", g_angs[0], g_angs[1], g_angs[2], g_angs[3]);
    if (H[H_ATICK].mode == 2)
        rh_log("hook-note act_tick direct %ld hooked %ld; gates water %ld splash %ld map %ld splash-se %ld bubble %ld wade %ld wade-xform %ld "
               "ripple-ofs %ld ripple %ld wake %ld step %ld print %ld dust %ld\n", g_at[0], g_at[1], g_at[2], g_at[3], g_at[4], g_at[5], g_at[6],
               g_at[7], g_at[8], g_at[9], g_at[10], g_at[11], g_at[12], g_at[13], g_at[14]);
    if (H[H_RAY_INIT].mode == 1 || H[H_COLL_TEST].mode == 1)
        rh_log("hook-note actor helpers compared ray %ld sweep %ld coll %ld (hits %ld) contact %ld quad %ld face %ld unscale %ld\n", g_gas[0], g_gas[1],
               g_gas[2], g_gas[3], g_gas[4], g_gas[5], g_gas[6], g_gas[7]);
    if (H[H_XX_DRIFT].mode == 2 || H[H_XX_LIGHT].mode == 2)
        rh_log("hook-note xx updates drift %ld floor %ld (hitting %ld) banner %ld spin %ld attack %ld puff %ld light %ld; gates spin-hit %ld "
               "attack-start %ld attack-hit %ld\n", g_xxu[0], g_xxu[1], g_xxu[10], g_xxu[2], g_xxu[3], g_xxu[4], g_xxu[5], g_xxu[6], g_xxu[7],
               g_xxu[8], g_xxu[9]);
    if (H[H_XX_TRAIL].mode == 2)
        rh_log("hook-note xx trail %ld flare %ld pic %ld climb %ld; gates trail-hit %ld flare-hit %ld\n", g_xx3[0], g_xx3[1], g_xx3[2], g_xx3[3],
               g_xx3[4], g_xx3[5]);
    if (H[H_XX_SPRING].mode == 2)
        rh_log("hook-note xx spring updates %ld; gates enter %ld fx %ld 44e990 %ld heal %ld 46c760 %ld stats %ld se %ld fx %ld fix %ld\n", g_xx18[0],
               g_xx18[1], g_xx18[2], g_xx18[3], g_xx18[4], g_xx18[5], g_xx18[6], g_xx18[7], g_xx18[8], g_xx18[9]);
    if (H[H_RV_DEPTH].mode == 1 || H[H_RS_LIGHT_SET].mode == 1)
        rh_log("hook-note rv_depth_in in %ld out %ld; rs_light_set %ld\n", g_xxs[0], g_xxs[1], g_xxs[2]);
    if (H[H_WNDZZZ_UPDATE].mode == 2 || H[H_TA_START].mode == 2)
        rh_log("hook-note time attack: menu updates %ld gates demo-map %ld begin %ld; stage advances %ld gates record %ld run-record %ld "
               "map-find %ld map-go %ld saves %ld\n", g_tzu[0], g_tzu[1], g_tzu[2], g_tzu[3], g_tzu[4], g_tzu[5], g_tzu[6], g_tzu[7], g_tz_saves);
    if (H[H_TITLE_EXTRA].mode == 2 || H[H_WNDZZZ_DRAW].mode == 2)
        rh_log("hook-note time attack draws: overlays %ld (with GoWndZzz's window %ld), cursor bars %ld\n", g_txd[0], g_txd[1], g_txd[2]);
    if (H[H_WNDZZZ_NEW].mode == 2 || H[H_WNDZZZ_OPEN].mode == 2 || H[H_WNDZZZ_DEL].mode == 2)
        rh_log("hook-note GoWndZzz: constructed %ld opened %ld deleted %ld\n", g_tzc[0], g_tzc[1], g_tzc[2]);
    if (H[H_TITLE_PICK].mode == 2) rh_log("hook-note title mode picker: %ld (layout gates %ld)\n", g_tpk[0], g_tpk[1]);
    if (H[H_TA_REC_STAGE].mode == 2 || H[H_TA_REC_RUN].mode == 2)
        rh_log("hook-note time attack records: stage %ld run %ld\n", g_trec[0], g_trec[1]);
    if (H[H_DIALOG_UPDATE].mode == 2)
        rh_log("hook-note dialog updates %ld gates ok %ld cancel %ld tick %ld pick %ld pick-cancel %ld\n", g_dlu[5], g_dlu[0], g_dlu[1], g_dlu[2], g_dlu[3], g_dlu[4]);
    if (H[H_EMOTION_UPDATE].mode == 2 || H[H_WNDTEXT_UPDATE].mode == 2)
        rh_log("hook-note emotion updates %ld; text-window updates %ld sounds hide %ld show %ld tick %ld\n", g_emo, g_wtg[3], g_wtg[0], g_wtg[1], g_wtg[2]);
    if (H[H_ACTOR_UPDATE].mode == 2 || H[H_XX_UPDATE].mode == 2) {
        char b[1024]; int n = 0;
        for (int i = 0; i < 80; i++) if (g_actor_by[i] && n < 1000) n += snprintf(b + n, sizeof b - (size_t)n, " %d:%ld", i, g_actor_by[i]);
        rh_log("hook-note actor states by index%s\n", n ? b : " none");
        n = 0;
        for (int i = 0; i < 33; i++) if (g_xx_by[i] && n < 1000) n += snprintf(b + n, sizeof b - (size_t)n, " %d:%ld", i, g_xx_by[i]);
        rh_log("hook-note xx subs by index%s\n", n ? b : " none");
    }
    if (H[H_SCRIPT_UPDATE].mode == 2 || H[H_ACTOR_UPDATE].mode == 2)
        rh_log("hook-note dispatchers script %ld demo %ld actor %ld xx %ld; gates run %ld demo %ld actor %ld xx %ld\n",
               g_dsg[4], g_dsg[5], g_dsg[6], g_dsg[7], g_dsg[0], g_dsg[1], g_dsg[2], g_dsg[3]);
    if (H[H_PARTICLE_UPDATE].mode == 2)
        rh_log("hook-note particle_update replaced %ld gates step %ld 48fe50 (port) %ld hit %ld\n", g_ptg[3], g_ptg[0], g_ptg[1], g_ptg[2]);
    if (H[H_AIM_TURN].mode == 2 || H[H_CH_TARGET].mode == 2)
        rh_log("hook-note aim turn %ld throw (reached) %ld atan2 %ld; channel target %ld offset %ld retarget %ld\n", g_aim[0], g_aim[1], g_aim[2],
               g_aim[3], g_aim[4], g_aim[5]);
    if (H[H_MESH_UPDATE].mode == 2)
        rh_log("hook-note mesh_update replaced %ld via the port anim %ld pose %ld draw %ld\n", g_msg[3], g_msg[0], g_msg[1], g_msg[2]);
    if (H[H_MAIN2_UPDATE].mode == 2 || H[H_SHOP2_UPDATE].mode == 2)
        rh_log("hook-note window updates main2 %ld shop2 %ld gates main2 step %ld shop2 step %ld\n", g_wng[2], g_wng[3], g_wng[0], g_wng[1]);
    if (H[H_CURSOR_UPDATE].mode || H[H_CURSOR_PLACE].mode || H[H_ADD_CLAMP01].mode)
        rh_log("hook-note cursor updates %ld draws %ld; compared placements %ld clamps %ld stick writes %ld\n",
               g_cur[0], g_cur[1], g_cur[2], g_cur[3], g_cur[4]);
    if (H[H_INPUT_POLL].mode == 2 || H[H_STICK_ANGLE].mode)
        rh_log("hook-note input polls replaced %ld; stick angles compared %ld\n", g_inp[0], g_inp[1]);
    if (H[H_HUD_UPDATE].mode || H[H_HUD_COLOR].mode)
        rh_log("hook-note hud_update calls %ld main %ld ring turned %ld wrapped %ld trail down %ld up %ld reached %ld; hud_color %ld\n",
               g_hudu[0], g_hudu[1], g_hudu[2], g_hudu[3], g_hudu[4], g_hudu[5], g_hudu[6], g_hudc);
    if (H[H_GAME_UPDATE].mode == 2)
        rh_log("hook-note game_update gates ta %ld virtual updates %ld\n",
               g_gug[0], g_gug[8]);
    if (H[H_GENV_UPDATE].mode == 2 || H[H_GENTRIES_UPDATE].mode == 2)
        rh_log("hook-note genv frames %ld entries updates %ld fog blends %ld exits %ld; exit gates script new %ld init %ld start %ld\n",
               g_env[0], g_env[1], g_env[2], g_env[3], g_xg[0], g_xg[1], g_xg[2]);
    if (H[H_GCAMS_UPDATE].mode == 2) rh_log("hook-note gcams_update calls %ld listener (the port) %ld\n", g_camu, g_lst);
    if (H[H_GCAMS_UPDATE].mode == 1) rh_log("hook-note gcams_update shadows with the listener %ld, its globals = retail %ld\n", g_cam_lst[0], g_cam_lst[1]);
    if (H[H_FOG_SLOT].mode == 2 || H[H_FOG_PUT].mode == 2) rh_log("hook-note fog slots %ld puts %ld\n", g_fog[0], g_fog[1]);
    if (H[H_FPU_SETUP].mode == 1)
        rh_log("hook-note fpu_setup changed the x87 word %u times; the first: cw %04x mxcsr %08x -> cw %04x mxcsr %08x\n", g_fpu[0],
               g_fpu[1], g_fpu[2], g_fpu[3], g_fpu[4]);
    if (H[H_RV_BUILD].mode == 2 || H[H_RV_FOLLOW].mode == 2) rh_log("hook-note rv_build calls %ld rv_follow calls %ld\n", g_rvb, g_rvf);
    if (H[H_ANI_FREE].mode == 2) rh_log("hook-note ani_free calls %ld of loaded archives %ld\n", g_af[0], g_af[1]);
    if (H[H_POOL_FREE].mode == 2) rh_log("hook-note pool frees %ld allocs %ld (full %ld)\n", g_pl[0], g_pl[1], g_pl[2]);
    if (H[H_ACTOR_KILL].mode == 2) rh_log("hook-note actor_kill calls %ld of live actors %ld\n", g_ak[0], g_ak[1]);
    if (H[H_MO_OBJECT].mode || H[H_ANIM_STEP].mode || H[H_ANIM_CPOSE].mode || H[H_LISTENER].mode || H[H_MOT_STEP].mode == 2)
        rh_log("hook-note motobj object %ld locus %ld effect %ld shot %ld locus-new %ld locus-setup %ld; anim set %ld snap %ld step %ld "
               "pose %ld copy %ld points %ld out %ld; mesh draw %ld; listener %ld (hooked calls); gates sub11 %ld sub12 %ld; via the "
               "port fx-orbit %ld fx-held %ld shot %ld\n", g_mobh[0], g_mobh[1], g_mobh[2], g_mobh[3], g_mobh[4], g_mobh[5], g_mobh[6],
               g_mobh[7], g_mobh[8], g_mobh[9], g_mobh[10], g_mobh[11], g_mobh[12], g_mobh[13], g_mobh[14], g_mob[0], g_mob[1], g_mob[2],
               g_mob[3], g_mob[4]);
    if (H[H_OBJS_SWEEP].mode == 2 || H[H_OBJS_RESET].mode == 2)
        rh_log("hook-note objs sweeps %ld resets %ld; virtual deletes (gated) sweep %ld reset %ld\n", g_os[0], g_os[1], g_od[0], g_od[1]);
    if (H[H_RD_INIT].mode == 2) rh_log("hook-note rd_init calls %ld behavior %08lx\n", g_rdi[0], (unsigned long)g_rdi[1]);
    if (H[H_WNDTEXT_DRAW].mode == 2)
        rh_log("hook-note wndtext_draw calls %ld faces %ld beside %ld face changes %ld uploads %ld texts %ld cues %ld\n", g_wt[0], g_wt[1], g_wt[2],
               g_wt[3], g_wt[4], g_wt[5], g_wt[6]);
    if (H[H_POPUP_DRAW].mode == 2) rh_log("hook-note popup_draw calls %ld pairs: sine %ld flat %ld cosine %ld\n", g_pop[0], g_pop[1], g_pop[2], g_pop[3]);
    if (H[H_FX_PARTICLE].mode == 2)
        rh_log("hook-note fx_particle_draw phases %ld %ld %ld yawed %ld additive %ld\n", g_fxp[0], g_fxp[1], g_fxp[2], g_fxp[3], g_fxp[4]);
    if (H[H_HUD_TASK].mode == 2) rh_log("hook-note hud_task calls %ld gauge %ld quads %ld bar %ld ring %ld\n", g_ht[0], g_ht[1], g_ht[2], g_ht[3], g_ht[4]);
    if (H[H_HUD_QUADS].mode == 2)
        rh_log("hook-note hud_quads shown %ld trail %ld ring-quads %ld sword-icon %ld lifted %ld catastrophe %ld\n", g_hq[0], g_hq[1], g_hq[2], g_hq[3], g_hq[4], g_hq[5]);
    if (H[H_SH_DRAW].mode == 2) rh_log("hook-note sh_draw item-shop %ld catastrophe %ld upgrade %ld\n", g_shd[0], g_shd[1], g_shd[2]);
    if (H[H_SH_LIST].mode == 2) rh_log("hook-note sh_list calls %ld rows %ld sold-out %ld\n", g_shl[0], g_shl[1], g_shl[2]);
    if (H[H_SH_QTY].mode == 2) rh_log("hook-note sh_qty shown %ld box %ld\n", g_shq[0], g_shq[1]);
    if (H[H_RT_MEASURE].mode == 2) rh_log("hook-note rt_measure scaled %ld, glyphs counted %ld\n", g_meas[0], g_meas[1]);
    if (H[H_RT_GLYPH].mode == 2)
        rh_log("hook-note rt_glyph hits %ld misses-cached %ld too-big %ld failed %ld\n", g_gl[0], g_gl[1], g_gl[2], g_gl[3]);
    if (H[H_RT_TAG].mode)
        rh_log("hook-note rt_tag by code -1..13: %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld %ld\n", g_tag[0], g_tag[1], g_tag[2],
               g_tag[3], g_tag[4], g_tag[5], g_tag[6], g_tag[7], g_tag[8], g_tag[9], g_tag[10], g_tag[11], g_tag[12], g_tag[13], g_tag[14]);
    if (H[H_CRT_QSORT].mode == 1) rh_log("hook-note crt_qsort compared calls with equal keys %ld (tied neighbours %ld; last: return %08x, %u elements)\n", g_qs_ties[0], g_qs_ties[1], g_qs_tie_ret, g_qs_tie_n);
    if (H[H_STR_PARSE].mode)
        rh_log("hook-note str_parse_ints returns -1 %ld, 0 %ld, 1 %ld, 2+ %ld\n", g_parse[0], g_parse[1], g_parse[2], g_parse[3]);
    if (H[H_RS_MAT_SHADER].mode == 2)
        rh_log("hook-note rs_material_shader paths _sN %ld cover %ld _lN %ld additive %ld; lights 0-4: %ld %ld %ld %ld %ld\n",
               g_mat_path[0], g_mat_path[1], g_mat_path[2], g_mat_path[3], g_mat_lights[0], g_mat_lights[1], g_mat_lights[2],
               g_mat_lights[3], g_mat_lights[4]);
}

/* rh_snap.c: hook frames in flight at a boundary (the port's pump is mid-call when it Presents under hybrid) */
void rh_hooks_snapreg(void)
{
    rh_snap_register("hook_frames", g_hf, sizeof g_hf); rh_snap_register("hook_depth", &g_hd, sizeof g_hd);
    rh_snap_register("hook_top", (void *)&g_hook_top, sizeof g_hook_top);
}
