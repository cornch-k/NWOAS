/* NWOAS S284 host test: CAP_DISPLAY_MODES of the g284A broker + service (mode table,
 * CMD_SET_MODE, geometry against the new panel, fallback sync, EDID window).
 *   cc -std=gnu11 -DNWOAS_AGX_SCANOUT_J274=1 -I<g284A>/src test_broker_modes.c \
 *      <g284A>/src/hv_agx_scanout_broker.c <g284A>/src/hv_agx_scanout_service.c -o t && ./t */
#include <math.h>

#include "fake_platform.h"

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

/* fake display backend for CMD_SET_MODE */
static struct {
    uint32_t w, h, fps;   /* panel the fake DCP shows */
    int polls;
    int fail;             /* 1: fail, restore ok; 2: fail, restore fails */
    uint32_t begins;
    uint32_t req_w, req_h, req_fps;
} dm = {1920, 1080, 60u << 16, 0, 0, 0, 0, 0, 0};

static bool f_mode_begin(void *o, uint32_t w, uint32_t h, uint32_t fps, uint64_t *cookie,
                         uint32_t *detail)
{
    (void)o;
    dm.begins++;
    dm.req_w = w;
    dm.req_h = h;
    dm.req_fps = fps;
    dm.polls = 0;
    *detail = HV_AGX_SCANOUT_MODE_RESTORED;
    *cookie = ++fk.cookie;
    return true;
}
static enum hv_agx_scanout_async_result f_mode_poll(void *o, uint64_t cookie, uint32_t *detail,
                                                    uint32_t *w, uint32_t *h, uint32_t *fps)
{
    (void)o;
    (void)cookie;
    if (dm.polls++ < 5)
        return HV_AGX_SCANOUT_ASYNC_PENDING;
    if (dm.fail) {
        *detail = dm.fail == 1 ? HV_AGX_SCANOUT_MODE_RESTORED : HV_AGX_SCANOUT_MODE_RESTORE_FAILED;
        *w = dm.w;
        *h = dm.h;
        *fps = dm.fps;
        return HV_AGX_SCANOUT_ASYNC_FAILED;
    }
    dm.w = dm.req_w;
    dm.h = dm.req_h;
    dm.fps = dm.req_fps;
    *detail = HV_AGX_SCANOUT_MODE_SET;
    *w = dm.w;
    *h = dm.h;
    *fps = dm.fps;
    return HV_AGX_SCANOUT_ASYNC_APPLIED;
}

static const struct hv_agx_scanout_platform_ops ops = {FAKE_OPS_COMMON, .mode_begin = f_mode_begin,
                                                       .mode_poll = f_mode_poll};

static uint32_t fx(double hz)
{
    return (uint32_t)llround(hz * 65536.0);
}

static void set_mode(uint32_t w, uint32_t h, uint32_t fps, const char *what)
{
    w32(HV_AGX_SCANOUT_REG_REQUEST_SIZE, w | h << 16);
    w32(HV_AGX_SCANOUT_REG_REQUEST_REFRESH, fps);
    command(HV_AGX_SCANOUT_CMD_SET_MODE, what);
}

int main(void)
{
    static struct hv_agx_scanout_broker broker;
    static struct hv_agx_scanout_service service;
    struct nwoas_dmode_table table;
    struct nwoas_dmode_raw raw[6] = {
        {1, 1920, 1080, 60u << 16}, {1, 3840, 2160, 60u << 16}, {1, 3840, 2160, fx(60000.0 / 1001)},
        {1, 2560, 1440, fx(59.951)}, {1, 1280, 720, 60u << 16}, {1, 1920, 1080, 60u << 16}};
    uint32_t full4k = 3840u | 2160u << 16, full1080 = 1920u | 1080u << 16;

    fake_trace = NULL;
    gb = &broker;
    gs = &service;
    hv_agx_scanout_broker_init_v2(gb, true);
    gb->capabilities |= HV_AGX_SCANOUT_CAP_DISPLAY_POWER | HV_AGX_SCANOUT_CAP_SCALED_SOURCE;
    gb->capabilities &= ~HV_AGX_SCANOUT_CAP_RGBA8888;
    hv_agx_scanout_broker_set_pool_size(gb, 0x3b800000);
    /* flag off: nothing new answers */
    CHECK(hv_agx_scanout_broker_window(gb) == 0xa8, "window 0xa8 without the bit");
    CHECK(r32(HV_AGX_SCANOUT_REG_EXT_VERSION) == 0xffffffffffffffffULL, "EXT_VERSION refused");
    hv_agx_scanout_broker_enable_modes(gb, 71, 40);
    hv_agx_scanout_service_init(gs, &ops, NULL);
    CHECK(gb->capabilities == 0x77f, "caps 0x37f | CAP_DISPLAY_MODES = 0x77f (%#x)", gb->capabilities);
    CHECK(r32(HV_AGX_SCANOUT_REG_ABI_VERSION) == 2, "ABI_VERSION stays 2");
    CHECK(hv_agx_scanout_broker_window(gb) == 0xf8, "window 0xf8");
    CHECK(r32(HV_AGX_SCANOUT_REG_EXT_VERSION) == 3, "EXT_VERSION 3");
    CHECK(r32(HV_AGX_SCANOUT_REG_MODE_COUNT) == 0 && r32(HV_AGX_SCANOUT_REG_EDID_SIZE) == 0,
          "no table before takeover");
    CHECK(r32(HV_AGX_SCANOUT_REG_CURRENT_SIZE) == full1080 &&
              r32(HV_AGX_SCANOUT_REG_CURRENT_REFRESH) == 60u << 16,
          "current 1920x1080@60");
    CHECK(r32(HV_AGX_SCANOUT_REG_PHYSICAL_SIZE) == (710u | 400u << 16), "physical 710 x 400 mm");
    CHECK(r32(0xf8) == 0xffffffffffffffffULL, "+0xf8 refused");
    CHECK(!w32(HV_AGX_SCANOUT_REG_EDID_OFFSET, 4) && !w32(HV_AGX_SCANOUT_REG_EDID_OFFSET, 256),
          "EDID_OFFSET must be 8-aligned < 256");
    CHECK(!w32(HV_AGX_SCANOUT_REG_MODE_COUNT, 1), "MODE_COUNT read-only");
    w32(HV_AGX_SCANOUT_REG_IRQ_ENABLE, 0x7);
    CHECK(r32(HV_AGX_SCANOUT_REG_IRQ_ENABLE) == 0x7, "IRQ_MODE_CHANGED enable accepted");

    /* SET_MODE before any table: not in table, terminal */
    set_mode(3840, 2160, 60u << 16, "before table");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_MODE_UNAVAILABLE &&
              r32(HV_AGX_SCANOUT_REG_MODE_RESULT) == HV_AGX_SCANOUT_MODE_NOT_IN_TABLE &&
              gb->receipt_sequence == gseq && dm.begins == 0,
          "SET_MODE without a table -> MODE_UNAVAILABLE / NOT_IN_TABLE");

    /* takeover: the display backend reports its table */
    nwoas_dmode_table_build(raw, 6, 0x3b800000, false, &table);
    CHECK(hv_agx_scanout_broker_sync_modes(gb, &table, 1, 1920, 1080, 60u << 16), "first sync");
    CHECK(!hv_agx_scanout_broker_sync_modes(gb, &table, 1, 1920, 1080, 60u << 16), "same -> no change");
    uint32_t gen = (uint32_t)r32(HV_AGX_SCANOUT_REG_MODE_GENERATION);
    CHECK(gen == 1 && (gb->irq_status & HV_AGX_SCANOUT_IRQ_MODE_CHANGED), "gen 1, IRQ_MODE_CHANGED");
    CHECK(r32(HV_AGX_SCANOUT_REG_MODE_COUNT) == 5, "5 modes (one duplicate)");
    CHECK((r32(HV_AGX_SCANOUT_REG_DISPLAY_FLAGS) & 7) == 7, "flags: table valid, EDID synthetic, size given");
    for (uint32_t i = 0; i < 5; i++) {
        w32(HV_AGX_SCANOUT_REG_MODE_INDEX, i);
        uint32_t sz = (uint32_t)r32(HV_AGX_SCANOUT_REG_MODE_SIZE);
        uint32_t fl = (uint32_t)r32(HV_AGX_SCANOUT_REG_MODE_FLAGS);
        const struct nwoas_dmode *m = &table.modes[i];
        CHECK(sz == (m->width | m->height << 16) && r32(HV_AGX_SCANOUT_REG_MODE_REFRESH) == m->fps &&
                  r32(HV_AGX_SCANOUT_REG_MODE_TOTAL) == (m->htotal | m->vtotal << 16) &&
                  r32(HV_AGX_SCANOUT_REG_MODE_PIXEL_KHZ) == m->pclk_khz,
              "mode %u registers", i);
        if (m->width == 1920)
            CHECK(fl & NWOAS_DMODE_F_CURRENT, "1080p60 CURRENT (%#x)", fl);
        else
            CHECK(!(fl & NWOAS_DMODE_F_CURRENT), "only 1080p60 CURRENT");
    }
    w32(HV_AGX_SCANOUT_REG_MODE_INDEX, 99);
    CHECK(r32(HV_AGX_SCANOUT_REG_MODE_SIZE) == 0 && r32(HV_AGX_SCANOUT_REG_MODE_FLAGS) == 0,
          "index past count reads 0");
    {
        uint8_t edid[256];
        nwoas_dmode_edid_build(&gb->modes, 71, 40, edid);
        CHECK(r32(HV_AGX_SCANOUT_REG_EDID_SIZE) == 256, "EDID 256 B");
        int same = 1;
        for (uint32_t off = 0; off < 256; off += 8) {
            w32(HV_AGX_SCANOUT_REG_EDID_OFFSET, off);
            uint64_t v = r64(HV_AGX_SCANOUT_REG_EDID_DATA);
            for (int b = 0; b < 8; b++)
                same &= ((v >> (8 * b)) & 0xff) == edid[off + b];
        }
        CHECK(same && edid[0] == 0 && edid[1] == 0xff, "EDID_DATA = nwoas_dmode_edid_build");
    }
    w32(HV_AGX_SCANOUT_REG_IRQ_STATUS, HV_AGX_SCANOUT_IRQ_MODE_CHANGED);
    CHECK(!(gb->irq_status & HV_AGX_SCANOUT_IRQ_MODE_CHANGED), "MODE_CHANGED clears");

    /* register + native present at 1080 */
    w64(HV_AGX_SCANOUT_REG_POOL_IPA, 0xa00000000ULL);
    w64(HV_AGX_SCANOUT_REG_POOL_SIZE, 0x3b800000ULL);
    command(HV_AGX_SCANOUT_CMD_REGISTER_POOL, "register");
    CHECK(gb->state == HV_AGX_SCANOUT_READY, "registered");
    present(1920, 1080, 7680, 0x7e9000, 0, 0, full1080, "native 1080");
    CHECK(gb->state == HV_AGX_SCANOUT_ACTIVE && gb->result == 0, "1080 present");

    /* bad requests */
    set_mode(1280, 720, 60u << 16, "720p");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_MODE_UNAVAILABLE &&
              gb->mode_result == HV_AGX_SCANOUT_MODE_NOT_SETTABLE && dm.begins == 0,
          "720p NOT_SETTABLE");
    set_mode(3840, 2160, fx(59.94), "59.94 rounded wrong");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_MODE_UNAVAILABLE &&
              gb->mode_result == HV_AGX_SCANOUT_MODE_NOT_IN_TABLE,
          "refresh must be exactly a MODE_REFRESH value");
    w32(HV_AGX_SCANOUT_REG_POWER, 0);
    command(HV_AGX_SCANOUT_CMD_SET_POWER, "off");
    uint64_t rej = gb->rejected_requests;
    set_mode(3840, 2160, 60u << 16, "while off");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_BUSY && gb->rejected_requests == rej + 1 &&
              gb->receipt_sequence != gseq,
          "display off -> BUSY (not terminal)");
    w32(HV_AGX_SCANOUT_REG_POWER, 1);
    command(HV_AGX_SCANOUT_CMD_SET_POWER, "on");

    /* the real one */
    uint64_t seq_before = gseq + 1;
    set_mode(3840, 2160, 60u << 16, "4K60");
    CHECK(gb->result == 0 && gb->receipt_sequence == seq_before && gb->applied_sequence == seq_before &&
              gb->latched_sequence == seq_before && gb->state == HV_AGX_SCANOUT_ACTIVE,
          "SET_MODE OK: receipt = applied = latched, ACTIVE kept (r %u st %u)", gb->result, gb->state);
    CHECK(dm.begins == 1 && dm.req_w == 3840 && dm.req_fps == 60u << 16, "backend got 4K60");
    CHECK(r32(HV_AGX_SCANOUT_REG_CURRENT_SIZE) == full4k &&
              r32(HV_AGX_SCANOUT_REG_MODE_RESULT) == HV_AGX_SCANOUT_MODE_SET &&
              r32(HV_AGX_SCANOUT_REG_MODE_GENERATION) == gen + 1,
          "panel 4K, MODE_RESULT SET, generation +1");
    CHECK(!(gb->irq_status & HV_AGX_SCANOUT_IRQ_MODE_CHANGED), "own SET_MODE raises no MODE_CHANGED");
    CHECK(!hv_agx_scanout_broker_sync_modes(gb, &table, 1, 3840, 2160, 60u << 16),
          "backend sync after completion: no change");
    w32(HV_AGX_SCANOUT_REG_MODE_INDEX, 0);
    CHECK(r32(HV_AGX_SCANOUT_REG_MODE_FLAGS) & NWOAS_DMODE_F_CURRENT, "4K60 now CURRENT");

    /* geometry against the 4K panel */
    present(3840, 2160, 15360, 33177600, 0, 0, full4k, "native 4K");
    CHECK(gb->result == 0 && gb->state == HV_AGX_SCANOUT_ACTIVE, "4K native present");
    present(1920, 1080, 7680, 0x7e9000, 0x2000000, 0, full4k, "1080 into 4K");
    CHECK(gb->result == 0, "1080 source scaled over the 4K panel");
    present(3840, 2160, 15360, 33177600, 0, 0, full1080, "4K native with 1080 dest (bad)");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_INVALID_SURFACE, "native must cover the panel");
    present(3840, 2160, 15360, 0x7e9000, 0, 0, full4k, "4K with 1080 size (bad)");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_INVALID_SURFACE, "size must be stride*height");
    present(4096, 2160, 16384, 4096 * 4 * 2160, 0, 0, 4096u | 2160u << 16, "wider than panel (bad)");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_INVALID_SURFACE, "wider than the panel refused");

    /* same mode again: no DCP command expected from the backend's view; the fake runs it */
    set_mode(3840, 2160, fx(60000.0 / 1001), "4K59.94");
    CHECK(gb->result == 0 && r32(HV_AGX_SCANOUT_REG_CURRENT_REFRESH) == fx(60000.0 / 1001),
          "4K59.94");

    /* failure, restored */
    dm.fail = 1;
    set_mode(2560, 1440, fx(59.951), "1440p fails");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_MODE_FAILED &&
              gb->mode_result == HV_AGX_SCANOUT_MODE_RESTORED &&
              !(gb->irq_status & HV_AGX_SCANOUT_IRQ_ERROR) &&
              r32(HV_AGX_SCANOUT_REG_CURRENT_SIZE) == full4k && gb->state == HV_AGX_SCANOUT_ACTIVE,
          "failed SET_MODE: MODE_FAILED, RESTORED, no IRQ_ERROR, panel unchanged");
    CHECK(gb->applied_sequence != gseq, "failed SET_MODE not applied");
    present(3840, 2160, 15360, 33177600, 0, 0, full4k, "4K after failure");
    CHECK(gb->result == 0, "presents continue after a failed SET_MODE");
    dm.fail = 2;
    set_mode(2560, 1440, fx(59.951), "1440p fails, restore fails");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_MODE_FAILED &&
              gb->mode_result == HV_AGX_SCANOUT_MODE_RESTORE_FAILED &&
              (gb->irq_status & HV_AGX_SCANOUT_IRQ_ERROR),
          "RESTORE_FAILED raises IRQ_ERROR");
    w32(HV_AGX_SCANOUT_REG_IRQ_STATUS, 0x7);
    dm.fail = 0;

    /* SET_MODE while a present waits to latch is BUSY (as SET_POWER) */
    gb->latched_sequence = gb->applied_sequence - 1;
    rej = gb->rejected_requests;
    set_mode(1920, 1080, 60u << 16, "while unlatched");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_BUSY && gb->rejected_requests == rej + 1,
          "ACTIVE with latched != applied -> BUSY");
    gb->latched_sequence = gb->applied_sequence;

    /* the backend fell back (monitor reconnected without 4K) */
    struct nwoas_dmode_table t1080;
    nwoas_dmode_table_build(raw, 1, 0x3b800000, false, &t1080);
    gen = gb->mode_generation;
    CHECK(hv_agx_scanout_broker_sync_modes(gb, &t1080, 2, 1920, 1080, 60u << 16), "fallback sync");
    CHECK(r32(HV_AGX_SCANOUT_REG_CURRENT_SIZE) == full1080 && gb->mode_generation == gen + 1 &&
              (gb->irq_status & HV_AGX_SCANOUT_IRQ_MODE_CHANGED) && gb->modes.count == 1,
          "panel 1080, gen +1, MODE_CHANGED, table 1");
    present(3840, 2160, 15360, 33177600, 0, 0, full4k, "4K after fallback (bad)");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_INVALID_SURFACE, "4K refused after fallback");
    present(1920, 1080, 7680, 0x7e9000, 0, 0, full1080, "1080 after fallback");
    CHECK(gb->result == 0, "1080 native again");

    /* a pending SET_MODE is not overwritten by a sync */
    hv_agx_scanout_broker_sync_modes(gb, &table, 3, 1920, 1080, 60u << 16);
    w32(HV_AGX_SCANOUT_REG_REQUEST_SIZE, full4k);
    w32(HV_AGX_SCANOUT_REG_REQUEST_REFRESH, 60u << 16);
    w64(HV_AGX_SCANOUT_REG_REQUEST_SEQUENCE, ++gseq);
    w32(HV_AGX_SCANOUT_REG_COMMAND, HV_AGX_SCANOUT_CMD_SET_MODE);
    CHECK(gb->state == HV_AGX_SCANOUT_PENDING, "pending");
    CHECK(!hv_agx_scanout_broker_sync_modes(gb, &t1080, 4, 1280, 720, 60u << 16),
          "sync skipped while SET_MODE pending");
    rej = gb->rejected_requests;
    w64(HV_AGX_SCANOUT_REG_SURFACE_SIZE, 0x7e9000);
    w32(HV_AGX_SCANOUT_REG_WIDTH, 1920);
    w32(HV_AGX_SCANOUT_REG_HEIGHT, 1080);
    w32(HV_AGX_SCANOUT_REG_STRIDE, 7680);
    w32(HV_AGX_SCANOUT_REG_DEST_SIZE, full1080);
    w64(HV_AGX_SCANOUT_REG_REQUEST_SEQUENCE, gseq + 1);
    w32(HV_AGX_SCANOUT_REG_COMMAND, HV_AGX_SCANOUT_CMD_PRESENT);
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_BUSY && gb->rejected_requests == rej + 1 &&
              gb->state == HV_AGX_SCANOUT_PENDING,
          "present BUSY (not terminal) while SET_MODE pending");
    run_service();
    CHECK(gb->receipt_sequence == gseq && gb->state == HV_AGX_SCANOUT_ACTIVE && gb->result == 0,
          "pending SET_MODE completes");
    CHECK(r32(HV_AGX_SCANOUT_REG_CURRENT_SIZE) == full4k, "4K after the pending one");

    /* release keeps the broker consistent; the reset to 1080 is display.c's (next sync) */
    command(HV_AGX_SCANOUT_CMD_RELEASE, "release");
    CHECK(gb->state == HV_AGX_SCANOUT_UNREGISTERED, "released");
    hv_agx_scanout_broker_sync_modes(gb, &table, 3, 1920, 1080, 60u << 16);
    CHECK(r32(HV_AGX_SCANOUT_REG_CURRENT_SIZE) == full1080, "panel 1080 after release reset sync");
    w64(HV_AGX_SCANOUT_REG_POOL_IPA, 0xa00000000ULL);
    w64(HV_AGX_SCANOUT_REG_POOL_SIZE, 0x3b800000ULL);
    uint32_t b0 = dm.begins;
    set_mode(3840, 2160, 60u << 16, "while UNREGISTERED");
    CHECK(gb->result == HV_AGX_SCANOUT_RESULT_BUSY && dm.begins == b0,
          "SET_MODE without a registered pool -> BUSY, backend not called");
    w32(HV_AGX_SCANOUT_REG_IRQ_ENABLE, 0x3);
    w32(HV_AGX_SCANOUT_REG_IRQ_STATUS, 0x7);
    CHECK(hv_agx_scanout_broker_sync_modes(gb, &t1080, 5, 1920, 1080, 60u << 16) &&
              !(gb->irq_status & HV_AGX_SCANOUT_IRQ_MODE_CHANGED),
          "MODE_CHANGED not raised while the guest has not enabled it");
    printf("BROKER MODES TEST: %s (%d/%d)\n", fails ? "FAIL" : "PASS", passes, passes + fails);
    return fails != 0;
}
