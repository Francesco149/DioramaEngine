/* gboss8m.h — GoBoss8 (the Ark of Napishtim, map 206; leg-17b): its parts' pose step 0x488b30 (the update 0x48ce10 calls it
 * first, every frame) and the model contexts' material colour step 0x4e3d60 it runs per part.
 *
 * The Ark is 34 parts (p = 0..33), each a model context (+0x9E0[p]) with an animation controller (+0xA70 + 0xA0·p) and, when
 * placed, a GoXx (+0x2178[p]) whose three positions (+0x50, +0xAC, +0x114) follow the part's translation. Each frame every
 * part's matrix is built in the scratch matrix +0x20 (its translation +0x50 / +0x54 / +0x58) and, for a placed part, saved
 * at +0x160 + 0x40·p (the next frame's "hold": states that freeze a part copy it back):
 *   p 0       the body: yaw +0x2908 (state 4 / 5 = +0x28F8 the fight's 4 / 5), height +0x2C7C eased by 0.05·dt toward
 *             +0x2C80 (+0x2C74 = 1), or spun by +0x2A18 (+0x2C74 = 4); state 5: its glow +0x2BEC rises (0.0025·dt) when
 *             +0x2AA0 = 1.
 *   p 1..3    the three orbs on the ring: yaw +0x2908[p] (× 4 + π/2), 16 out and 1.2 up, then their own spin +0x2990[p];
 *             hit (+0x2AA0[p] ≥ 2): glow +0x2BEC[p] up 0.025·dt, +0x2B28[p] down 0.01·dt.
 *   p 4..6    the three rings (y 0.25 / 3.6 / 1.65 + sin 2·yaw[6]), yaw (+ π/2) about y.
 *   p 7..10   the pillars: home positions .data 0x5681B8 + 12·(p − 11); in state 4 / 5 a little state machine +0x3004[p]
 *             (0 start at 0x5681B8 + 12·(p − 7) into +0x2FDC + 12p, 2 slide toward +0x300C + 12p by sin(t +0x2FF4[p],
 *             rate +0x3074[p], ≤ π/2), 1 / 3 / 4 / 5 hold, 6 drift along +0x300C + 12p); placed: their GoXx +0xB0 / +0x118 + 0.5.
 *   p 11..16  the floating stones: home .data 0x5680B0 + 12·(p − 11); state 4 / 5: +0x2CC8[p] (0 start into +0x2CC8 + 12p,
 *             2 slide toward +0x2DD0 + 12p by sin(t +0x2C70[p], rate +0x2F30[p]), 1 / 3 / 4 hold, 5 bounce: velocity
 *             +0x2DD0 + 12p reflected off |x|, |z| > 20 and out of the ±7 core square).
 *   p 17..32  fixed scenery at .data 0x5680B0 + 12·(p − 11).
 *   p 33      the core: part 0's held matrix, then (placed) 6.2 out, height − 2, turned by the body's yaw + π/2.
 * The speeds +0x2A18[1..6] ease (0.01·dt) toward .rdata 0x532C68[4p + +0x2904] × +0x2900. After the parts: the flash
 * +0x1FB8 decays (0.075·dt); before state 4 the rings' hit volumes (matrices .bss 0x5A1460 + 0x40·k, one per angle of the
 * .rdata 0x532BF0 list, at radius .rdata 0x532C58[ring], aimed outward through 0x41fad0), the orbs' scaled matrices
 * (0x5A1C20 + 0x40·j, scale +0x2BBC[j] growing 0.02·dt once orb j is hit, when 0x5A1330[j]), and the beam's (0x5A1BE0:
 * 7.5 out behind the body, height − 2.3, while +0x2C94 > 0 and 0x5A1340).
 *
 * GoBoss8 offsets this file relies on (the other GoBoss8 sets keep their own): +0x020 the scratch matrix, +0x160 the held
 * matrices [34], +0x9E0 the contexts [34], +0xA70 the controllers [34] (0xA0), +0x1FB8, +0x20D4 (≠ 0: the rings stop),
 * +0x2178 the parts' GoXx [34], +0x28F8 the fight's state, +0x2900 / +0x2904, +0x2908 yaw [34], +0x2990, +0x2A18 speed,
 * +0x2AA0 hit state (int), +0x2B28, +0x2BBC [3], +0x2BEC, +0x2C70, +0x2C74, +0x2C7C, +0x2C80, +0x2C94, +0x2CC8.., +0x2DD0..,
 * +0x2F30, +0x2FDC.., +0x2FF4, +0x3004, +0x300C.., +0x3074 (the per-part arrays: + 4p, the vectors: + 12p). */
#pragma once
#include <stdint.h>
#include "rmesh.h"

typedef struct bs8m_refs {
    float *ring_mats;        /* .bss 0x5A1460: the rings' volumes, 0x40 each (translation +0x30) */
    float *orb_mats;         /* 0x5A1C20 [3] */
    float *beam_mat;         /* 0x5A1BE0 */
    float *axis_beam;        /* 0x5A1CE0: a function static (0, 0, −1), guard bit 2 */
    float *axis_ring;        /* 0x5A1CEC: (0, 0, −1), guard bit 1 */
    uint32_t *guard;         /* 0x5A1CF8 */
    const int32_t *orb_on;   /* 0x5A1330 [3] */
    const int32_t *beam_on;  /* 0x5A1340 */
} bs8m_refs;
extern bs8m_refs g_bs8m;

void boss8m_pose(void *boss);                          /* FUN_00488b30 (thiscall) */
void boss8m_mat_step(rmesh_ctx *c, float dt);          /* FUN_004e3d60 (thiscall, retn 4) */
