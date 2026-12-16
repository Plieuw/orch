/* SPDX-License-Identifier: GPL-3.0-only */
#include "orch_engine.h"
#include <stddef.h>
#include <string.h>

static const uint32_t s_note_inc[128] = {
    796254u, /* 0 */
    843601u, /* 1 */
    893765u, /* 2 */
    946911u, /* 3 */
    1003217u, /* 4 */
    1062871u, /* 5 */
    1126073u, /* 6 */
    1193033u, /* 7 */
    1263974u, /* 8 */
    1339134u, /* 9 */
    1418763u, /* 10 */
    1503127u, /* 11 */
    1592507u, /* 12 */
    1687203u, /* 13 */
    1787529u, /* 14 */
    1893821u, /* 15 */
    2006434u, /* 16 */
    2125742u, /* 17 */
    2252146u, /* 18 */
    2386065u, /* 19 */
    2527948u, /* 20 */
    2678268u, /* 21 */
    2837526u, /* 22 */
    3006254u, /* 23 */
    3185015u, /* 24 */
    3374406u, /* 25 */
    3575058u, /* 26 */
    3787642u, /* 27 */
    4012867u, /* 28 */
    4251485u, /* 29 */
    4504291u, /* 30 */
    4772130u, /* 31 */
    5055896u, /* 32 */
    5356535u, /* 33 */
    5675051u, /* 34 */
    6012507u, /* 35 */
    6370030u, /* 36 */
    6748811u, /* 37 */
    7150117u, /* 38 */
    7575285u, /* 39 */
    8025735u, /* 40 */
    8502970u, /* 41 */
    9008582u, /* 42 */
    9544261u, /* 43 */
    10111792u, /* 44 */
    10713070u, /* 45 */
    11350103u, /* 46 */
    12025015u, /* 47 */
    12740059u, /* 48 */
    13497623u, /* 49 */
    14300233u, /* 50 */
    15150569u, /* 51 */
    16051469u, /* 52 */
    17005939u, /* 53 */
    18017165u, /* 54 */
    19088521u, /* 55 */
    20223584u, /* 56 */
    21426141u, /* 57 */
    22700205u, /* 58 */
    24050030u, /* 59 */
    25480119u, /* 60 */
    26995246u, /* 61 */
    28600467u, /* 62 */
    30301139u, /* 63 */
    32102938u, /* 64 */
    34011878u, /* 65 */
    36034330u, /* 66 */
    38177043u, /* 67 */
    40447168u, /* 68 */
    42852281u, /* 69 */
    45400411u, /* 70 */
    48100060u, /* 71 */
    50960238u, /* 72 */
    53990491u, /* 73 */
    57200933u, /* 74 */
    60602278u, /* 75 */
    64205876u, /* 76 */
    68023757u, /* 77 */
    72068660u, /* 78 */
    76354085u, /* 79 */
    80894335u, /* 80 */
    85704563u, /* 81 */
    90800821u, /* 82 */
    96200119u, /* 83 */
    101920476u, /* 84 */
    107980983u, /* 85 */
    114401866u, /* 86 */
    121204555u, /* 87 */
    128411753u, /* 88 */
    136047513u, /* 89 */
    144137319u, /* 90 */
    152708170u, /* 91 */
    161788671u, /* 92 */
    171409126u, /* 93 */
    181601643u, /* 94 */
    192400238u, /* 95 */
    203840952u, /* 96 */
    215961966u, /* 97 */
    228803732u, /* 98 */
    242409110u, /* 99 */
    256823506u, /* 100 */
    272095026u, /* 101 */
    288274639u, /* 102 */
    305416341u, /* 103 */
    323577341u, /* 104 */
    342818251u, /* 105 */
    363203285u, /* 106 */
    384800477u, /* 107 */
    407681904u, /* 108 */
    431923931u, /* 109 */
    457607465u, /* 110 */
    484818220u, /* 111 */
    513647012u, /* 112 */
    544190053u, /* 113 */
    576549277u, /* 114 */
    610832681u, /* 115 */
    647154683u, /* 116 */
    685636503u, /* 117 */
    726406571u, /* 118 */
    769600953u, /* 119 */
    815363807u, /* 120 */
    863847862u, /* 121 */
    915214929u, /* 122 */
    969636441u, /* 123 */
    1027294024u, /* 124 */
    1088380105u, /* 125 */
    1153098554u, /* 126 */
    1221665363u /* 127 */
};

static uint32_t ms_samples(uint16_t ms)
{
    uint32_t n = ((uint32_t)ms * ORCH_SAMPLE_RATE) / 1000u;
    return n ? n : 1u;
}

static int16_t sat16(int32_t x)
{
    if (x > 32767) return 32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

static int32_t mul_q15(int32_t a, int32_t b)
{
    return (a * b) >> 15;
}

static void env_begin_release(orch_engine_t *e, orch_voice_t *v)
{
    uint32_t n;
    if (!v->active || v->stage == ORCH_ENV_RELEASE) return;
    {
        uint16_t release_ms = e->part_adsr[v->part].release_ms;
        if (v->articulation == ORCH_ARTICULATION_DETACHE)
            release_ms = (uint16_t)((release_ms * 3u) / 5u);
        else if (v->articulation == ORCH_ARTICULATION_LEGATO ||
            v->ornament == ORCH_EVENT_ORNAMENT_LEGATO)
            release_ms = (uint16_t)((release_ms * 5u) / 4u);
        n = ms_samples(release_ms);
    }
    v->env_step = (v->env_level + n - 1u) / n;
    if (!v->env_step) v->env_step = 1u;
    v->stage = ORCH_ENV_RELEASE;
}

static void env_tick(orch_engine_t *e, orch_voice_t *v)
{
    const orch_adsr_t *a = &e->part_adsr[v->part];
    uint32_t target;
    if (v->stage == ORCH_ENV_ATTACK) {
        v->env_level += v->env_step;
        if (v->env_level >= 32767u) {
            v->env_level = 32767u;
            v->stage = ORCH_ENV_DECAY;
            target = (v->articulation == ORCH_ARTICULATION_PIZZICATO &&
                       v->family == ORCH_FAMILY_STRINGS) ? 0u :
                      ((uint32_t)a->sustain * 32767u / 127u);
            v->env_step = (32767u - target + ms_samples(a->decay_ms) - 1u) /
                          ms_samples(a->decay_ms);
            if (!v->env_step) v->env_step = 1u;
        }
    } else if (v->stage == ORCH_ENV_DECAY) {
        target = (v->articulation == ORCH_ARTICULATION_PIZZICATO &&
                  v->family == ORCH_FAMILY_STRINGS) ? 0u :
                 ((uint32_t)a->sustain * 32767u / 127u);
        if (v->env_level <= target + v->env_step) {
            v->env_level = target;
            if ((v->family == ORCH_FAMILY_PERCUSSION ||
                 v->family == ORCH_FAMILY_CONTINUO ||
                 v->articulation == ORCH_ARTICULATION_PIZZICATO) && target == 0u) {
                v->stage = ORCH_ENV_OFF;
                v->active = 0u;
            } else {
                v->stage = ORCH_ENV_SUSTAIN;
            }
        } else {
            v->env_level -= v->env_step;
        }
    } else if (v->stage == ORCH_ENV_RELEASE) {
        if (v->env_level <= v->env_step) {
            v->env_level = 0u;
            v->stage = ORCH_ENV_OFF;
            v->active = 0u;
        } else {
            v->env_level -= v->env_step;
        }
    }
}

static int16_t triangle(uint32_t phase)
{
    uint16_t p = (uint16_t)(phase >> 16);
    int32_t x = (p < 32768u) ? ((int32_t)p * 2 - 32768) :
                              (98303 - (int32_t)p * 2);
    return (int16_t)x;
}

static int16_t saw(uint32_t phase)
{
    return (int16_t)(phase >> 16);
}

/* Dual shared percussion wavetable: tonal body + decorrelated noise bed.
   Both are read by index; no per-sample PRNG or noise filter is required. */
/* Bowed-string contact table: asymmetric stick/slip cycle with a rounded
   return stroke. It is phase-locked to the string, not an independent noise
   source. CC2 shifts the read position (bow contact) and blend (bow pressure). */
/* Family-specific second-scan contours. Each is shared by all voices. */
static const int16_t s_scan_strings[64] = {
-24500,-19000,-12500,-6500,-1000,4200,8800,12600,15700,18100,19800,21000,21800,22200,22100,21600,
20700,19500,18000,16300,14400,12400,10400,8400,6500,4700,3000,1500,0,-1400,-2700,-3900,
-5000,-6000,-6900,-7700,-8400,-9000,-9500,-9900,-10200,-10400,-10500,-10500,-10400,-10200,-9900,-9500,
-9000,-8400,-7700,-6900,-6000,-5000,-3900,-2700,-1500,100,1800,3700,5900,8500,11800,16000};
static const int16_t s_scan_woodwind[64] = {
-18000,-15500,-12500,-9000,-5200,-1800,1200,3800,5900,7600,9000,10100,11000,11800,12500,13200,
14000,15000,16300,18000,20200,22500,24500,26000,26800,27000,26500,25000,22500,19000,14500,9000,
3500,-1500,-5500,-8500,-10800,-12500,-13700,-14500,-15100,-15700,-16400,-17200,-18100,-19000,-19800,-20300,
-20500,-20200,-19500,-18400,-16800,-14800,-12400,-9800,-7000,-4200,-1500,900,3000,4800,6200,7600};
static const int16_t s_scan_brass[64] = {
-26000,-25000,-23000,-20000,-16000,-11000,-5000,1000,7000,13000,18000,22000,25000,27000,28000,28200,
28000,27000,25000,22000,18000,13000,7000,1000,-5000,-11000,-16000,-20000,-23000,-25000,-26000,-26200,
-26000,-25000,-23000,-20000,-16000,-11000,-5000,1000,7000,13000,18000,22000,25000,27000,28000,28200,
28000,27000,25000,22000,18000,13000,7000,1000,-5000,-11000,-16000,-20000,-23000,-25000,-26000,-26200};
static const int16_t s_scan_pluck[64] = {
30000,26000,21000,15500,10000,5000,1000,-2500,-5500,-8000,-10000,-11500,-12500,-13200,-13700,-14000,
-14200,-14300,-14300,-14200,-14000,-13700,-13300,-12800,-12200,-11500,-10800,-10000,-9200,-8400,-7600,-6800,
-6000,-5300,-4600,-4000,-3450,-2950,-2500,-2100,-1750,-1450,-1200,-950,-750,-550,-400,-250,
-100,0,100,200,300,400,500,600,700,800,900,1000,1100,1200,1300,1400};

static const int16_t s_percussion_body[32] = {
     0,  15124,  24576,  27245,  24576,  19660,  13107,  6553,
     0,  -6553, -13107, -19660, -24576, -27245, -24576, -15124,
     0,  10000,  16384,  18000,  16384,  12000,  7000,  3000,
     0,  -3000,  -7000, -12000, -16384, -18000, -16384, -10000
};
static const int16_t s_percussion_noise[64] = {
    -18342, 2711, 14220, -29601, 1188, 22004, -9211, 30112,
    -25501, 10333, -4420, 18990, 27551, -14102, 6201, -31220,
    16004, -7731, 29011, -20122, 4110, -11990, 23880, -2811,
    -30102, 13221, 774, 25110, -16001, 1982, -22041, 28701,
    9021, -27110, 17702, -6110, 31001, -14022, 5111, -18881,
    24002, -3221, -10111, 28190, -21102, 7110, -29001, 15501,
    -5501, 22110, -17770, 3002, 26701, -25011, 11102, -9001,
    19551, -30011, 8110, 16661, -12001, 25502, -19002, 4331
};

static int16_t percussion_sample(orch_voice_t *v)
{
    uint32_t ni;
    int32_t body;
    int32_t noise;
    int32_t y;
    body = s_percussion_body[v->phase >> 27];
    y = (body * (int32_t)v->percussion_body) / 127;
    if (v->percussion_noise) {
        ni = ((v->noise_phase >> 26) + (v->percussion_brightness >> 4)) & 63u;
        noise = s_percussion_noise[ni];
        y += (noise * (int32_t)v->percussion_noise) / 127;
        v->noise_phase += 0x6d2b79f5u;
    }
    v->phase += v->phase_inc;
    return sat16(y);
}

/* Select a family contour; phase increments are prepared at note-on. */
static int16_t excitation_scan(orch_voice_t *v)
{
    const int16_t *table;
    uint32_t scan = v->noise_phase >> 26;
    uint32_t cc = v->breath;
    uint32_t attack = v->velocity >> 4;
    uint32_t index;
    if (v->articulation == ORCH_ARTICULATION_PIZZICATO &&
        v->tone_model == ORCH_TONE_BOWED) {
        table = s_scan_pluck;
        index = (scan * 9u + 3u + (cc >> 2) + attack) & 63u;
    } else switch ((orch_tone_model_t)v->tone_model) {
    case ORCH_TONE_BOWED:
        table = s_scan_strings; index = (scan + (cc >> 1) + attack) & 63u; break;
    case ORCH_TONE_FLUTE:
        table = s_scan_woodwind; index = (scan * 3u + 11u + (cc >> 2) + attack) & 63u; break;
    case ORCH_TONE_REED:
        table = s_scan_woodwind; index = (scan * 5u + 7u + (cc >> 2) + attack) & 63u; break;
    case ORCH_TONE_BRASS:
        table = s_scan_brass; index = (scan * 7u + 19u + (cc >> 3) + attack) & 63u; break;
    case ORCH_TONE_HARP:
        table = s_scan_pluck; index = (scan * 9u + 3u + (cc >> 2) + attack) & 63u; break;
    case ORCH_TONE_HARPSICHORD:
    default:
        table = s_scan_pluck; index = (scan * 11u + 23u + (cc >> 3) + attack) & 63u; break;
    }
    if (v->articulation == ORCH_ARTICULATION_TREMOLO ||
        v->ornament == ORCH_EVENT_ORNAMENT_TREMOLO)
        index = (index + ((v->phase >> 27) & 7u)) & 63u;
    v->noise_phase += v->scan_phase_inc;
    return table[index];
}

static int16_t voice_sample(orch_voice_t *v)
{
    int32_t tri = triangle(v->phase);
    int32_t sw = saw(v->phase);
    int32_t pulse = (v->phase & 0x80000000u) ? 24575 : -24576;
    int32_t n, y;
    int32_t energy = v->breath;
    if (v->tone_model == ORCH_TONE_PERCUSSION)
        return percussion_sample(v);
    n = excitation_scan(v);
    if (v->articulation == ORCH_ARTICULATION_MARCATO &&
        v->stage == ORCH_ENV_ATTACK) n = sat16((int32_t)n * 5 / 4);
    switch ((orch_tone_model_t)v->tone_model) {
    case ORCH_TONE_BOWED: {
        int32_t contact_mix = 8 + (energy * 26) / 127 +
                             ((int32_t)v->velocity * 12) / 127;
        if (v->articulation == ORCH_ARTICULATION_MARCATO &&
            v->stage == ORCH_ENV_ATTACK) contact_mix += 12;
        if (v->articulation == ORCH_ARTICULATION_PIZZICATO) {
            y = (tri * 2 + sw) / 3;
            y = (y * 3 + n * 2) / 5;
        } else {
            y = (tri * 3 + sw * 2) / 5;
            y = (y * (127 - contact_mix) + n * contact_mix) / 127;
        }
        break;
    }
    case ORCH_TONE_FLUTE:
        y = (tri * 4 + sw) / 5 + ((n * energy) >> 13);
        break;
    case ORCH_TONE_REED:
        y = (tri * 2 + sw * 3) / 5 + ((n * energy) >> 12);
        break;
    case ORCH_TONE_BRASS:
        y = (pulse * 2 + sw * 3) / 5 + ((n * energy) >> 13);
        break;
    case ORCH_TONE_HARP:
        y = (tri * 2 + sw) / 3 + ((n * energy) >> 11);
        break;
    case ORCH_TONE_HARPSICHORD:
        y = (pulse + sw * 2 + tri) / 4 + ((n * energy) >> 13);
        break;
    default:
        y = (tri + n) / 2;
        break;
    }
    v->phase += v->phase_inc;
    return sat16(y);
}

void orch_engine_init(orch_engine_t *e)
{
    uint8_t i;
    if (!e) return;
    memset(e, 0, sizeof(*e));
    e->adsr[ORCH_FAMILY_STRINGS].attack_ms = 35u;
    e->adsr[ORCH_FAMILY_STRINGS].decay_ms = 180u;
    e->adsr[ORCH_FAMILY_STRINGS].sustain = 105u;
    e->adsr[ORCH_FAMILY_STRINGS].release_ms = 260u;
    e->adsr[ORCH_FAMILY_WOODWINDS].attack_ms = 12u;
    e->adsr[ORCH_FAMILY_WOODWINDS].decay_ms = 90u;
    e->adsr[ORCH_FAMILY_WOODWINDS].sustain = 112u;
    e->adsr[ORCH_FAMILY_WOODWINDS].release_ms = 140u;
    e->adsr[ORCH_FAMILY_BRASS].attack_ms = 24u;
    e->adsr[ORCH_FAMILY_BRASS].decay_ms = 120u;
    e->adsr[ORCH_FAMILY_BRASS].sustain = 118u;
    e->adsr[ORCH_FAMILY_BRASS].release_ms = 190u;
    e->adsr[ORCH_FAMILY_CONTINUO].attack_ms = 2u;
    e->adsr[ORCH_FAMILY_CONTINUO].decay_ms = 360u;
    e->adsr[ORCH_FAMILY_CONTINUO].sustain = 0u;
    e->adsr[ORCH_FAMILY_CONTINUO].release_ms = 600u;
    e->adsr[ORCH_FAMILY_PERCUSSION].attack_ms = 1u;
    e->adsr[ORCH_FAMILY_PERCUSSION].decay_ms = 220u;
    e->adsr[ORCH_FAMILY_PERCUSSION].sustain = 0u;
    e->adsr[ORCH_FAMILY_PERCUSSION].release_ms = 35u;
    for (i = 0u; i < ORCH_MAX_PARTS; ++i) {
        e->part_adsr[i] = e->adsr[ORCH_FAMILY_STRINGS];
        e->part_family[i] = ORCH_FAMILY_STRINGS;
        e->part_tone_model[i] = ORCH_TONE_BOWED;
        e->part_expression[i] = 127u;
        e->part_breath[i] = 96u;
        e->part_pan[i] = (uint8_t)(16u + (i * 95u) / (ORCH_MAX_PARTS - 1u));
    }
}

void orch_engine_set_adsr(orch_engine_t *e, orch_family_t family,
                          const orch_adsr_t *adsr)
{
    if (!e || !adsr || family >= ORCH_FAMILY_COUNT) return;
    e->adsr[family] = *adsr;
    if (!e->adsr[family].attack_ms) e->adsr[family].attack_ms = 1u;
    if (!e->adsr[family].decay_ms) e->adsr[family].decay_ms = 1u;
    if (!e->adsr[family].release_ms) e->adsr[family].release_ms = 1u;
}

void orch_engine_set_part_pan(orch_engine_t *e, uint8_t part, uint8_t pan)
{
    uint8_t i;
    if (!e || part >= ORCH_MAX_PARTS) return;
    e->part_pan[part] = pan > 127u ? 127u : pan;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        if (e->voices[i].active && e->voices[i].part == part)
            e->voices[i].pan = e->part_pan[part];
}

static void configure_scan_phase(orch_voice_t *v)
{
    switch ((orch_tone_model_t)v->tone_model) {
    case ORCH_TONE_BOWED: v->scan_phase_inc = (v->phase_inc >> 1) + (v->phase_inc >> 3); break;
    case ORCH_TONE_FLUTE: v->scan_phase_inc = (v->phase_inc >> 2) + (v->phase_inc >> 4); break;
    case ORCH_TONE_REED: v->scan_phase_inc = v->phase_inc - (v->phase_inc >> 3); break;
    case ORCH_TONE_BRASS: v->scan_phase_inc = v->phase_inc + (v->phase_inc >> 2); break;
    case ORCH_TONE_HARP: v->scan_phase_inc = (v->phase_inc << 1) - (v->phase_inc >> 2); break;
    case ORCH_TONE_HARPSICHORD: v->scan_phase_inc = v->phase_inc + (v->phase_inc >> 1); break;
    default: v->scan_phase_inc = v->phase_inc; break;
    }
    if (v->articulation == ORCH_ARTICULATION_LEGATO ||
        v->ornament == ORCH_EVENT_ORNAMENT_LEGATO)
        v->scan_phase_inc -= (v->scan_phase_inc >> 3);
    else if (v->articulation == ORCH_ARTICULATION_MARCATO)
        v->scan_phase_inc += (v->scan_phase_inc >> 2);
    else if (v->articulation == ORCH_ARTICULATION_PIZZICATO &&
             v->tone_model == ORCH_TONE_BOWED)
        v->scan_phase_inc += (v->scan_phase_inc >> 1);
    /* Velocity is also an excitation gesture: soft notes scan more slowly,
       strong notes move the second contour faster. Precomputed once per note. */
    v->scan_phase_inc = (uint32_t)(((uint64_t)v->scan_phase_inc *
        (160u + ((uint32_t)v->velocity * 128u) / 127u)) >> 8);
}

void orch_engine_set_part_articulation(orch_engine_t *e, uint8_t part,
                                       orch_articulation_t articulation)
{
    uint8_t i;
    if (!e || part >= ORCH_MAX_PARTS || articulation >= ORCH_ARTICULATION_COUNT)
        return;
    e->part_articulation[part] = (uint8_t)articulation;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
        orch_voice_t *v = &e->voices[i];
        if (v->active && v->part == part) {
            v->articulation = (uint8_t)articulation;
            v->ornament = event->ornament;
            configure_scan_phase(v);
            if (articulation == ORCH_ARTICULATION_PIZZICATO &&
                v->family == ORCH_FAMILY_STRINGS && v->stage == ORCH_ENV_SUSTAIN) {
                uint32_t n = ms_samples(e->part_adsr[part].decay_ms);
                v->env_step = (v->env_level + n - 1u) / n;
                if (!v->env_step) v->env_step = 1u;
                v->stage = ORCH_ENV_DECAY;
            }
        }
    }
}

int orch_engine_note_on_tone(orch_engine_t *e, uint32_t note_id, uint8_t pitch,
                             uint8_t velocity, uint8_t part, orch_family_t family,
                             orch_tone_model_t tone)
{
    uint8_t i, slot = ORCH_MAX_VOICES;
    uint32_t oldest = 0xffffffffu;
    orch_voice_t *v;
    if (!e || !note_id || pitch > 127u || part >= ORCH_MAX_PARTS ||
        family >= ORCH_FAMILY_COUNT || tone >= ORCH_TONE_COUNT || !velocity) return 0;
    if (velocity > 127u) velocity = 127u;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
        if (!e->voices[i].active) { slot = i; break; }
        if (e->voices[i].stage == ORCH_ENV_RELEASE &&
            e->voices[i].age < oldest) {
            oldest = e->voices[i].age;
            slot = i;
        }
    }
    if (slot == ORCH_MAX_VOICES) {
        oldest = 0xffffffffu;
        for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
            if (e->voices[i].age < oldest) {
                oldest = e->voices[i].age;
                slot = i;
            }
        }
        e->voice_steals++;
    }
    if (slot == ORCH_MAX_VOICES) {
        e->rejected_notes++;
        return 0;
    }
    v = &e->voices[slot];
    memset(v, 0, sizeof(*v));
    v->note_id = note_id;
    v->pitch = pitch;
    v->velocity = velocity;
    v->part = part;
    if (e->part_family[part] != (uint8_t)family) {
        e->part_family[part] = (uint8_t)family;
        e->part_adsr[part] = e->adsr[family];
    }
    v->family = (uint8_t)family;
    v->tone_model = (uint8_t)tone;
    v->phase_inc = s_note_inc[pitch];
    v->noise = 0x9e3779b9u ^ note_id ^ ((uint32_t)pitch << 16);
    v->noise_phase = 0x7f4a7c15u ^ (note_id * 0x9e3779b9u) ^ ((uint32_t)pitch << 20);
    v->articulation = e->part_articulation[part];
    configure_scan_phase(v);
    v->age = ++e->age_counter;
    v->pan = e->part_pan[part];
    v->expression = e->part_expression[part];
    v->breath = e->part_breath[part];
    v->env_level = 0u;
    v->env_step = (32767u + ms_samples(e->part_adsr[part].attack_ms) - 1u) /
                  ms_samples(e->part_adsr[part].attack_ms);
    if (!v->env_step) v->env_step = 1u;
    v->stage = ORCH_ENV_ATTACK;
    v->active = 1u;
    return 1;
}

int orch_engine_note_on(orch_engine_t *e, uint32_t note_id, uint8_t pitch,
                        uint8_t velocity, uint8_t part, orch_family_t family)
{
    orch_tone_model_t tone;
    switch (family) {
    case ORCH_FAMILY_STRINGS: tone = ORCH_TONE_BOWED; break;
    case ORCH_FAMILY_WOODWINDS: tone = ORCH_TONE_REED; break;
    case ORCH_FAMILY_BRASS: tone = ORCH_TONE_BRASS; break;
    case ORCH_FAMILY_CONTINUO: tone = ORCH_TONE_HARP; break;
    case ORCH_FAMILY_PERCUSSION: tone = ORCH_TONE_PERCUSSION; break;
    default: return 0;
    }
    return orch_engine_note_on_tone(e, note_id, pitch, velocity, part, family, tone);
}

int orch_engine_note_on_percussion(orch_engine_t *e, uint32_t note_id,
                                   uint8_t pitch, uint8_t velocity, uint8_t part,
                                   uint8_t body, uint8_t noise, uint8_t brightness)
{
    uint8_t i;
    if (body > 127u || noise > 127u || brightness > 127u) return 0;
    if (!orch_engine_note_on_tone(e, note_id, pitch, velocity, part,
                                  ORCH_FAMILY_PERCUSSION, ORCH_TONE_PERCUSSION))
        return 0;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
        orch_voice_t *v = &e->voices[i];
        if (v->active && v->note_id == note_id) {
            v->percussion_body = body;
            v->percussion_noise = noise;
            v->percussion_brightness = brightness;
            v->noise_phase = 0x9e3779b9u ^ note_id ^ ((uint32_t)pitch << 16);
            return 1;
        }
    }
    return 0;
}

void orch_engine_note_off(orch_engine_t *e, uint32_t note_id)
{
    uint8_t i;
    if (!e || !note_id) return;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        if (e->voices[i].active && e->voices[i].note_id == note_id)
            env_begin_release(e, &e->voices[i]);
}

int orch_engine_apply_event(orch_engine_t *e, const orch_event_t *event)
{
    orch_articulation_t articulation;
    uint8_t part, i;
    int accepted;
    if (!e || !event || event->part >= ORCH_MAX_PARTS) return 0;
    part = event->part;
    if (event->type == ORCH_EVENT_NOTE_OFF) {
        orch_engine_note_off(e, event->note_id);
        return 1;
    }
    if (event->type != ORCH_EVENT_NOTE_ON || !event->note_id) return 0;
    /* NONE and TRILL preserve the part's chosen articulation. A trill is
       already represented by alternating pitches in its generated events. */
    articulation = (orch_articulation_t)e->part_articulation[part];
    switch ((orch_event_articulation_t)event->articulation) {
    case ORCH_EVENT_ARTIC_LEGATO: articulation = ORCH_ARTICULATION_LEGATO; break;
    case ORCH_EVENT_ARTIC_DETACHE: articulation = ORCH_ARTICULATION_DETACHE; break;
    case ORCH_EVENT_ARTIC_MARCATO: articulation = ORCH_ARTICULATION_MARCATO; break;
    case ORCH_EVENT_ARTIC_TREMOLO: articulation = ORCH_ARTICULATION_TREMOLO; break;
    case ORCH_EVENT_ARTIC_PIZZICATO: articulation = ORCH_ARTICULATION_PIZZICATO; break;
    case ORCH_EVENT_ARTIC_TRILL:
    case ORCH_EVENT_ARTIC_NONE:
    default:
        if (event->articulation == ORCH_EVENT_ARTIC_NONE &&
            event->ornament == ORCH_EVENT_ORNAMENT_TREMOLO)
            articulation = ORCH_ARTICULATION_TREMOLO;
        break;
    }
    accepted = orch_engine_note_on_tone(e, event->note_id, event->pitch,
        event->velocity, part, (orch_family_t)e->part_family[part],
        (orch_tone_model_t)e->part_tone_model[part]);
    if (!accepted) return 0;
    /* Event articulations belong to this note, not every currently sounding
       note in the same part. This preserves independent overlapping gates. */
    for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
        orch_voice_t *v = &e->voices[i];
        if (v->active && v->note_id == event->note_id) {
            v->articulation = (uint8_t)articulation;
            configure_scan_phase(v);
            break;
        }
    }
    return 1;
}

void orch_engine_control_change(orch_engine_t *e, uint8_t part,
                                uint8_t controller, uint8_t value)
{
    uint8_t i;
    if (!e || part >= ORCH_MAX_PARTS) return;
    if (controller == 11u) e->part_expression[part] = value;
    else if (controller == 2u) e->part_breath[part] = value;
    else return;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
        orch_voice_t *v = &e->voices[i];
        if (v->active && v->part == part) {
            if (controller == 11u) v->expression = value;
            else v->breath = value;
        }
    }
}

void orch_engine_all_notes_off(orch_engine_t *e, uint8_t part)
{
    uint8_t i;
    if (!e) return;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        if (e->voices[i].active &&
            (part >= ORCH_MAX_PARTS || e->voices[i].part == part))
            env_begin_release(e, &e->voices[i]);
}

void orch_engine_render(orch_engine_t *e, int16_t *out, uint16_t frames)
{
    uint16_t f;
    uint8_t i;
    if (!e || !out) return;
    for (f = 0u; f < frames; ++f) {
        int32_t left = 0, right = 0;
        for (i = 0u; i < ORCH_MAX_VOICES; ++i) {
            orch_voice_t *v = &e->voices[i];
            int32_t s, gain, lpan, rpan;
            if (!v->active) continue;
            s = voice_sample(v);
            env_tick(e, v);
            if (!v->active) continue;
            gain = (int32_t)v->env_level;
            gain = mul_q15(gain, (int32_t)v->velocity * 258);
            gain = mul_q15(gain, (int32_t)v->expression * 258);
            s = mul_q15(s, gain);
            lpan = (127 - v->pan) * 258;
            rpan = v->pan * 258;
            left += mul_q15(s, lpan);
            right += mul_q15(s, rpan);
        }
        out[(uint32_t)f * 2u] = sat16(left);
        out[(uint32_t)f * 2u + 1u] = sat16(right);
    }
}

uint8_t orch_engine_active_voices(const orch_engine_t *e)
{
    uint8_t i, n = 0u;
    if (!e) return 0u;
    for (i = 0u; i < ORCH_MAX_VOICES; ++i)
        if (e->voices[i].active) ++n;
    return n;
}
