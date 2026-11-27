/* NWOAS S284 host test: the same guest MMIO script against one source tree's
 * hv_agx_scanout_broker.c + hv_agx_scanout_service.c, as the J274 HV arms it
 * (scanout_select: init_v2(latch proven) + DISPLAY_POWER + SCALED_SOURCE - RGBA, 952 MiB
 * pool).  CAP_DISPLAY_MODES is NOT enabled: built against g283A and g284A, the two traces
 * must be byte-identical ("g284A without the launcher flag = g283A").
 *   cc -std=gnu11 -DNWOAS_AGX_SCANOUT_J274=1 -I<tree>/src test_scanout_diff.c \
 *      <tree>/src/hv_agx_scanout_broker.c <tree>/src/hv_agx_scanout_service.c -o t && ./t out.txt */
#include "fake_platform.h"

static const struct hv_agx_scanout_platform_ops ops = {FAKE_OPS_COMMON};

int main(int argc, char **argv)
{
    static struct hv_agx_scanout_broker broker;
    static struct hv_agx_scanout_service service;
    uint32_t full = 1920u | 1080u << 16;

    fake_trace = argc > 1 ? fopen(argv[1], "w") : stdout;
    if (!fake_trace)
        return 2;
    gb = &broker;
    gs = &service;
    hv_agx_scanout_broker_init_v2(gb, true);
    gb->capabilities |= HV_AGX_SCANOUT_CAP_DISPLAY_POWER | HV_AGX_SCANOUT_CAP_SCALED_SOURCE;
    gb->capabilities &= ~HV_AGX_SCANOUT_CAP_RGBA8888;
    tr("set_pool_size %d\n", hv_agx_scanout_broker_set_pool_size(gb, 0x3b800000));
    hv_agx_scanout_service_init(gs, &ops, NULL);
    snap("init");

    /* the whole window, every width: what answers and what is refused */
    for (uint32_t off = 0; off < 0x100; off += 4)
        r32(off);
    for (uint32_t off = 0; off < 0x100; off += 8)
        r64(off);
    w32(HV_AGX_SCANOUT_REG_IRQ_ENABLE, 0x7);
    r32(HV_AGX_SCANOUT_REG_IRQ_ENABLE);
    for (uint32_t off = 0xa8; off < 0x100; off += 4)
        w32(off, 0x01234567);
    w64(0xe8, 1);

    command(HV_AGX_SCANOUT_CMD_SET_POWER, "set_power before register");
    w64(HV_AGX_SCANOUT_REG_POOL_IPA, 0xa00000000ULL);
    w64(HV_AGX_SCANOUT_REG_POOL_SIZE, 0x3b800000ULL);
    command(HV_AGX_SCANOUT_CMD_REGISTER_POOL, "register");
    tr("maps %llu\n", (unsigned long long)fk.maps);

    present(1920, 1080, 7680, 0x7e9000, 0, 0, full, "native");
    present(1920, 1080, 7680, 0x7e9000, 0x800000, 0, full, "native 2");
    present(1280, 720, 5120, 1280 * 4 * 720, 0x1000000, 0, full, "720p stretched");
    present(1024, 768, 4096, 1024 * 4 * 768, 0x1400000, 240, 1440u | 1080u << 16, "pillarbox");
    present(800, 600, 3200, 0x1e0000, 0x1800000, 560u | 240u << 16, 800u | 600u << 16, "1:1");
    present(1920, 1080, 7680, 0x7e9000, 0, 8, full, "native with origin (bad)");
    present(1920, 1080, 7680, 0x7e9000, 0, 0, 1280u | 720u << 16, "native shrunk (bad)");
    present(2560, 1440, 10240, 2560 * 4 * 1440, 0, 0, 2560u | 1440u << 16, "1440p (bad)");
    present(3840, 2160, 15360, 33177600, 0, 0, 3840u | 2160u << 16, "4K (bad)");
    present(1280, 720, 5120, 1280 * 4 * 720, 0, 0, 640u | 360u << 16, "downscale (bad)");
    present(1920, 1080, 7680, 0x7e9000, 0x3b800000ULL - 0x7e9000, 0, full, "last slot");
    present(1920, 1080, 7680, 0x7e9000, 0x3b800000ULL - 0x7e0000, 0, full, "past end (bad)");
    w32(HV_AGX_SCANOUT_REG_IRQ_STATUS, 0x7);
    snap("irq cleared");

    w32(HV_AGX_SCANOUT_REG_POWER, 0);
    command(HV_AGX_SCANOUT_CMD_SET_POWER, "power off");
    present(1920, 1080, 7680, 0x7e9000, 0, 0, full, "while off");
    w32(HV_AGX_SCANOUT_REG_POWER, 1);
    command(HV_AGX_SCANOUT_CMD_SET_POWER, "power on");
    w32(HV_AGX_SCANOUT_REG_POWER, 2);
    command(HV_AGX_SCANOUT_CMD_SET_POWER, "power 2 (bad)");

    w32(0xd0, 3840u | 2160u << 16); /* g284A REQUEST_SIZE: refused without the capability */
    command(5, "command 5 (SET_MODE in g284A)");
    command(6, "command 6");
    present(1920, 1080, 7680, 0x7e9000, 0, 0, full, "after bad commands");

    command(HV_AGX_SCANOUT_CMD_RELEASE, "release");
    tr("unmaps %llu\n", (unsigned long long)fk.unmaps);
    w64(HV_AGX_SCANOUT_REG_POOL_IPA, 0xa00000000ULL);
    w64(HV_AGX_SCANOUT_REG_POOL_SIZE, 0x3b800000ULL);
    command(HV_AGX_SCANOUT_CMD_REGISTER_POOL, "register again");
    fk.fail_present = true;
    present(1920, 1080, 7680, 0x7e9000, 0, 0, full, "DCP fails the swap");
    fk.fail_present = false;
    present(1920, 1080, 7680, 0x7e9000, 0, 0, full, "next one");
    r64(HV_AGX_SCANOUT_REG_REJECTED_REQUESTS);
    if (fake_trace != stdout)
        fclose(fake_trace);
    printf("SCANOUT DIFF TRACE written\n");
    return 0;
}
