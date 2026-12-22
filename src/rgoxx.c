/* rgoxx.c — GoXx state draws (the trail, the lens flare) and the vector helpers. See rgoxx.h. x87: retail's
 * operand order; long double where retail keeps a value on the x87 stack (the in-game 24-bit precision control
 * rounds each operation alike), f32() where it stores a float (fstp dword) and reloads it: gnu11's fast excess
 * precision would otherwise keep the register value. Flag tests: the C form named per site keeps retail's
 * unordered branch. */
#include <string.h>
#include <d3dx9math.h>
#include "rgoxx.h"
#include "rstate.h"
#include "rxform.h"
#include "rview.h"
#include "rdevice.h"
#include "rtext.h"
#include "rfx.h"
#include "d3dbuf.h"
#include "retail_data.h"

#define DEV (g_rd->dev)
#define IMGTEX_FLARE 37                   /* .data 0x5780f4 (g_imgtex[37]): the flare sprites' sheet */

/* .rdata 0x535f68..0x537368, one block: [0, 256) the root's exponent by the input's exponent (the sign bit
 * included: a negative input indexes on into the next table), [256, 768) the root's mantissa base by the
 * exponent's low bit and the mantissa's top 8 bits, [768, 1280) the slope for the low 15 bits (product >> 17).
 * Transcribed (owner decision 2026-10-15: embed until a generator is found — a minimax linear fit per interval
 * matches 373 of the 512 bases, the slopes within ±4); checked = retail at rhost startup */
RETAIL_GLOBAL(0x535f68, const uint32_t, g_sqrt_tab, [1280]) = {
    /* [0, 256) exponents */
    0x00000000u, 0x20000000u, 0x20000000u, 0x20800000u, 0x20800000u, 0x21000000u, 0x21000000u, 0x21800000u,
    0x21800000u, 0x22000000u, 0x22000000u, 0x22800000u, 0x22800000u, 0x23000000u, 0x23000000u, 0x23800000u,
    0x23800000u, 0x24000000u, 0x24000000u, 0x24800000u, 0x24800000u, 0x25000000u, 0x25000000u, 0x25800000u,
    0x25800000u, 0x26000000u, 0x26000000u, 0x26800000u, 0x26800000u, 0x27000000u, 0x27000000u, 0x27800000u,
    0x27800000u, 0x28000000u, 0x28000000u, 0x28800000u, 0x28800000u, 0x29000000u, 0x29000000u, 0x29800000u,
    0x29800000u, 0x2a000000u, 0x2a000000u, 0x2a800000u, 0x2a800000u, 0x2b000000u, 0x2b000000u, 0x2b800000u,
    0x2b800000u, 0x2c000000u, 0x2c000000u, 0x2c800000u, 0x2c800000u, 0x2d000000u, 0x2d000000u, 0x2d800000u,
    0x2d800000u, 0x2e000000u, 0x2e000000u, 0x2e800000u, 0x2e800000u, 0x2f000000u, 0x2f000000u, 0x2f800000u,
    0x2f800000u, 0x30000000u, 0x30000000u, 0x30800000u, 0x30800000u, 0x31000000u, 0x31000000u, 0x31800000u,
    0x31800000u, 0x32000000u, 0x32000000u, 0x32800000u, 0x32800000u, 0x33000000u, 0x33000000u, 0x33800000u,
    0x33800000u, 0x34000000u, 0x34000000u, 0x34800000u, 0x34800000u, 0x35000000u, 0x35000000u, 0x35800000u,
    0x35800000u, 0x36000000u, 0x36000000u, 0x36800000u, 0x36800000u, 0x37000000u, 0x37000000u, 0x37800000u,
    0x37800000u, 0x38000000u, 0x38000000u, 0x38800000u, 0x38800000u, 0x39000000u, 0x39000000u, 0x39800000u,
    0x39800000u, 0x3a000000u, 0x3a000000u, 0x3a800000u, 0x3a800000u, 0x3b000000u, 0x3b000000u, 0x3b800000u,
    0x3b800000u, 0x3c000000u, 0x3c000000u, 0x3c800000u, 0x3c800000u, 0x3d000000u, 0x3d000000u, 0x3d800000u,
    0x3d800000u, 0x3e000000u, 0x3e000000u, 0x3e800000u, 0x3e800000u, 0x3f000000u, 0x3f000000u, 0x3f800000u,
    0x3f800000u, 0x40000000u, 0x40000000u, 0x40800000u, 0x40800000u, 0x41000000u, 0x41000000u, 0x41800000u,
    0x41800000u, 0x42000000u, 0x42000000u, 0x42800000u, 0x42800000u, 0x43000000u, 0x43000000u, 0x43800000u,
    0x43800000u, 0x44000000u, 0x44000000u, 0x44800000u, 0x44800000u, 0x45000000u, 0x45000000u, 0x45800000u,
    0x45800000u, 0x46000000u, 0x46000000u, 0x46800000u, 0x46800000u, 0x47000000u, 0x47000000u, 0x47800000u,
    0x47800000u, 0x48000000u, 0x48000000u, 0x48800000u, 0x48800000u, 0x49000000u, 0x49000000u, 0x49800000u,
    0x49800000u, 0x4a000000u, 0x4a000000u, 0x4a800000u, 0x4a800000u, 0x4b000000u, 0x4b000000u, 0x4b800000u,
    0x4b800000u, 0x4c000000u, 0x4c000000u, 0x4c800000u, 0x4c800000u, 0x4d000000u, 0x4d000000u, 0x4d800000u,
    0x4d800000u, 0x4e000000u, 0x4e000000u, 0x4e800000u, 0x4e800000u, 0x4f000000u, 0x4f000000u, 0x4f800000u,
    0x4f800000u, 0x50000000u, 0x50000000u, 0x50800000u, 0x50800000u, 0x51000000u, 0x51000000u, 0x51800000u,
    0x51800000u, 0x52000000u, 0x52000000u, 0x52800000u, 0x52800000u, 0x53000000u, 0x53000000u, 0x53800000u,
    0x53800000u, 0x54000000u, 0x54000000u, 0x54800000u, 0x54800000u, 0x55000000u, 0x55000000u, 0x55800000u,
    0x55800000u, 0x56000000u, 0x56000000u, 0x56800000u, 0x56800000u, 0x57000000u, 0x57000000u, 0x57800000u,
    0x57800000u, 0x58000000u, 0x58000000u, 0x58800000u, 0x58800000u, 0x59000000u, 0x59000000u, 0x59800000u,
    0x59800000u, 0x5a000000u, 0x5a000000u, 0x5a800000u, 0x5a800000u, 0x5b000000u, 0x5b000000u, 0x5b800000u,
    0x5b800000u, 0x5c000000u, 0x5c000000u, 0x5c800000u, 0x5c800000u, 0x5d000000u, 0x5d000000u, 0x5d800000u,
    0x5d800000u, 0x5e000000u, 0x5e000000u, 0x5e800000u, 0x5e800000u, 0x5f000000u, 0x5f000000u, 0x7f800000u,
    /* [256, 768) mantissa bases */
    0x003504f6u, 0x00355f62u, 0x0035b9a1u, 0x003613b3u, 0x00366d99u, 0x0036c752u, 0x003720e0u, 0x00377a42u,
    0x0037d378u, 0x00382c83u, 0x00388563u, 0x0038de19u, 0x003936a4u, 0x00398f04u, 0x0039e73bu, 0x003a3f48u,
    0x003a972bu, 0x003aeee5u, 0x003b4676u, 0x003b9ddeu, 0x003bf51eu, 0x003c4c35u, 0x003ca323u, 0x003cf9eau,
    0x003d5089u, 0x003da701u, 0x003dfd51u, 0x003e537au, 0x003ea97cu, 0x003eff57u, 0x003f550cu, 0x003faa9au,
    0x00400003u, 0x00405545u, 0x0040aa62u, 0x0040ff59u, 0x0041542bu, 0x0041a8d7u, 0x0041fd5fu, 0x004251c2u,
    0x0042a600u, 0x0042fa1au, 0x00434e10u, 0x0043a1e1u, 0x0043f58fu, 0x00444919u, 0x00449c80u, 0x0044efc3u,
    0x004542e4u, 0x004595e1u, 0x0045e8bbu, 0x00463b73u, 0x00468e08u, 0x0046e07bu, 0x004732ccu, 0x004784fbu,
    0x0047d708u, 0x004828f4u, 0x00487abeu, 0x0048cc67u, 0x00491deeu, 0x00496f55u, 0x0049c09bu, 0x004a11c0u,
    0x004a62c4u, 0x004ab3a8u, 0x004b046cu, 0x004b5510u, 0x004ba594u, 0x004bf5f8u, 0x004c463cu, 0x004c9661u,
    0x004ce667u, 0x004d364du, 0x004d8615u, 0x004dd5bdu, 0x004e2547u, 0x004e74b2u, 0x004ec3feu, 0x004f132du,
    0x004f623cu, 0x004fb12eu, 0x00500002u, 0x00504eb8u, 0x00509d50u, 0x0050ebcbu, 0x00513a29u, 0x00518869u,
    0x0051d68bu, 0x00522491u, 0x0052727au, 0x0052c046u, 0x00530df5u, 0x00535b88u, 0x0053a8ffu, 0x0053f659u,
    0x00544397u, 0x005490b8u, 0x0054ddbeu, 0x00552aa8u, 0x00557777u, 0x0055c429u, 0x005610c1u, 0x00565d3du,
    0x0056a99du, 0x0056f5e3u, 0x0057420du, 0x00578e1du, 0x0057da12u, 0x005825ecu, 0x005871abu, 0x0058bd50u,
    0x005908dbu, 0x0059544bu, 0x00599fa1u, 0x0059eadeu, 0x005a3600u, 0x005a8108u, 0x005acbf7u, 0x005b16ccu,
    0x005b6188u, 0x005bac2au, 0x005bf6b3u, 0x005c4122u, 0x005c8b79u, 0x005cd5b6u, 0x005d1fdau, 0x005d69e6u,
    0x005db3d9u, 0x005dfdb3u, 0x005e4775u, 0x005e911eu, 0x005edaafu, 0x005f2428u, 0x005f6d89u, 0x005fb6d1u,
    0x00600002u, 0x0060491au, 0x0060921bu, 0x0060db04u, 0x006123d6u, 0x00616c90u, 0x0061b532u, 0x0061fdbeu,
    0x00624632u, 0x00628e8fu, 0x0062d6d4u, 0x00631f03u, 0x0063671bu, 0x0063af1cu, 0x0063f706u, 0x00643edau,
    0x00648697u, 0x0064ce3du, 0x006515cdu, 0x00655d47u, 0x0065a4abu, 0x0065ebf8u, 0x0066332fu, 0x00667a50u,
    0x0066c15cu, 0x00670851u, 0x00674f31u, 0x006795fbu, 0x0067dcb0u, 0x0068234eu, 0x006869d8u, 0x0068b04cu,
    0x0068f6abu, 0x00693cf4u, 0x00698328u, 0x0069c948u, 0x006a0f52u, 0x006a5547u, 0x006a9b28u, 0x006ae0f4u,
    0x006b26abu, 0x006b6c4du, 0x006bb1dbu, 0x006bf754u, 0x006c3cb9u, 0x006c8209u, 0x006cc745u, 0x006d0c6du,
    0x006d5181u, 0x006d9681u, 0x006ddb6cu, 0x006e2044u, 0x006e6508u, 0x006ea9b8u, 0x006eee54u, 0x006f32ddu,
    0x006f7752u, 0x006fbbb3u, 0x00700001u, 0x0070443cu, 0x00708863u, 0x0070cc77u, 0x00711078u, 0x00715465u,
    0x00719840u, 0x0071dc07u, 0x00721fbcu, 0x0072635du, 0x0072a6ecu, 0x0072ea68u, 0x00732dd1u, 0x00737127u,
    0x0073b46bu, 0x0073f79du, 0x00743abbu, 0x00747dc8u, 0x0074c0c2u, 0x007503aau, 0x0075467fu, 0x00758942u,
    0x0075cbf4u, 0x00760e93u, 0x00765120u, 0x0076939bu, 0x0076d604u, 0x0077185bu, 0x00775aa1u, 0x00779cd5u,
    0x0077def7u, 0x00782107u, 0x00786306u, 0x0078a4f4u, 0x0078e6d0u, 0x0079289au, 0x00796a54u, 0x0079abfbu,
    0x0079ed92u, 0x007a2f18u, 0x007a708cu, 0x007ab1efu, 0x007af341u, 0x007b3482u, 0x007b75b3u, 0x007bb6d2u,
    0x007bf7e1u, 0x007c38deu, 0x007c79ccu, 0x007cbaa8u, 0x007cfb74u, 0x007d3c2fu, 0x007d7cd9u, 0x007dbd74u,
    0x007dfdfdu, 0x007e3e77u, 0x007e7ee0u, 0x007ebf38u, 0x007eff81u, 0x007f3fb9u, 0x007f7fe1u, 0x007fbff9u,
    0x00000002u, 0x00003ff2u, 0x00007fc2u, 0x0000bf73u, 0x0000ff04u, 0x00013e76u, 0x00017dc9u, 0x0001bcfdu,
    0x0001fc12u, 0x00023b08u, 0x000279e1u, 0x0002b89bu, 0x0002f737u, 0x000335b5u, 0x00037415u, 0x0003b258u,
    0x0003f07du, 0x00042e86u, 0x00046c71u, 0x0004aa3fu, 0x0004e7f1u, 0x00052585u, 0x000562feu, 0x0005a05au,
    0x0005dd9au, 0x00061abeu, 0x000657c7u, 0x000694b3u, 0x0006d184u, 0x00070e3au, 0x00074ad5u, 0x00078754u,
    0x0007c3b8u, 0x00080002u, 0x00083c31u, 0x00087845u, 0x0008b43fu, 0x0008f01fu, 0x00092be4u, 0x00096790u,
    0x0009a322u, 0x0009de9au, 0x000a19f8u, 0x000a553du, 0x000a9068u, 0x000acb7bu, 0x000b0674u, 0x000b4154u,
    0x000b7c1bu, 0x000bb6cau, 0x000bf160u, 0x000c2bdeu, 0x000c6643u, 0x000ca090u, 0x000cdac5u, 0x000d14e1u,
    0x000d4ee6u, 0x000d88d3u, 0x000dc2a9u, 0x000dfc67u, 0x000e360du, 0x000e6f9cu, 0x000ea914u, 0x000ee275u,
    0x000f1bbfu, 0x000f54f1u, 0x000f8e0eu, 0x000fc713u, 0x00100002u, 0x001038dau, 0x0010719cu, 0x0010aa48u,
    0x0010e2ddu, 0x00111b5du, 0x001153c6u, 0x00118c1au, 0x0011c458u, 0x0011fc80u, 0x00123492u, 0x00126c90u,
    0x0012a477u, 0x0012dc4au, 0x00131407u, 0x00134bafu, 0x00138343u, 0x0013bac1u, 0x0013f22au, 0x0014297fu,
    0x001460bfu, 0x001497ebu, 0x0014cf02u, 0x00150605u, 0x00153cf3u, 0x001573ceu, 0x0015aa94u, 0x0015e146u,
    0x001617e4u, 0x00164e6fu, 0x001684e5u, 0x0016bb48u, 0x0016f198u, 0x001727d4u, 0x00175dfcu, 0x00179411u,
    0x0017ca13u, 0x00180001u, 0x001835ddu, 0x00186ba5u, 0x0018a15bu, 0x0018d6feu, 0x00190c8du, 0x0019420bu,
    0x00197775u, 0x0019accdu, 0x0019e212u, 0x001a1746u, 0x001a4c66u, 0x001a8175u, 0x001ab671u, 0x001aeb5bu,
    0x001b2033u, 0x001b54f9u, 0x001b89adu, 0x001bbe4fu, 0x001bf2e0u, 0x001c275fu, 0x001c5bccu, 0x001c9028u,
    0x001cc472u, 0x001cf8abu, 0x001d2cd2u, 0x001d60e8u, 0x001d94edu, 0x001dc8e1u, 0x001dfcc4u, 0x001e3095u,
    0x001e6456u, 0x001e9806u, 0x001ecba5u, 0x001eff33u, 0x001f32b1u, 0x001f661eu, 0x001f997au, 0x001fccc6u,
    0x00200001u, 0x0020332cu, 0x00206647u, 0x00209951u, 0x0020cc4cu, 0x0020ff36u, 0x00213210u, 0x002164dau,
    0x00219794u, 0x0021ca3eu, 0x0021fcd8u, 0x00222f63u, 0x002261ddu, 0x00229448u, 0x0022c6a4u, 0x0022f8f0u,
    0x00232b2cu, 0x00235d59u, 0x00238f77u, 0x0023c185u, 0x0023f384u, 0x00242574u, 0x00245754u, 0x00248926u,
    0x0024bae8u, 0x0024ec9bu, 0x00251e40u, 0x00254fd5u, 0x0025815cu, 0x0025b2d3u, 0x0025e43du, 0x00261597u,
    0x002646e3u, 0x00267820u, 0x0026a94eu, 0x0026da6eu, 0x00270b80u, 0x00273c83u, 0x00276d78u, 0x00279e5fu,
    0x0027cf37u, 0x00280001u, 0x002830bdu, 0x0028616bu, 0x0028920bu, 0x0028c29du, 0x0028f320u, 0x00292396u,
    0x002953feu, 0x00298459u, 0x0029b4a5u, 0x0029e4e4u, 0x002a1515u, 0x002a4538u, 0x002a754eu, 0x002aa556u,
    0x002ad551u, 0x002b053eu, 0x002b351eu, 0x002b64f1u, 0x002b94b6u, 0x002bc46eu, 0x002bf419u, 0x002c23b6u,
    0x002c5346u, 0x002c82c9u, 0x002cb240u, 0x002ce1a9u, 0x002d1105u, 0x002d4054u, 0x002d6f96u, 0x002d9ecbu,
    0x002dcdf4u, 0x002dfd10u, 0x002e2c1fu, 0x002e5b21u, 0x002e8a17u, 0x002eb900u, 0x002ee7dcu, 0x002f16acu,
    0x002f4570u, 0x002f7427u, 0x002fa2d1u, 0x002fd16fu, 0x00300001u, 0x00302e87u, 0x00305d00u, 0x00308b6du,
    0x0030b9ceu, 0x0030e822u, 0x0031166bu, 0x003144a7u, 0x003172d7u, 0x0031a0fcu, 0x0031cf14u, 0x0031fd21u,
    0x00322b21u, 0x00325916u, 0x003286ffu, 0x0032b4dcu, 0x0032e2adu, 0x00331073u, 0x00333e2du, 0x00336bdbu,
    0x0033997du, 0x0033c714u, 0x0033f4a0u, 0x00342220u, 0x00344f94u, 0x00347cfdu, 0x0034aa5bu, 0x0034d7adu,
    /* [768, 1280) slopes */
    0x000169b2u, 0x000168feu, 0x0001684au, 0x00016799u, 0x000166e7u, 0x00016639u, 0x00016588u, 0x000164d8u,
    0x0001642eu, 0x00016383u, 0x000162d8u, 0x0001622bu, 0x00016182u, 0x000160deu, 0x00016035u, 0x00015f8eu,
    0x00015eebu, 0x00015e46u, 0x00015da3u, 0x00015d00u, 0x00015c5bu, 0x00015bbau, 0x00015b1fu, 0x00015a7fu,
    0x000159e1u, 0x00015940u, 0x000158a4u, 0x00015808u, 0x0001576du, 0x000156d5u, 0x0001563au, 0x000155a5u,
    0x00015508u, 0x00015474u, 0x000153dcu, 0x00015347u, 0x000152b0u, 0x00015221u, 0x0001518cu, 0x000150fau,
    0x0001506au, 0x00014fd8u, 0x00014f47u, 0x00014ebbu, 0x00014e2bu, 0x00014d9eu, 0x00014d0fu, 0x00014c84u,
    0x00014bf3u, 0x00014b6au, 0x00014ae2u, 0x00014a57u, 0x000149cfu, 0x00014947u, 0x000148bfu, 0x00014837u,
    0x000147b1u, 0x00014729u, 0x000146a4u, 0x0001461eu, 0x0001459du, 0x00014517u, 0x00014492u, 0x00014410u,
    0x00014392u, 0x00014312u, 0x00014291u, 0x00014211u, 0x00014191u, 0x00014113u, 0x00014097u, 0x0001401au,
    0x00013f9bu, 0x00013f21u, 0x00013ea2u, 0x00013e29u, 0x00013dadu, 0x00013d33u, 0x00013cbcu, 0x00013c3du,
    0x00013bcbu, 0x00013b52u, 0x00013adau, 0x00013a63u, 0x000139efu, 0x00013978u, 0x00013900u, 0x00013889u,
    0x0001381au, 0x000137a5u, 0x00013732u, 0x000136bfu, 0x0001364fu, 0x000135dcu, 0x00013567u, 0x000134f7u,
    0x00013487u, 0x0001341bu, 0x000133abu, 0x0001333du, 0x000132cbu, 0x00013261u, 0x000131efu, 0x00013182u,
    0x00013119u, 0x000130aau, 0x00013041u, 0x00012fd3u, 0x00012f66u, 0x00012efeu, 0x00012e96u, 0x00012e2du,
    0x00012dc2u, 0x00012d5bu, 0x00012cf4u, 0x00012c87u, 0x00012c22u, 0x00012bbeu, 0x00012b55u, 0x00012af0u,
    0x00012a87u, 0x00012a23u, 0x000129bbu, 0x0001295bu, 0x000128f5u, 0x00012893u, 0x00012832u, 0x000127ceu,
    0x0001276bu, 0x0001270au, 0x000126a7u, 0x00012648u, 0x000125e6u, 0x00012584u, 0x00012522u, 0x000124c5u,
    0x00012462u, 0x00012407u, 0x000123a7u, 0x00012349u, 0x000122e9u, 0x0001228bu, 0x00012231u, 0x000121d0u,
    0x00012173u, 0x00012114u, 0x000120bdu, 0x00012060u, 0x00012004u, 0x00011fa9u, 0x00011f4fu, 0x00011ef2u,
    0x00011e98u, 0x00011e42u, 0x00011de9u, 0x00011d8fu, 0x00011d35u, 0x00011cdeu, 0x00011c87u, 0x00011c31u,
    0x00011bd6u, 0x00011b82u, 0x00011b29u, 0x00011ad3u, 0x00011a78u, 0x00011a29u, 0x000119d0u, 0x0001197bu,
    0x00011924u, 0x000118d3u, 0x00011881u, 0x00011829u, 0x000117d7u, 0x00011785u, 0x0001172fu, 0x000116d9u,
    0x00011689u, 0x00011637u, 0x000115e2u, 0x00011594u, 0x00011540u, 0x000114f2u, 0x000114a2u, 0x00011451u,
    0x00011400u, 0x000113aeu, 0x00011362u, 0x00011311u, 0x000112c2u, 0x00011273u, 0x00011226u, 0x000111d5u,
    0x00011187u, 0x0001113cu, 0x000110eeu, 0x0001109eu, 0x00011052u, 0x00011005u, 0x00010fb7u, 0x00010f6du,
    0x00010f1eu, 0x00010ed4u, 0x00010e86u, 0x00010e3du, 0x00010df0u, 0x00010da4u, 0x00010d5au, 0x00010d13u,
    0x00010cc8u, 0x00010c7bu, 0x00010c35u, 0x00010be8u, 0x00010b9fu, 0x00010b54u, 0x00010b0fu, 0x00010ac8u,
    0x00010a7cu, 0x00010a34u, 0x000109ecu, 0x000109a5u, 0x0001095fu, 0x00010919u, 0x000108d0u, 0x00010888u,
    0x00010843u, 0x000107ffu, 0x000107b9u, 0x00010770u, 0x0001072au, 0x000106e8u, 0x0001069cu, 0x0001065eu,
    0x00010617u, 0x000105ceu, 0x0001058du, 0x0001054au, 0x00010507u, 0x000104c5u, 0x0001047du, 0x0001043cu,
    0x000103f7u, 0x000103b8u, 0x0001036eu, 0x0001032fu, 0x000102ecu, 0x000102aau, 0x0001026cu, 0x00010226u,
    0x000101e8u, 0x000101a2u, 0x00010162u, 0x00010125u, 0x000100e1u, 0x000100a2u, 0x00010063u, 0x00010022u,
    0x0000ffc3u, 0x0000ff43u, 0x0000fec6u, 0x0000fe46u, 0x0000fdcau, 0x0000fd4du, 0x0000fcd0u, 0x0000fc54u,
    0x0000fbdbu, 0x0000fb64u, 0x0000fae7u, 0x0000fa6eu, 0x0000f9f6u, 0x0000f981u, 0x0000f90du, 0x0000f896u,
    0x0000f824u, 0x0000f7acu, 0x0000f739u, 0x0000f6c7u, 0x0000f650u, 0x0000f5e5u, 0x0000f572u, 0x0000f502u,
    0x0000f493u, 0x0000f424u, 0x0000f3b2u, 0x0000f347u, 0x0000f2dau, 0x0000f26cu, 0x0000f1fdu, 0x0000f192u,
    0x0000f129u, 0x0000f0bcu, 0x0000f052u, 0x0000efeau, 0x0000ef81u, 0x0000ef17u, 0x0000eeb2u, 0x0000ee48u,
    0x0000eddfu, 0x0000ed78u, 0x0000ed15u, 0x0000ecafu, 0x0000ec4cu, 0x0000ebe4u, 0x0000eb81u, 0x0000eb1fu,
    0x0000eabeu, 0x0000ea5au, 0x0000e9f8u, 0x0000e994u, 0x0000e934u, 0x0000e8d3u, 0x0000e873u, 0x0000e817u,
    0x0000e7b7u, 0x0000e759u, 0x0000e6f7u, 0x0000e699u, 0x0000e63eu, 0x0000e5e2u, 0x0000e584u, 0x0000e527u,
    0x0000e4cbu, 0x0000e474u, 0x0000e415u, 0x0000e3bcu, 0x0000e360u, 0x0000e309u, 0x0000e2b0u, 0x0000e255u,
    0x0000e200u, 0x0000e1a4u, 0x0000e150u, 0x0000e0f7u, 0x0000e0a0u, 0x0000e04bu, 0x0000dff8u, 0x0000df9fu,
    0x0000df4du, 0x0000def6u, 0x0000dea3u, 0x0000de50u, 0x0000ddf9u, 0x0000dda7u, 0x0000dd57u, 0x0000dd03u,
    0x0000dcb1u, 0x0000dc5du, 0x0000dc0du, 0x0000dbbau, 0x0000db6cu, 0x0000db18u, 0x0000dac9u, 0x0000da7au,
    0x0000da2cu, 0x0000d9dau, 0x0000d98fu, 0x0000d940u, 0x0000d8efu, 0x0000d89fu, 0x0000d855u, 0x0000d809u,
    0x0000d7bbu, 0x0000d772u, 0x0000d723u, 0x0000d6dau, 0x0000d68cu, 0x0000d63eu, 0x0000d5f8u, 0x0000d5a8u,
    0x0000d562u, 0x0000d517u, 0x0000d4d0u, 0x0000d47fu, 0x0000d43cu, 0x0000d3eeu, 0x0000d3a8u, 0x0000d361u,
    0x0000d319u, 0x0000d2d2u, 0x0000d28bu, 0x0000d246u, 0x0000d1fdu, 0x0000d1b5u, 0x0000d170u, 0x0000d129u,
    0x0000d0e4u, 0x0000d09eu, 0x0000d05bu, 0x0000d017u, 0x0000cfd2u, 0x0000cf8cu, 0x0000cf46u, 0x0000cf06u,
    0x0000cec1u, 0x0000ce7du, 0x0000ce3au, 0x0000cdf9u, 0x0000cdb4u, 0x0000cd71u, 0x0000cd31u, 0x0000cceeu,
    0x0000ccafu, 0x0000cc6eu, 0x0000cc2bu, 0x0000cbecu, 0x0000cba7u, 0x0000cb68u, 0x0000cb28u, 0x0000cae8u,
    0x0000caa8u, 0x0000ca69u, 0x0000ca2cu, 0x0000c9e9u, 0x0000c9afu, 0x0000c971u, 0x0000c930u, 0x0000c8f2u,
    0x0000c8b6u, 0x0000c878u, 0x0000c838u, 0x0000c7fcu, 0x0000c7bfu, 0x0000c782u, 0x0000c747u, 0x0000c709u,
    0x0000c6ceu, 0x0000c694u, 0x0000c654u, 0x0000c61cu, 0x0000c5dfu, 0x0000c5a8u, 0x0000c569u, 0x0000c530u,
    0x0000c4f3u, 0x0000c4bau, 0x0000c483u, 0x0000c44au, 0x0000c40eu, 0x0000c3d6u, 0x0000c39cu, 0x0000c361u,
    0x0000c32au, 0x0000c2f2u, 0x0000c2b9u, 0x0000c280u, 0x0000c247u, 0x0000c20eu, 0x0000c1dbu, 0x0000c1a3u,
    0x0000c16cu, 0x0000c131u, 0x0000c0fdu, 0x0000c0c5u, 0x0000c08eu, 0x0000c05au, 0x0000c023u, 0x0000bfeeu,
    0x0000bfb7u, 0x0000bf83u, 0x0000bf4du, 0x0000bf15u, 0x0000bee0u, 0x0000beabu, 0x0000be75u, 0x0000be42u,
    0x0000be0fu, 0x0000bddcu, 0x0000bda1u, 0x0000bd6eu, 0x0000bd3cu, 0x0000bd09u, 0x0000bcd7u, 0x0000bca6u,
    0x0000bc70u, 0x0000bc3cu, 0x0000bc09u, 0x0000bbd8u, 0x0000bba4u, 0x0000bb72u, 0x0000bb42u, 0x0000bb10u,
    0x0000badau, 0x0000baa8u, 0x0000ba7au, 0x0000ba4au, 0x0000ba17u, 0x0000b9e2u, 0x0000b9b4u, 0x0000b983u,
    0x0000b94fu, 0x0000b924u, 0x0000b8f0u, 0x0000b8c3u, 0x0000b895u, 0x0000b862u, 0x0000b834u, 0x0000b800u,
    0x0000b7d5u, 0x0000b7a4u, 0x0000b774u, 0x0000b745u, 0x0000b718u, 0x0000b6e6u, 0x0000b6b6u, 0x0000b68au,
    0x0000b65fu, 0x0000b631u, 0x0000b601u, 0x0000b5d2u, 0x0000b5a7u, 0x0000b57au, 0x0000b54au, 0x0000b51eu,
};

/* .rdata 0x534ad8: the flare's 19 sprites (flare_sprite: rgoxx.h; checked = retail at rhost startup) */

RETAIL_GLOBAL(0x534ad8, const flare_sprite, goxx_flare_tab, [19]) = {
    { 0.375f, 0x80ffcf6fu, -0.25f, 8.0f },
    { 0.0f, 0xc0ffa0c0u, 0.0f, 120.0f },
    { 0.125f, 0xa0f06080u, 0.0f, 40.0f },
    { 0.25f, 0xa0e03040u, 0.0f, 100.0f },
    { 0.375f, 0x68f0a090u, 0.27f, 11.5f },
    { 0.5f, 0x781030d0u, 0.45f, 31.5f },
    { 0.5f, 0x704060e0u, 0.6f, 7.5f },
    { 0.5f, 0x8070a0d0u, 0.75f, 15.5f },
    { 0.25f, 0x60f04040u, 0.85f, 4.5f },
    { 0.0f, 0x80f0c0f0u, 1.05f, 6.5f },
    { 0.375f, 0x60f0c0f0u, 1.3f, 6.5f },
    { 0.5f, 0x60f0c0f0u, 1.4f, 11.5f },
    { 0.0f, 0x60706000u, 1.45f, 9.5f },
    { 0.5f, 0x6070a0f0u, 1.7f, 21.5f },
    { 0.375f, 0x6080c0f0u, 1.77f, 44.5f },
    { 0.25f, 0x68106000u, 1.81f, 13.5f },
    { 0.375f, 0x70e06000u, 2.1f, 33.5f },
    { 0.125f, 0x80f06030u, 2.4f, 130.5f },
    { 0.25f, 0x8070a0f0u, 2.8f, 19.5f },
};

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* retail's unsigned dword → x87: fild as signed, + 2^32 (flt_52DD58) when the sign bit is set */
static inline long double fild_u32(uint32_t x)
{
    long double v = (int32_t)x;
    if ((int32_t)x < 0) v += 4294967296.0f;
    return v;
}

/* the table square root on the float's bits (0x403960..0x403998; inlined at 0x4a5710..0x4a5744 and
 * 0x4a5a98..0x4a5acc): t[e] | base[i] + ((low 15 bits × slope[i]) >> 17), i = bits >> 15 & 0x1ff, e = bits >> 23;
 * the product a 32-bit imul's low half, shifted logically */
static inline float sqrt_bits(float s)
{
    uint32_t b;
    memcpy(&b, &s, 4);
    const uint32_t i = b >> 15 & 0x1ffu;
    const uint32_t hi = g_sqrt_tab[b >> 23] | g_sqrt_tab[256 + i];
    b = hi + ((b & 0x7fffu) * g_sqrt_tab[768 + i] >> 17);
    float r;
    memcpy(&r, &b, 4);
    return r;
}

float sqrt_tab(float s) { return sqrt_bits(s); }

/* FUN_00403940 / YSF_00405580 (cdecl): |v| — the squares summed (x² + y²) + z², stored as a float, through the table root */
float vec3_length(const float *v)
{
    return sqrt_bits((long double)v[0] * v[0] + (long double)v[1] * v[1] + (long double)v[2] * v[2]);
}

/* FUN_004039a0 / YSF_004055e0 (cdecl; st0): dst = src / |src| — the length compared with 0 (0x4039c8 jp: unequal or unordered
 * divides): equal → dst 0, 0, 0 and returns 0; else the reciprocal stored as a float, each component read after the
 * previous one's store (in place is the same), returns the length. The table root never returns 0 (sqrt 0 is the
 * denormal 0x003504f6): the zero branch is unreachable through it */
float vec3_normalize(float *dst, const float *src)
{
    const float len = vec3_length(src);
    if (len == 0.0f) {
        dst[0] = 0.0f;
        dst[1] = 0.0f;
        dst[2] = 0.0f;
        return 0.0f;
    }
    const float inv = f32(1.0 / (long double)len);
    dst[0] = (long double)src[0] * inv;
    dst[1] = (long double)src[1] * inv;
    dst[2] = (long double)inv * src[2];
    return len;
}

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* FUN_004a5410: state 3's trail — a strip of three vertex pairs, at hist[1], hist[3] and hist[9], each ± width ×
 * the unit of d × (the camera's forward, view_t row 3: 0x5da7a0), d a step of three history entries: hist[1] −
 * hist[4] at hist[1] (normalized by FUN_004039a0), hist[0] − hist[3] at hist[3] and hist[6] − hist[9] at hist[9]
 * (the same normalize inlined, 0x4a56ea..0x4a5795); u 0 (+) / 1 (−), v 0, 0.5, 1; every colour white under the
 * alpha factor of the fade (1, or (end − t) / 20 over the last 20); the object's render mode and texture, the
 * camera constants, VB 1 with shader pair 17, one strip */
void goxx_trail_draw(drawrec *r, goxx_trail *o)
{
    (void)r;
    float k = 1.0f;                                                             /* var_E4 */
    if (o->t > o->end - 20.0) k = f32(((long double)o->end - o->t) / 20.0);     /* 0x4a5444 test ah,41h; jnz:
                                                                                   unordered keeps 1 */
    const uint32_t col = rs_alpha_factor(k);                                    /* 0x4a545c..0x4a5496 */
    const float c0 = g_view->view_t._31, c1 = g_view->view_t._32, c2 = g_view->view_t._33;
    const float d0 = f32((long double)o->hist[1][0] - o->hist[4][0]);           /* var_CC */
    const float d1 = f32((long double)o->hist[1][1] - o->hist[4][1]);           /* var_C8 */
    const float d2 = f32((long double)o->hist[1][2] - o->hist[4][2]);           /* var_C4 */
    float n[3];                                                                 /* var_F0 */
    n[0] = f32((long double)d1 * c2 - (long double)d2 * c1);
    n[1] = f32((long double)d2 * c0 - (long double)c2 * d0);
    n[2] = f32((long double)c1 * d0 - (long double)d1 * c0);
    vec3_normalize(n, n);
    const float w = f32(o->width);                                              /* var_D4 */
    n[0] = f32((long double)n[0] * w);
    n[1] = f32((long double)n[1] * w);
    n[2] = f32((long double)w * n[2]);
    rvert24 v[6];                                                               /* Src (var_90) */
    v[0].x = (long double)o->hist[1][0] + n[0];
    v[0].y = (long double)o->hist[1][1] + n[1];
    v[0].z = (long double)o->hist[1][2] + n[2];
    v[0].color = col;
    v[0].u = 0.0f;
    v[0].v = 0.0f;
    v[1].x = (long double)o->hist[1][0] - n[0];
    v[1].y = (long double)o->hist[1][1] - n[1];
    v[1].z = (long double)o->hist[1][2] - n[2];
    v[1].color = col;
    v[1].u = 1.0f;
    v[1].v = 0.0f;
    float tv = 0.5f;                                                            /* var_B8 (flt_52C64C) */
    const float w2 = f32(o->width);                                             /* var_BC */
    for (int i = 0; i < 2; i++) {                                               /* 0x4a567b..0x4a589c */
        const float *a = o->hist[6 * i], *b = o->hist[6 * i + 3];
        const float e0 = f32((long double)a[0] - b[0]);                         /* var_E0 */
        const float e1 = f32((long double)a[1] - b[1]);                         /* var_DC */
        const float e2 = f32((long double)a[2] - b[2]);                         /* var_D8 */
        float m[3];                                                             /* var_F0 (var_CC, var_C8, var_C4) */
        m[0] = f32((long double)e1 * c2 - (long double)e2 * c1);
        m[1] = f32((long double)e2 * c0 - (long double)e0 * c2);
        m[2] = f32((long double)e0 * c1 - (long double)e1 * c0);
        vec3_normalize(m, m);                                                   /* inlined: 0x4a56ea..0x4a5795 */
        m[0] = f32((long double)w2 * m[0]);
        m[1] = f32((long double)m[1] * w2);
        m[2] = f32((long double)w2 * m[2]);
        rvert24 *p = &v[2 + 2 * i];
        p[0].x = (long double)b[0] + m[0];
        p[0].y = (long double)b[1] + m[1];
        p[0].z = (long double)m[2] + b[2];
        p[0].u = 0.0f;
        p[0].color = col;
        p[0].v = tv;
        p[1].color = col;
        p[1].x = (long double)b[0] - m[0];
        p[1].y = (long double)b[1] - m[1];
        p[1].z = (long double)b[2] - m[2];
        p[1].u = 1.0f;
        p[1].v = tv;
        tv = f32((long double)tv + 0.5);                                        /* dbl_52DAB8 */
    }
    rs_upload_camera();
    if (g_rs->mode != o->mode) rs_select(o->mode);
    set_tex0(o->tex);
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    uint32_t start;                       /* var_BC: still the width's bits unless the lock succeeds */
    memcpy(&start, &w2, 4);
    void *dst = d3dvbuf_lock_ring(vb, 6, &start, 24 * vb->pos, 24 * 6);
    if (!dst) return;
    memcpy(dst, v, sizeof v);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 6 - 2);
}

/* FUN_004a5960: state 5's lens flare — the light through m880 (D3DXVec3Transform, divided by w: backbuffer pixels);
 * onscreen = both coordinates, truncated to 64 bits, below the backbuffer's size as unsigned low dwords. Its distance D
 * from the centre (y scaled by the half width / half height; the table root) gives the strength a = (1.25 − D / (half
 * width × √2)) × intensity: none at a ≤ 0 (0x4a5aff jnp: unordered draws), clamped to 1; the line's scale 2 − D /
 * (width / 8) inside width / 8 of the centre, else 1. The 19 sprites at f = t × 0.8 × scale along the line from the
 * light (f 0) through the centre (f 1): quads ± size, their colours' alpha × a (truncated, the low byte), sheet rows v
 * .. v + 0.125 of image texture 37; render mode 0x40C1, VB 5 (pre-transformed), IB 2, a triangle list */
void goxx_flare_draw(drawrec *r, goxx_flare *o)
{
    (void)r;
    D3DXVECTOR4 h;                                                              /* var_8FC */
    D3DXVec3Transform(&h, (const D3DXVECTOR3 *)o->pos, (const D3DXMATRIX *)&g_view->m880);
    o->onscreen = 0;
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;   /* 0x5da4e0 / 0x5da4e4 */
    const float rw = f32(1.0 / (long double)h.w);
    h.w = rw;
    h.x = f32((long double)rw * h.x);
    h.y = f32((long double)rw * h.y);
    h.z = (long double)rw * h.z;
    const float x = h.x, y = h.y;
    if ((uint32_t)(int64_t)x < bw && (uint32_t)(int64_t)y < bh) o->onscreen = 1;   /* 0x4a59e9 / 0x4a5a16 jnb */
    const float hw = f32(fild_u32(bw >> 1));                                    /* var_904 */
    const float hh = f32(fild_u32(bh >> 1));                                    /* var_900 */
    const float dx = f32((long double)x - hw);                                  /* var_928 */
    const float dy = f32(((long double)y - hh) * hw / hh);                      /* var_924 */
    const float d = sqrt_bits((long double)dx * dx + (long double)dy * dy);     /* var_92C */
    float a = f32((1.25 - (long double)d / ((long double)hw * 1.4142135381698608)) * o->intensity);   /* var_904 */
    if (a <= 0.0f) return;                /* 0x4a5aff test ah,41h; jnp: a < 0 or a = 0 exits, unordered draws */
    if (a > 1.0f) a = 1.0f;               /* 0x4a5b10 test ah,5; jp: unordered keeps a */
    float scale = 1.0f;                                                         /* var_928 */
    const float q = f32((long double)d / fild_u32(bw >> 3));                    /* var_92C */
    if (q < 1.0f) scale = f32((1.0 - (long double)q) + 1.0);                    /* 0x4a5b44 jp: unordered keeps 1 */
    const long double ex = (long double)hw - x, ey = (long double)hh - y;
    float pt[19][2];                                                            /* var_8E8 */
    for (int j = 0; j < 19; j++) {        /* 0x4a5b74 (16, unrolled by 8), 0x4a5c91 (3) */
        const float f = f32((long double)goxx_flare_tab[j].t * 0.800000011920929 * scale);   /* dbl_52F8C8 */
        pt[j][0] = f32(f * ex + x);
        pt[j][1] = f32(f * ey + y);
    }
    if (g_rs->mode != 0x40c1u) rs_select(0x40c1u);
    set_tex0(g_imgtex[IMGTEX_FLARE]);
    rtlvert1 v[76];                                                             /* Src (var_850) */
    for (int j = 0; j < 19; j++) {        /* 0x4a5d28..0x4a5ead */
        const uint32_t c = goxx_flare_tab[j].color;
        const uint32_t col = (uint32_t)(uint8_t)(int32_t)(fild_u32(c >> 24) * a) << 24 | (c & 0xFFFFFFu);
        const float sz = goxx_flare_tab[j].size;
        const float x0 = f32((long double)pt[j][0] - sz), y0 = f32((long double)pt[j][1] - sz);
        const float y1 = f32((long double)pt[j][1] + sz), x1 = f32((long double)sz + pt[j][0]);
        const float v0 = goxx_flare_tab[j].v, v1 = f32((long double)goxx_flare_tab[j].v + 0.125);   /* dbl_52CE60 */
        rtlvert1 *t = &v[4 * j];
        t[0] = (rtlvert1){ x0, y0, 0.0f, 1.0f, col, 0.0f, v0 };
        t[1] = (rtlvert1){ x0, y1, 0.0f, 1.0f, col, 0.0f, v1 };
        t[2] = (rtlvert1){ x1, y0, 0.0f, 1.0f, col, 1.0f, v0 };
        t[3] = (rtlvert1){ x1, y1, 0.0f, 1.0f, col, 1.0f, v1 };
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;                   /* var_8EC: retail's is never written before the lock (stale stack) */
    void *dst = d3dvbuf_lock_ring(vb, 76, &start, 28 * vb->pos, 0x850);
    if (!dst) return;
    memcpy(dst, v, 0x850);
    d3dvbuf_unlock(vb);
    rs_set_indices_2();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, 76, 0, 38);
}
