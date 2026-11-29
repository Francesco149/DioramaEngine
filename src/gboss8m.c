/* gboss8m.c — GoBoss8 (the Ark): the parts' pose step 0x488b30 and the contexts' material colour step 0x4e3d60. See
 * gboss8m.h. x87: each retail `fstp dword` forced (xf32); values kept on the x87 stack long double; sums and products in
 * retail's order; every compare as retail tests it (`test ah, 44h; jnp` = skip only when equal: NaN enters; `fcom 1; test ah,
 * 5; jp` = clamp only when v > 1; `fldz; fcom; test ah, 41h; jnz` = zero only when v < 0). The qword constants are
 * (double)(float) values (their .rdata VA beside); the zero retail carries on the x87 stack through the part loop (`fldz`
 * at the switch's default, kept by every case) is a plain 0. D3DX is d3dx9_43's (imported); 0x420050 is mat_rot_y, 0x41fad0
 * mat_aim, 0x4e8850 anim_step, the inlined normalize = vec3_normalize (0x4039a0's body, the table root), all ported
 * without gates. The /GS cookie and the SEH frame are not ported. */
#include "gboss8m.h"
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "gmath.h"
#include "gxx17.h"
#include "gxxnew.h"
#include "pacer.h"
#include "ranimstep.h"
#include "rgoxx.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define F(o, off) (*(float *)(void *)((uint8_t *)(o) + (off)))
#define I(o, off) (*(int32_t *)(void *)((uint8_t *)(o) + (off)))
#define P(o, off) (*(uint8_t **)(void *)((uint8_t *)(o) + (off)))

#define C1E4 0x1.a36e2ep-14  /* qword 0x531190: (double)0.0001f */
#define C001 0x1.47ae14p-7   /* qword 0x531588: (double)0.01f */
#define C0025 0x1.47ae14p-9  /* qword 0x533240: (double)0.0025f */
#define C005 0x1.99999ap-5   /* qword 0x52fea0: (double)0.05f */
#define C025 0x1.99999ap-6   /* qword 0x52fd50: (double)0.025f */
#define C4 4.0               /* qword 0x52e8e8 */
#define PI2_D 0x1.921fb6p+0  /* qword 0x52c0a8: (double)(float)(π / 2) */
#define C075 0x1.333334p-4   /* qword 0x530f78: (double)0.075f */
#define DEG_D 0x1.1df46ap-6  /* qword 0x52c010: (double)(float)(π / 180) */
#define C20 20.0             /* qword 0x52fbd8 */
#define C002 0x1.47ae14p-6   /* qword 0x52ff80: (double)0.02f */
#define PI_D 0x1.921fb6p+1   /* qword 0x5311f8: (double)(float)π */
#define C75 7.5              /* qword 0x5312e0 */
#define C23 0x1.266666p+1    /* qword 0x533218: (double)2.3f */
#define C2 2.0               /* qword 0x52e900 */
#define C05 0.5              /* qword 0x52dab8 */
#define C165 0x1.a66666p+0   /* qword 0x533230: (double)1.65f */

/* .rdata 0x532C68: the parts' target speeds, [4p + the speed set +0x2904] (× +0x2900) for p 1..6 */
RETAIL_STATIC(0x532c68, const float, s_spd, [28]) = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.005f, 0.006f, 0.01f, 0.0f, 0.005f, 0.006f, 0.01f, 0.0f, 0.005f, 0.006f, 0.01f, 0.0f,
    0.002f, 0.004f, 0.006f, 0.0f, 0.002f, 0.004f, 0.007f, 0.0f, 0.006f, 0.008f, 0.013f, 0.0f };
/* .rdata 0x532BF0: each ring's hit-volume angles (degrees), −1 ends a ring */
RETAIL_STATIC(0x532bf0, const float, s_ang, [24]) = {
    0.0f, 15.0f, 75.0f, 120.0f, 135.0f, 165.0f, 225.0f, 240.0f, 285.0f, 345.0f, -1.0f,
    0.0f, 30.0f, 120.0f, 195.0f, 240.0f, 255.0f, 300.0f, -1.0f, 0.0f, 90.0f, 180.0f, 270.0f, -1.0f };
/* .rdata 0x532C58: the rings' radii */
RETAIL_STATIC(0x532c58, const float, s_rad, [3]) = { 12.2f, 10.8f, 7.9f };
/* .data 0x5680B0: the stones' / scenery's homes (p − 11), from 0x5681B8 the pillars' starts (p − 7) */
RETAIL_STATIC(0x5680b0, const float, s_home, [78]) = {
    45.0f, 22.5f, -7.0f, 47.0f, 13.5f, 9.0f, -31.0f, 4.5f, -37.0f, -31.0f, -4.5f, -27.0f, 9.0f, -9.0f, 45.0f, 31.0f,
    -13.5f, -27.0f, 45.0f, -13.5f, -9.0f, 33.0f, -18.0f, 37.0f, 41.0f, -18.0f, 3.0f, -9.0f, -18.0f, 45.0f, -45.0f, -22.5f,
    9.0f, -33.0f, -27.0f, 27.0f, 33.0f, -27.0f, 29.0f, -45.0f, -31.5f, -9.0f, 43.0f, -31.5f, -3.0f, 13.0f, -45.0f, 45.0f,
    -3.0f, -49.5f, 41.0f, -45.0f, -58.5f, 9.0f, 3.0f, -63.0f, 41.0f, -41.0f, -63.0f, -3.0f, -27.0f, -63.0f, -33.0f, 37.0f,
    -72.0f, -33.0f, 10.0f, 40.0f, 0.0f, -10.0f, 40.0f, 0.0f, 0.0f, 40.0f, 10.0f, 0.0f, 40.0f, -10.0f };
static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */

static float s_ring_mats[23 * 16], s_orb_mats[3 * 16], s_beam_mat[16], s_axis_beam[3], s_axis_ring[3];
static uint32_t s_guard;
static int32_t s_orb_on[3], s_beam_on;
bs8m_refs g_bs8m = { s_ring_mats, s_orb_mats, s_beam_mat, s_axis_beam, s_axis_ring, &s_guard, s_orb_on, &s_beam_on };

static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */

/* FUN_004e3d60 (thiscall, retn 4): each material with flags bit 1 (the materials pointer tested first, the count unsigned
 * and nonzero): its first two c2 channels val += rate × dt (into val and c2), plus sin(phase += dt × freq) × amp when amp is
 * not 0 (NaN too) — anim_step's material pass on two channels (sin: 0x4e2f20, fld / fsin of the float) */
void boss8m_mat_step(rmesh_ctx *c, float dt_)
{
    if (!c->materials || !c->nmat) return;
    uint32_t n = c->nmat;
    for (uint32_t k = 0; n; k++, n--) {
        rmaterial *m = &c->materials[k];
        if (!(*(const uint8_t *)&m->flags & 2)) continue;
        for (int j = 0; j < 2; j++) {
            const float v = xf32((long double)m->c2_anim[j].rate * dt_ + m->c2_wave[j].val);
            m->c2_wave[j].val = v;
            m->c2[j] = v;
            if (0.0f != m->c2_anim[j].amp) {
                const float ph = xf32((long double)dt_ * m->c2_anim[j].freq + m->c2_wave[j].phase);
                m->c2_wave[j].phase = ph;
                m->c2[j] = xf32(x87_fsin(ph) * m->c2_anim[j].amp + m->c2[j]);
            }
        }
    }
}

/* the hit glow up (0.025 × dt, ≤ 1) and +0x2B28 down (0.01 × dt, ≥ 0) of part p */
static void glow(uint8_t *o, uint32_t p)
{
    const float g = xf32((long double)dt() * C025 + F(o, 0x2bec + 4 * p));
    F(o, 0x2bec + 4 * p) = g;
    if (g > 1.0f) F(o, 0x2bec + 4 * p) = 1.0f;
    const float d = xf32((long double)F(o, 0x2b28 + 4 * p) - (long double)dt() * C001);
    F(o, 0x2b28 + 4 * p) = d;
    if (d < 0.0f) F(o, 0x2b28 + 4 * p) = 0.0f;
}
/* yaw[p] += speed[p] × dt (fstp dword, the value kept) */
static long double spin(uint8_t *o, uint32_t p)
{
    const float y = xf32((long double)F(o, 0x2a18 + 4 * p) * dt() + F(o, 0x2908 + 4 * p));
    F(o, 0x2908 + 4 * p) = y;
    return y;
}
static D3DXMATRIX *M(uint8_t *o) { return (D3DXMATRIX *)(void *)(o + 0x20); }
static void hold(uint8_t *o, uint32_t p) { memcpy(o + 0x20, o + 0x160 + 64 * p, 64); }   /* rep movsd */
static void pos_from(uint8_t *o, const float *v) { memcpy(o + 0x50, v, 12); }          /* dword moves */
/* pos = a + (b − a) × s, per component (a, b floats; s the sine stored as a float) */
static void slide(uint8_t *o, const uint8_t *a, const uint8_t *b, float s)
{
    for (int k = 0; k < 3; k++) {
        const float fa = F(a, 4 * k), fb = F(b, 4 * k);
        F(o, 0x50 + 4 * k) = xf32((long double)fa + ((long double)fb - fa) * s);
    }
}
/* pos += (speed × dt) × dir */
static void drift(uint8_t *o, float spd, const uint8_t *dir)
{
    for (int k = 0; k < 3; k++) {
        const float s = xf32((long double)spd * dt());
        F(o, 0x50 + 4 * k) = xf32((long double)s * F(dir, 4 * k) + F(o, 0x50 + 4 * k));
    }
}
/* t += rate × dt (each a float), clamped to π/2 (flt 0x531608), then its sine as a float */
static float ease_t(uint8_t *o, uint32_t t_off, uint32_t r_off)
{
    const float k = xf32((long double)F(o, r_off) * dt());
    const float t = xf32((long double)k + F(o, t_off));
    F(o, t_off) = t;
    if (t > PI2_D) F(o, t_off) = 0x1.921fb6p+0f;
    return xf32(x87_fsin(F(o, t_off)));
}
static void ypr(D3DXMATRIX *m, float yaw) { D3DXMatrixRotationYawPitchRoll(m, yaw, 0.0f, 0.0f); }

/* the inlined unit vector to − from (each difference a float) aimed through 0x41fad0 from the function static axis (0, 0,
 * −1: set once under guard bit) into m, then m's translation (x, y, z) */
static void aim_volume(float *m, float fx, float fy, float fz, float tx, float ty, float tz, float *axis, uint32_t bit)
{
    float d[3] = { xf32((long double)tx - fx), xf32((long double)ty - fy), xf32((long double)tz - fz) };
    float n[3];
    vec3_normalize(n, d);
    if (!(*g_bs8m.guard & bit)) {
        *g_bs8m.guard |= bit;
        axis[0] = 0.0f;
        axis[1] = 0.0f;
        axis[2] = -1.0f;
    }
    const float from[3] = { s_zero3[0], s_zero3[1], s_zero3[2] };
    mat_aim(m, from, axis, n);
    m[12] = fx;
    m[13] = fy;
    m[14] = fz;
}

/* FUN_00488b30 (thiscall; SEH, /GS; frame aligned to 16): the 34 parts posed (gboss8m.h) — per part: the scratch matrix
 * +0x20 identity, the context's materials stepped (0x4e3d60), the controller stepped (0x4e8850), parts 1..6 their speed
 * eased toward the table's, the part's own case (a jump table over p), then, placed (+0x2178[p]): the matrix held, the
 * GoXx's three positions set (part 33: moved first, 6.2 out, the height − 2, the body's yaw + π/2; parts 7..10: +0xB0 /
 * +0x118 raised 0.5). Then the flash's decay, the rings' hit volumes, the orbs' and the beam's matrices. */
void boss8m_pose(void *boss)
{
    uint8_t *o = boss;
    D3DXMATRIX tmp;   /* var_50 */
    for (uint32_t p = 0; p < 34; p++) {
        D3DXMatrixIdentity(M(o));                                   /* fst / fstp: 0 and 1 */
        boss8m_mat_step((rmesh_ctx *)(void *)P(o, 0x9e0 + 4 * p), dt());
        anim_step((ranim_ctl *)(void *)(o + 0xa70 + 0xa0 * p), dt());
        if (p - 1 <= 5) {
            long double v = xf32((long double)s_spd[4 * p + I(o, 0x2904)] * (long double)I(o, 0x2900));   /* fimul */
            const float old = F(o, 0x2a18 + 4 * p);
            if (old != v) {                                         /* fucompp test 44h jnp */
                const float a = xf32(fabsl(v));
                if (a > C1E4) {                                     /* test 41h jnz */
                    const float k = xf32((long double)dt() * C001);
                    v = (v - old) * k + old;
                }
            }
            F(o, 0x2a18 + 4 * p) = xf32(v);
        }
        switch (p) {
        case 0: {
            const int32_t st = I(o, 0x28f8);
            if (st == 5) {
                ypr(M(o), F(o, 0x2908));
                if (I(o, 0x2aa0) == 1) {
                    const float g = xf32((long double)dt() * C0025 + F(o, 0x2bec));
                    F(o, 0x2bec) = g;
                    if (g > 1.0f) F(o, 0x2bec) = 1.0f;
                }
                F(o, 0x54) = F(o, 0x2c7c);
            } else if (st == 4) {
                ypr(M(o), F(o, 0x2908));
                const int32_t mode = I(o, 0x2c74);
                if (mode == 1) {
                    if (F(o, 0x2c80) > F(o, 0x2c7c)) {              /* fcompp test 41h jnz: rise */
                        F(o, 0x2908) = xf32((long double)xf32((long double)F(o, 0x2a18) * dt()) + F(o, 0x2908));
                        const float h = xf32((long double)xf32((long double)dt() * C005) + F(o, 0x2c7c));
                        F(o, 0x2c7c) = h;
                        if (F(o, 0x2c80) < h) F(o, 0x2c7c) = F(o, 0x2c80);
                    } else if (F(o, 0x2c80) < F(o, 0x2c7c)) {       /* test 5 jp: sink */
                        F(o, 0x2908) = xf32((long double)xf32((long double)F(o, 0x2a18) * dt()) + F(o, 0x2908));
                        const float h = xf32((long double)F(o, 0x2c7c) - xf32((long double)dt() * C005));
                        F(o, 0x2c7c) = h;
                        if (F(o, 0x2c80) > h) F(o, 0x2c7c) = F(o, 0x2c80);
                    }
                } else if (mode == 4) {
                    F(o, 0x2908) = xf32((long double)xf32((long double)F(o, 0x2a18) * dt()) + F(o, 0x2908));
                }
                F(o, 0x54) = F(o, 0x2c7c);
            }
            break;
        }
        case 1: case 2: case 3: {
            F(o, 0x2908 + 4 * p) = xf32((long double)F(o, 0x2a18 + 4 * p) * dt() + F(o, 0x2908 + 4 * p));
            if (I(o, 0x20d4) == 0 && I(o, 0x2aa0 + 4 * p) < 2)
                F(o, 0x2990 + 4 * p) = xf32((long double)F(o, 0x2a18 + 4 * p) * dt() + F(o, 0x2990 + 4 * p));
            if (I(o, 0x2aa0 + 4 * p) >= 2) glow(o, p);
            ypr(&tmp, xf32((long double)F(o, 0x2908 + 4 * p) * C4 + PI2_D));
            D3DXMatrixMultiply(M(o), M(o), &tmp);
            D3DXMatrixTranslation(&tmp, 16.0f, 1.2f, 0.0f);         /* flt 0x52ce58, 0x5312d8 */
            D3DXMatrixMultiply(M(o), M(o), &tmp);
            ypr(&tmp, xf32((long double)F(o, 0x2990 + 4 * p) + PI2_D));
            D3DXMatrixMultiply(M(o), M(o), &tmp);
            break;
        }
        case 4: case 5: case 6: {
            const long double y = spin(o, p);
            mat_rot_y((float *)M(o), xf32(y + PI2_D));
            if (p == 4) F(o, 0x54) = 0.25f;                          /* flt 0x52d66c */
            else if (p == 5) F(o, 0x54) = 3.6f;                      /* flt 0x533238 */
            else F(o, 0x54) = xf32(x87_fsin(xf32((long double)F(o, 0x2920) + F(o, 0x2920))) + C165);
            if (I(o, 0x28f8) == 4) glow(o, p);
            break;
        }
        case 7: case 8: case 9: case 10: {
            const long double y = spin(o, p);
            ypr(M(o), xf32(y * C4 + PI2_D));
            const int32_t st = I(o, 0x28f8);
            if (st != 4 && st != 5) { pos_from(o, &s_home[66 + 3 * ((int32_t)p - 11)]); break; }
            if (I(o, 0x2aa0 + 4 * p) == 1) { glow(o, p); hold(o, p); break; }
            const float s = F(o, 0x3004 + 4 * p);
            if (0.0f == s) {
                memcpy(o + 0x2fdc + 12 * p, &s_home[66 + 3 * ((int32_t)p - 7)], 12);
                pos_from(o, &s_home[66 + 3 * ((int32_t)p - 7)]);
            } else if (1.0f == s) hold(o, p);
            else if (2.0f == s) {
                const float sn = ease_t(o, 0x2ff4 + 4 * p, 0x3074 + 4 * p);
                slide(o, o + 0x2fdc + 12 * p, o + 0x300c + 12 * p, sn);
            } else if (3.0f == s || 4.0f == s || 5.0f == s) hold(o, p);
            else if (6.0f == s) {
                hold(o, p);
                drift(o, F(o, 0x3074 + 4 * p), o + 0x300c + 12 * p);
            }
            break;
        }
        case 11: case 12: case 13: case 14: case 15: case 16: {
            const long double y = spin(o, p);
            ypr(M(o), xf32(y * C4 + PI2_D));
            const int32_t st = I(o, 0x28f8);
            if (st != 4 && st != 5) { pos_from(o, &s_home[3 * (p - 11)]); break; }
            if (I(o, 0x2aa0 + 4 * p) == 1) { glow(o, p); hold(o, p); break; }
            const float s = F(o, 0x2cc8 + 4 * p);
            if (0.0f == s) {
                memcpy(o + 0x2cc8 + 12 * p, &s_home[3 * (p - 11)], 12);
                pos_from(o, &s_home[3 * (p - 11)]);
            } else if (1.0f == s) hold(o, p);
            else if (2.0f == s) {
                const float sn = ease_t(o, 0x2c70 + 4 * p, 0x2f30 + 4 * p);
                slide(o, o + 0x2cc8 + 12 * p, o + 0x2dd0 + 12 * p, sn);
            } else if (3.0f == s || 4.0f == s) hold(o, p);
            else if (5.0f == s) {                                   /* the bounce */
                uint8_t *dir = o + 0x2dd0 + 12 * p;
                hold(o, p);
                drift(o, F(o, 0x2f30 + 4 * p), dir);
                const float x = F(o, 0x50);
                if (-20.0f > x || 20.0f < x) F(dir, 0) = xf32((long double)F(dir, 0) * -1.0);     /* flt 0x52be38 / 0x52eccc, qword 0x52ff68 */
                const float z = F(o, 0x58);
                if (-20.0f > z || 20.0f < z) F(dir, 8) = xf32((long double)F(dir, 8) * -1.0);
                const float x2 = F(o, 0x50), z2 = F(o, 0x58);
                if (-7.0 <= x2 && !(7.0 < x2 || x2 != x2) && !(z2 < -7.0 || z2 != z2) && z2 <= 7.0) {   /* qword 0x533228 / 0x52d6b0 */
                    const float px = F(o, 0x160 + 64 * p + 0x30);   /* the held matrix's x */
                    if (px < -7.0 || 7.0 < px) F(dir, 0) = xf32((long double)F(dir, 0) * -1.0);
                    else F(dir, 8) = xf32((long double)F(dir, 8) * -1.0);
                }
                hold(o, p);
                drift(o, F(o, 0x2f30 + 4 * p), dir);
            }
            break;
        }
        case 33:
            memcpy(o + 0x20, o + 0x160, 64);                        /* part 0's held matrix */
            break;
        default:                                                    /* 17..32 */
            pos_from(o, &s_home[3 * (p - 11)]);
            break;
        }
        uint8_t *x = P(o, 0x2178 + 4 * p);
        if (!x) continue;
        memcpy(o + 0x160 + 64 * p, o + 0x20, 64);
        memcpy(x + 0x50, o + 0x50, 12);
        memcpy(x + 0xac, o + 0x50, 12);
        memcpy(x + 0x114, o + 0x50, 12);
        if (p == 33) {
            D3DXMatrixTranslation(M(o), 6.2f, xf32((long double)F(o, 0x2c7c) - C2), 0.0f);   /* flt 0x533220 */
            ypr(&tmp, xf32((long double)F(o, 0x2908) + PI2_D));
            D3DXMatrixMultiply(M(o), M(o), &tmp);
            uint8_t *c = P(o, 0x21fc);
            memcpy(c + 0x50, o + 0x50, 12);
            memcpy(c + 0xac, o + 0x50, 12);
            memcpy(c + 0x114, o + 0x50, 12);
        } else if (p >= 7 && p <= 10) {
            F(x, 0xb0) = xf32((long double)F(x, 0xb0) + C05);
            uint8_t *y = P(o, 0x2178 + 4 * p);
            F(y, 0x118) = xf32((long double)C05 + F(y, 0x118));
        }
    }
    if (0.0f != F(o, 0x1fb8)) {                                     /* fcom test 44h jnp */
        const float v = xf32((long double)F(o, 0x1fb8) - xf32((long double)dt() * C075));
        F(o, 0x1fb8) = v;
        if (v < 0.0f) F(o, 0x1fb8) = 0.0f;
    }
    D3DXMatrixIdentity(M(o));
    if (I(o, 0x20d4) == 0 && I(o, 0x28f8) < 4) {
        uint32_t e = 0;
        for (int r = 0; r < 3; r++, e++) {
            if (-1.0f == s_ang[e]) continue;
            float *m = g_bs8m.ring_mats + 16 * e;
            do {
                const float yaw = F(o, 0x2918 + 4 * r);              /* the ring's (part 4 + r) */
                const float a1 = xf32((long double)s_ang[e] * DEG_D - PI2_D - yaw);
                const float sx = xf32(x87_fsin(a1) * s_rad[r]);
                const float y1 = F(P(o, 0x2188 + 4 * r), 0x54);
                const float a2 = xf32((long double)s_ang[e] * DEG_D - PI2_D - yaw);
                const float cz = xf32(x87_fcos(a2) * s_rad[r]);
                const float a3 = xf32((long double)s_ang[e] * DEG_D - PI2_D - yaw);
                const float s20 = xf32(x87_fsin(a3) * C20);
                const float y2 = F(P(o, 0x2188 + 4 * r), 0x54);
                const float a4 = xf32((long double)s_ang[e] * DEG_D - PI2_D - yaw);
                const float c20 = xf32(x87_fcos(a4) * C20);
                aim_volume(m, sx, y1, cz, s20, y2, c20, g_bs8m.axis_ring, 1u);
                e++;
                m += 16;
            } while (-1.0f != s_ang[e]);
        }
    }
    if (I(o, 0x28f8) < 4) {
        for (int j = 0; j < 3; j++) {
            if (!g_bs8m.orb_on[j]) continue;
            float *sc = &F(o, 0x2bbc + 4 * j);
            if (I(o, 0x2aa4 + 4 * j) >= 1) *sc = xf32((long double)dt() * C002 + *sc);
            float *m = g_bs8m.orb_mats + 16 * j;
            D3DXMatrixScaling((D3DXMATRIX *)m, *sc, *sc, *sc);
            const uint8_t *orb = P(o, 0x217c + 4 * j);
            m[12] = F(orb, 0x50);
            m[13] = F(orb, 0x54);
            m[14] = F(orb, 0x58);
        }
    }
    if (0.0f < F(o, 0x2c94) && *g_bs8m.beam_on) {                   /* fcomp test 5 jp */
        const float a1 = xf32((long double)F(o, 0x2908) - PI_D);
        const float sx = xf32(x87_fsin(a1) * C75);
        const float y1 = xf32((long double)F(o, 0x2c7c) - C23);
        const float a2 = xf32((long double)F(o, 0x2908) - PI_D);
        const float cz = xf32(x87_fcos(a2) * C75);
        const float a3 = xf32((long double)F(o, 0x2908) - PI_D);
        const float s20 = xf32(x87_fsin(a3) * C20);
        const float y2 = xf32((long double)F(o, 0x2c7c) - C23);
        const float a4 = xf32((long double)F(o, 0x2908) - PI_D);
        const float c20 = xf32(x87_fcos(a4) * C20);
        aim_volume(g_bs8m.beam_mat, sx, y1, cz, s20, y2, c20, g_bs8m.axis_beam, 2u);
    }
}
