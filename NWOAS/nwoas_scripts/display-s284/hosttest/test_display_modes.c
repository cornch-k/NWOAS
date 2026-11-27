/* NWOAS S284 host test: nwoas_display_modes.h (mode table, timings, fit, EDID).
 *   cc -std=gnu11 -Wall -Wextra -I<g284A src> test_display_modes.c -o t && ./t
 * Input: the 45 timing modes DCP reported on 2026-11-27 (logs/agxmed1g-s249-20261127-091813
 * .JLoVYa.vuart lines 948-959).  The log prints Hz with two decimals, not DCP's 16.16 word;
 * fps here = round(Hz * 65536) of the exact nominal rate, which is what the table keys on. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "nwoas_display_modes.h"

static int fails, passes;
#define CHECK(c, ...)                                                                          \
    do {                                                                                       \
        if (c) {                                                                               \
            passes++;                                                                          \
        } else {                                                                               \
            fails++;                                                                           \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                        \
            printf(__VA_ARGS__);                                                               \
            printf("\n");                                                                      \
        }                                                                                      \
    } while (0)

static uint32_t fx(double hz)
{
    return (uint32_t)llround(hz * 65536.0);
}

/* nominal rates behind the two-decimal log values */
#define R60 60.0
#define R5994 (60000.0 / 1001.0)
#define R50 50.0
#define R30 30.0
#define R2997 (30000.0 / 1001.0)
#define R25 25.0
#define R24 24.0
#define R2398 (24000.0 / 1001.0)
#define R5995 59.951

static const struct {
    uint32_t w, h;
    double hz;
} log1127[45] = {
    {720, 480, R5994},   {720, 480, R60},     {1280, 720, R5994},  {1280, 720, R60},
    {720, 576, R50},     {1280, 720, R50},    {1920, 1080, R5994}, {1920, 1080, R60},
    {1920, 1080, R50},   {3840, 2160, R2398}, {3840, 2160, R24},   {3840, 2160, R25},
    {3840, 2160, R2997}, {3840, 2160, R30},   {3840, 2160, R50},   {3840, 2160, R5994},
    {3840, 2160, R60},   {800, 600, R60},     {640, 480, R60},     {1024, 768, R60},
    {1280, 1024, R60},   {1280, 720, R60},    {1600, 900, R60},    {1920, 1080, R60},
    {1280, 800, R60},    {3840, 2160, R60},   {3840, 2160, R30},   {3840, 2160, R2997},
    {3840, 2160, R25},   {3840, 2160, R2398}, {3840, 2160, R24},   {1920, 1080, R5994},
    {1920, 1080, R2997}, {1920, 1080, R30},   {1920, 1080, R2398}, {1920, 1080, R24},
    {1920, 1080, R50},   {720, 576, R50},     {720, 480, R5994},   {720, 480, R60},
    {1280, 720, R5994},  {640, 480, R5994},   {3840, 2160, R5994}, {3840, 2160, R50},
    {2560, 1440, R5995},
};

#define POOL_952 UINT64_C(0x3b800000)

static const struct nwoas_dmode *get(const struct nwoas_dmode_table *t, uint32_t w, uint32_t h,
                                     double hz)
{
    int i = nwoas_dmode_find(t, w, h, fx(hz));
    return i < 0 ? NULL : &t->modes[i];
}

static void dtd_decode(const uint8_t *d, uint32_t *pclk10, uint32_t *ha, uint32_t *hb, uint32_t *va,
                       uint32_t *vb)
{
    *pclk10 = d[0] | d[1] << 8;
    *ha = d[2] | (d[4] >> 4) << 8;
    *hb = d[3] | (d[4] & 15) << 8;
    *va = d[5] | (d[7] >> 4) << 8;
    *vb = d[6] | (d[7] & 15) << 8;
}

static uint8_t sum(const uint8_t *b)
{
    uint8_t s = 0;
    for (int i = 0; i < 128; i++)
        s = (uint8_t)(s + b[i]);
    return s;
}

int main(void)
{
    struct nwoas_dmode_raw raw[45];
    struct nwoas_dmode_table t;
    const struct nwoas_dmode *m;
    uint8_t e[256];

    for (int i = 0; i < 45; i++)
        raw[i] = (struct nwoas_dmode_raw){1, log1127[i].w, log1127[i].h, fx(log1127[i].hz)};

    /* ---- table ---- */
    uint32_t n = nwoas_dmode_table_build(raw, 45, POOL_952, false, &t);
    /* unique (w,h,rate): 720x480 x2, 1280x720 x3, 720x576, 1920x1080 x7, 3840x2160 x8,
     * 800x600, 640x480 x2, 1024x768, 1280x1024, 1600x900, 1280x800, 2560x1440 = 29 */
    CHECK(n == 29, "unique modes %u (want 29)", n);
    uint32_t settable = 0;
    for (uint32_t i = 0; i < t.count; i++)
        settable += !!(t.modes[i].flags & NWOAS_DMODE_F_SETTABLE);
    CHECK(settable == 5, "settable %u (want 2160p 60/59.94, 1440p 59.95, 1080p 60/59.94 = 5)",
          settable);
    CHECK(t.modes[0].width == 3840 && t.modes[0].height == 2160 && t.modes[0].fps == fx(R60),
          "first = 3840x2160@60 (got %ux%u fps %#x)", t.modes[0].width, t.modes[0].height,
          t.modes[0].fps);
    CHECK(!(t.modes[0].flags & NWOAS_DMODE_F_PREFERRED), "default: 4K60 not preferred");
    uint32_t npref = 0;
    for (uint32_t i = 0; i < t.count; i++)
        npref += !!(t.modes[i].flags & NWOAS_DMODE_F_PREFERRED);
    CHECK(npref == 1, "one preferred (%u)", npref);
    m = get(&t, 1920, 1080, R60);
    CHECK(m && (m->flags & NWOAS_DMODE_F_PREFERRED), "default: 1920x1080@60 preferred");
    {
        struct nwoas_dmode_table tl;
        nwoas_dmode_table_build(raw, 45, POOL_952, true, &tl);
        npref = 0;
        for (uint32_t i = 0; i < tl.count; i++)
            npref += !!(tl.modes[i].flags & NWOAS_DMODE_F_PREFERRED);
        CHECK(npref == 1 && (tl.modes[0].flags & NWOAS_DMODE_F_PREFERRED),
              "largest_preferred: 4K60 preferred, only it");
        struct nwoas_dmode_raw r3[2] = {{1, 2560, 1440, fx(R5995)}, {1, 1280, 720, fx(60)}};
        nwoas_dmode_table_build(r3, 2, POOL_952, false, &tl);
        CHECK(tl.modes[0].flags & NWOAS_DMODE_F_PREFERRED, "no 1080p60: first settable preferred");
    }
    for (uint32_t i = 1; i < t.count; i++)
        CHECK(!nwoas_dmode_before(&t.modes[i], &t.modes[i - 1]), "sorted at %u", i);

    m = get(&t, 3840, 2160, R60);
    CHECK(m && m->htotal == 4400 && m->vtotal == 2250 && m->pclk_khz == 594000 && m->t.vic == 97 &&
              !(m->flags & NWOAS_DMODE_F_GUESSED),
          "2160p60 timing");
    m = get(&t, 3840, 2160, R5994);
    CHECK(m && m->pclk_khz == 593407 && m->t.vic == 97, "2160p59.94 pclk %u", m ? m->pclk_khz : 0);
    m = get(&t, 3840, 2160, R24);
    CHECK(m && m->htotal == 5500 && m->pclk_khz == 297000 && m->t.vic == 93 &&
              !(m->flags & NWOAS_DMODE_F_SETTABLE),
          "2160p24 timing, not settable (latch is one 60 Hz frame)");
    m = get(&t, 3840, 2160, R50);
    CHECK(m && m->htotal == 5280 && m->pclk_khz == 594000 && m->t.vic == 96 &&
              !(m->flags & NWOAS_DMODE_F_SETTABLE),
          "2160p50 timing, not settable");
    m = get(&t, 1920, 1080, R30);
    CHECK(m && !(m->flags & NWOAS_DMODE_F_SETTABLE), "1080p30 not settable");
    m = get(&t, 1920, 1080, R60);
    CHECK(m && m->htotal == 2200 && m->vtotal == 1125 && m->pclk_khz == 148500 && m->t.vic == 16 &&
              (m->flags & NWOAS_DMODE_F_DEFAULT) && (m->flags & NWOAS_DMODE_F_SETTABLE) &&
              ((m->flags >> 8) & 0xff) == 16 && (m->flags & NWOAS_DMODE_F_CEA),
          "1080p60 = CEA-861 VIC 16, default, settable (flags %#x)", m ? m->flags : 0);
    CHECK(m && m->htotal - 1920 == 280 && m->vtotal - 1080 == 45,
          "1080p60 blanking = the KMD's 280 x 45 (display.c ADMISSION_PANEL_HBLANK/VBLANK)");
    m = get(&t, 1920, 1080, R5994);
    CHECK(m && m->pclk_khz == 148352 && !(m->flags & NWOAS_DMODE_F_DEFAULT), "1080p59.94");
    m = get(&t, 2560, 1440, R5995);
    CHECK(m && m->htotal == 2720 && m->vtotal == 1481 && m->pclk_khz == 241500 && !m->t.vic &&
              (m->flags & NWOAS_DMODE_F_SETTABLE),
          "1440p CVT-RB");
    m = get(&t, 1280, 720, R60);
    CHECK(m && !(m->flags & NWOAS_DMODE_F_SETTABLE) && m->t.vic == 4, "720p not settable");
    m = get(&t, 1600, 900, R60);
    CHECK(m && !(m->flags & NWOAS_DMODE_F_SETTABLE), "1600x900 not settable");
    {
        struct nwoas_dmode_timing g;
        nwoas_dmode_timing(1920, 1200, fx(60), &g); /* not in the table: estimate */
        double pclk = g.pclk_khz;
        CHECK(g.guessed && fabs(pclk - 154000) / 154000 < 0.03,
              "1920x1200@60 estimate %u kHz (CVT-RB 154000)", g.pclk_khz);
        nwoas_dmode_timing(5120, 2880, fx(60), &g);
        CHECK(g.guessed && g.pclk_khz > 900000, "5K estimate %u", g.pclk_khz);
    }
    /* settable rules */
    CHECK(!nwoas_dmode_settable(3840, 2160, fx(60), 0x7e9000u * 3), "4K needs 4 surfaces in pool");
    CHECK(nwoas_dmode_settable(3840, 2160, fx(60), UINT64_C(33177600) * 4), "4K x4 fits exactly");
    CHECK(nwoas_dmode_surface_bytes(3840, 2160) == 33177600u, "4K BGRA8888 = 33,177,600 B");
    CHECK(!nwoas_dmode_settable(1920, 1080, fx(75), POOL_952), "75 Hz not settable");
    CHECK(!nwoas_dmode_settable(1920, 1080, fx(R50), POOL_952), "50 Hz no");
    CHECK(nwoas_dmode_settable(1920, 1080, fx(R5994), POOL_952) &&
              nwoas_dmode_settable(2560, 1440, fx(R5995), POOL_952),
          "59.94 / 59.95 yes");
    CHECK(!nwoas_dmode_settable(4112, 2160, fx(30), POOL_952), "wider than 4096 no");
    CHECK(!nwoas_dmode_settable(1928, 1080, fx(60), POOL_952), "width %% 16 no");
    /* duplicates / invalid / overflow */
    {
        struct nwoas_dmode_raw r2[3] = {{0, 3840, 2160, fx(60)}, {1, 0, 1080, fx(60)},
                                        {1, 1920, 1080, 0}};
        CHECK(nwoas_dmode_table_build(r2, 3, POOL_952, false, &t) == 0, "invalid entries dropped");
        struct nwoas_dmode_raw many[64];
        for (int i = 0; i < 64; i++)
            many[i] = (struct nwoas_dmode_raw){1, 640 + 16u * (uint32_t)i, 480, fx(60)};
        CHECK(nwoas_dmode_table_build(many, 64, POOL_952, false, &t) == NWOAS_DMODE_MAX, "capped at 32");
        CHECK(t.modes[0].width == 640 + 16 * 63 && t.modes[31].width == 640 + 16 * 32,
              "cap keeps the largest");
    }
    nwoas_dmode_table_build(raw, 45, POOL_952, false, &t);
    {
        struct nwoas_dmode_table t2;
        struct nwoas_dmode_raw rev[45];
        for (int i = 0; i < 45; i++)
            rev[i] = raw[44 - i];
        nwoas_dmode_table_build(rev, 45, POOL_952, false, &t2);
        CHECK(nwoas_dmode_table_equal(&t, &t2), "table independent of DCP order");
        nwoas_dmode_mark_current(&t2, 1920, 1080, fx(60));
        CHECK(!nwoas_dmode_table_equal(&t, &t2), "CURRENT flag is compared");
        m = get(&t2, 1920, 1080, R60);
        CHECK(m && (m->flags & NWOAS_DMODE_F_CURRENT), "mark current");
    }

    /* ---- fit ---- */
    {
        struct nwoas_dmode_rect one = {0, 0, 0, 0}, out;
        struct nwoas_dmode_rect box = {240, 0, 1440, 1080}, full = {0, 0, 1920, 1080};
        /* g283A: panel never changes -> every case keeps what it had */
        CHECK(nwoas_dmode_fit(1920, 1080, &one, 1920, 1080, 1920, 1080, 1920, 1080, &out) ==
                      NWOAS_DMODE_PICK_SOURCE &&
                  out.w == 0,
              "1080 surface 1:1 on unchanged 1080 panel");
        CHECK(nwoas_dmode_fit(1024, 768, &box, 1920, 1080, 1920, 1080, 1920, 1080, &out) ==
                      NWOAS_DMODE_PICK_SOURCE &&
                  out.x == 240 && out.w == 1440 && out.h == 1080,
              "pillarbox kept on unchanged panel");
        CHECK(nwoas_dmode_fit(1280, 720, &full, 1920, 1080, 1920, 1080, 1920, 1080, &out) ==
                      NWOAS_DMODE_PICK_SOURCE &&
                  out.w == 1920,
              "720p stretched kept");
        /* 1080 -> 4K */
        CHECK(nwoas_dmode_fit(1920, 1080, &one, 1920, 1080, 1920, 1080, 3840, 2160, &out) ==
                      NWOAS_DMODE_PICK_SOURCE &&
                  out.x == 0 && out.y == 0 && out.w == 3840 && out.h == 2160,
              "1080 surface over the 4K panel");
        CHECK(nwoas_dmode_fit(1024, 768, &box, 1920, 1080, 1920, 1080, 3840, 2160, &out) ==
                      NWOAS_DMODE_PICK_SOURCE &&
                  out.w == 3840,
              "panel changed: whole panel, not the old corner box");
        /* 4K -> 1080: never downscale */
        CHECK(nwoas_dmode_fit(3840, 2160, &one, 1920, 1080, 3840, 2160, 1920, 1080, &out) ==
                      NWOAS_DMODE_PICK_FB &&
                  out.w == 0,
              "4K surface on 1080 panel -> POST fb 1:1");
        CHECK(nwoas_dmode_fit(3840, 2160, &one, 1920, 1080, 3840, 2160, 2560, 1440, &out) ==
                      NWOAS_DMODE_PICK_FB &&
                  out.w == 2560 && out.h == 1440,
              "4K surface on 1440 panel -> POST fb stretched");
        CHECK(nwoas_dmode_fit(3840, 2160, &one, 1920, 1080, 3840, 2160, 1280, 720, &out) ==
                  NWOAS_DMODE_PICK_NONE,
              "panel below the POST fb: nothing fits");
        CHECK(nwoas_dmode_fit(3840, 2160, &one, 1920, 1080, 0, 0, 3840, 2160, &out) ==
                      NWOAS_DMODE_PICK_SOURCE &&
                  out.w == 0,
              "4K surface on 4K panel 1:1");
    }

    /* ---- EDID ---- */
    nwoas_dmode_table_build(raw, 45, POOL_952, false, &t);
    uint32_t es = nwoas_dmode_edid_build(&t, 71, 40, e);
    {   /* default: 1920x1080@60 is the EDID's native mode */
        uint32_t pc, ha, hb, va, vb;
        dtd_decode(e + 54, &pc, &ha, &hb, &va, &vb);
        CHECK(es == 256 && pc == 14850 && ha == 1920 && va == 1080 && sum(e) == 0 && sum(e + 128) == 0,
              "default EDID: DTD1 1080p60");
        const uint8_t *x = e + 128;
        CHECK((x[4] >> 5) == 2 && (x[4] & 31) == 2 && x[5] == 16 && x[6] == 97,
              "default EDID: VDB 16, 97");
        CHECK(e[72 + 5] == 59 && e[72 + 6] == 61 && e[72 + 7] == 67 && e[72 + 8] == 136,
              "default EDID: range 59-61 Hz, 67-136 kHz (%u-%u %u-%u)", e[72 + 5], e[72 + 6],
              e[72 + 7], e[72 + 8]);
    }
    nwoas_dmode_table_build(raw, 45, POOL_952, true, &t);
    es = nwoas_dmode_edid_build(&t, 71, 40, e);
    CHECK(es == 256, "EDID size %u", es);
    CHECK(sum(e) == 0 && sum(e + 128) == 0, "checksums");
    static const uint8_t hdr[8] = {0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0};
    CHECK(!memcmp(e, hdr, 8), "header");
    CHECK(e[8] == 0x3a && e[9] == 0xef, "manufacturer NWO");
    CHECK(((e[8] >> 2) & 31) + 'A' - 1 == 'N' && (((e[8] & 3) << 3 | e[9] >> 5) + 'A' - 1) == 'W' &&
              (e[9] & 31) + 'A' - 1 == 'O',
          "NWO decodes");
    CHECK(e[18] == 1 && e[19] == 4 && e[20] == 0xa2, "EDID 1.4, digital 8 bpc HDMI-a");
    CHECK(e[21] == 71 && e[22] == 40, "size 71 x 40 cm");
    CHECK(e[126] == 1, "one extension");
    {
        uint32_t pc, ha, hb, va, vb;
        dtd_decode(e + 54, &pc, &ha, &hb, &va, &vb);
        CHECK(pc == 59400 && ha == 3840 && hb == 560 && va == 2160 && vb == 90,
              "DTD1 = 3840x2160 594 MHz (pc %u %ux%u blank %u/%u)", pc, ha, va, hb, vb);
        CHECK(e[54 + 12] == (710 & 0xff) && e[54 + 13] == (400 & 0xff) &&
                  e[54 + 14] == ((710 >> 8) << 4 | (400 >> 8)),
              "DTD1 710 x 400 mm");
        CHECK(e[54 + 17] == 0x1e, "DTD1 digital separate +h +v");
    }
    CHECK(e[72 + 3] == 0xfd && e[72 + 5] == 59 && e[72 + 6] == 61 && e[72 + 9] == 60,
          "range limits 59-61 Hz, 600 MHz (got %u-%u, %u)", e[72 + 5], e[72 + 6], e[72 + 9]);
    CHECK(e[72 + 7] == 67 && e[72 + 8] == 136,
          "range H %u-%u kHz (1080p59.94 67.4 .. 2160p60 135)", e[72 + 7], e[72 + 8]);
    CHECK(e[90 + 3] == 0xfc && !memcmp(e + 95, "NWOAS DCP\n   ", 13), "name NWOAS DCP");
    {
        const uint8_t *x = e + 128;
        CHECK(x[0] == 2 && x[1] == 3, "CTA-861 rev 3");
        uint32_t d = x[2], p = 4;
        int vdb = 0, hdmi = 0, hf = 0;
        while (p < d) {
            uint32_t tag = x[p] >> 5, len = x[p] & 31;
            if (tag == 2) {
                vdb = 1;
                CHECK(len == 2 && x[p + 1] == 97 && x[p + 2] == 16,
                      "largest native: VDB len %u = 97, 16 (got %u %u)", len, x[p + 1], x[p + 2]);
            }
            if (tag == 3 && x[p + 1] == 0x03 && x[p + 2] == 0x0c && x[p + 3] == 0)
                hdmi = 1;
            if (tag == 3 && x[p + 1] == 0xd8 && x[p + 2] == 0x5d && x[p + 3] == 0xc4)
                hf = x[p + 5] == 120;
            p += 1 + len;
        }
        CHECK(p == d, "data blocks end at the DTD offset");
        CHECK(vdb && hdmi && hf, "VDB, HDMI VSDB, HF-VSDB (600 MHz)");
        uint32_t pc, ha, hb, va, vb;
        dtd_decode(x + d, &pc, &ha, &hb, &va, &vb);
        CHECK(pc == 24150 && ha == 2560 && va == 1440 && hb == 160 && vb == 41,
              "ext DTD = 2560x1440 241.5 MHz");
        CHECK(x[d + 18] == 0 && x[d + 19] == 0, "only one ext DTD (others are VICs)");
    }
    es = nwoas_dmode_edid_build(&t, 0, 0, e);
    CHECK(es == 256 && e[21] == 0 && e[22] == 0 && e[54 + 12] == 0 && sum(e) == 0,
          "unknown size -> 0 x 0");
    es = nwoas_dmode_edid_build(&t, 300, 40, e);
    CHECK(es == 256 && e[21] == 0, "size > 255 cm -> unknown");
    {
        struct nwoas_dmode_table small;
        struct nwoas_dmode_raw r1[2] = {{1, 1280, 720, fx(60)}, {1, 1024, 768, fx(60)}};
        nwoas_dmode_table_build(r1, 2, POOL_952, false, &small);
        CHECK(nwoas_dmode_edid_build(&small, 0, 0, e) == 0, "no settable mode -> no EDID");
        struct nwoas_dmode_raw r2[1] = {{1, 1920, 1080, fx(60)}};
        nwoas_dmode_table_build(r2, 1, POOL_952, false, &small);
        es = nwoas_dmode_edid_build(&small, 0, 0, e);
        uint32_t pc, ha, hb, va, vb;
        dtd_decode(e + 54, &pc, &ha, &hb, &va, &vb);
        CHECK(es == 256 && pc == 14850 && ha == 1920 && sum(e) == 0 && sum(e + 128) == 0,
              "1080-only monitor: DTD1 1080p60");
        int hf = 0;
        for (uint32_t p = 4; p < e[128 + 2]; p += 1 + (e[128 + p] & 31))
            hf |= e[128 + p + 1] == 0xd8;
        CHECK(!hf, "no HF-VSDB without >340 MHz modes");
    }
    printf("DISPLAY MODES TEST: %s (%d/%d)\n", fails ? "FAIL" : "PASS", passes, passes + fails);
    return fails != 0;
}
