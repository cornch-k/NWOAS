/* NWOAS S284 host tests: a fake J274 display platform for hv_agx_scanout_service.c.
 * Every call is recorded in a text trace (fake_trace) so two builds can be compared. */
#ifndef FAKE_PLATFORM_H
#define FAKE_PLATFORM_H

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hv_agx_scanout_service.h"

static FILE *fake_trace;
static struct {
    uint64_t cookie;
    int owner_polls, present_polls, quiesce_polls, power_polls;
    uint32_t swap_id;
    bool fail_present;
    uint64_t maps, unmaps;
} fk;

static void tr(const char *fmt, ...)
{
    va_list ap;
    if (!fake_trace)
        return;
    va_start(ap, fmt);
    vfprintf(fake_trace, fmt, ap);
    va_end(ap);
}

static bool f_translate(void *o, uint64_t ipa, uint64_t *pa)
{
    (void)o;
    *pa = ipa; /* identity */
    return true;
}
static bool f_is_ram(void *o, uint64_t pa, uint64_t size)
{
    (void)o;
    (void)pa;
    (void)size;
    return true;
}
static bool f_reserve(void *o, uint64_t size, uint64_t align, uint64_t *iova)
{
    (void)o;
    tr("  platform reserve_iova size=%#llx align=%#llx\n", (unsigned long long)size,
       (unsigned long long)align);
    *iova = 0x10000000;
    return true;
}
static void f_free(void *o, uint64_t iova, uint64_t size)
{
    (void)o;
    tr("  platform free_iova %#llx size=%#llx\n", (unsigned long long)iova, (unsigned long long)size);
}
static bool f_map(void *o, enum hv_agx_scanout_dart d, uint64_t iova, uint64_t pa, uint64_t size)
{
    (void)o;
    (void)d;
    (void)iova;
    (void)pa;
    (void)size;
    fk.maps++;
    return true;
}
static void f_unmap(void *o, enum hv_agx_scanout_dart d, uint64_t iova, uint64_t size)
{
    (void)o;
    (void)d;
    (void)iova;
    (void)size;
    fk.unmaps++;
}
static enum hv_agx_scanout_async_result f_owner(void *o)
{
    (void)o;
    if (fk.owner_polls++ == 0) {
        tr("  platform owner_poll -> PENDING (takeover)\n");
        return HV_AGX_SCANOUT_ASYNC_PENDING;
    }
    return HV_AGX_SCANOUT_ASYNC_APPLIED;
}
static bool f_present_begin(void *o, uint64_t iova, uint64_t pa,
                            const struct hv_agx_scanout_request *r, uint64_t *cookie)
{
    (void)o;
    tr("  platform present_begin iova=%#llx pa=%#llx %ux%u stride %u fmt %u bytes %#llx "
       "dst %u,%u %ux%u\n",
       (unsigned long long)iova, (unsigned long long)pa, r->Width, r->Height, r->Stride, r->Format,
       (unsigned long long)r->SurfaceSize, r->DestX, r->DestY, r->DestWidth, r->DestHeight);
    fk.present_polls = 0;
    *cookie = ++fk.cookie;
    return true;
}
static enum hv_agx_scanout_async_result f_present_poll(void *o, uint64_t cookie, uint32_t *id)
{
    (void)o;
    (void)cookie;
    if (fk.present_polls++ < 2)
        return HV_AGX_SCANOUT_ASYNC_PENDING;
    if (fk.fail_present)
        return HV_AGX_SCANOUT_ASYNC_FAILED;
    *id = ++fk.swap_id;
    return HV_AGX_SCANOUT_ASYNC_APPLIED;
}
static enum hv_agx_scanout_latch_result f_latch(void *o, uint32_t id)
{
    (void)o;
    (void)id;
    return HV_AGX_SCANOUT_LATCHED;
}
static bool f_quiesce_begin(void *o, uint64_t *cookie)
{
    (void)o;
    tr("  platform quiesce_begin\n");
    fk.quiesce_polls = 0;
    *cookie = ++fk.cookie;
    return true;
}
static enum hv_agx_scanout_async_result f_quiesce_poll(void *o, uint64_t cookie)
{
    (void)o;
    (void)cookie;
    return fk.quiesce_polls++ < 3 ? HV_AGX_SCANOUT_ASYNC_PENDING : HV_AGX_SCANOUT_ASYNC_APPLIED;
}
static bool f_power_begin(void *o, bool on, uint64_t *cookie)
{
    (void)o;
    tr("  platform power_begin %d\n", on);
    fk.power_polls = 0;
    *cookie = ++fk.cookie;
    return true;
}
static enum hv_agx_scanout_async_result f_power_poll(void *o, uint64_t cookie)
{
    (void)o;
    (void)cookie;
    return fk.power_polls++ < 4 ? HV_AGX_SCANOUT_ASYNC_PENDING : HV_AGX_SCANOUT_ASYNC_APPLIED;
}

#define FAKE_OPS_COMMON                                                                        \
    .translate = f_translate, .is_ram = f_is_ram, .reserve_iova = f_reserve,                   \
    .free_iova = f_free, .map = f_map, .unmap = f_unmap, .owner_poll = f_owner,                \
    .present_begin = f_present_begin, .present_poll = f_present_poll,                          \
    .present_latch_poll = f_latch, .quiesce_begin = f_quiesce_begin,                           \
    .quiesce_poll = f_quiesce_poll, .power_begin = f_power_begin, .power_poll = f_power_poll

/* guest-side helpers */
static struct hv_agx_scanout_broker *gb;
static struct hv_agx_scanout_service *gs;
static uint64_t gseq;

static bool w32(uint32_t off, uint32_t v)
{
    uint64_t x = v;
    bool ok = hv_agx_scanout_broker_mmio(gb, off, &x, true, 2);
    tr("W32 +%#04x = %#x -> %s\n", off, v, ok ? "ok" : "REFUSED");
    return ok;
}
static bool w64(uint32_t off, uint64_t v)
{
    uint64_t x = v;
    bool ok = hv_agx_scanout_broker_mmio(gb, off, &x, true, 3);
    tr("W64 +%#04x = %#llx -> %s\n", off, (unsigned long long)v, ok ? "ok" : "REFUSED");
    return ok;
}
static uint64_t r32(uint32_t off)
{
    uint64_t x = 0xdeadbeef;
    bool ok = hv_agx_scanout_broker_mmio(gb, off, &x, false, 2);
    tr("R32 +%#04x -> %s %#llx\n", off, ok ? "ok" : "REFUSED", ok ? (unsigned long long)x : 0ULL);
    return ok ? x : 0xffffffffffffffffULL;
}
static uint64_t r64(uint32_t off)
{
    uint64_t x = 0xdeadbeef;
    bool ok = hv_agx_scanout_broker_mmio(gb, off, &x, false, 3);
    tr("R64 +%#04x -> %s %#llx\n", off, ok ? "ok" : "REFUSED", ok ? (unsigned long long)x : 0ULL);
    return ok ? x : 0xffffffffffffffffULL;
}
/* run the service until it waits or idles (bounded) */
static void run_service(void)
{
    for (int i = 0; i < 2000000; i++) {
        enum hv_agx_scanout_service_step_result r = hv_agx_scanout_service_step(gs, gb);
        if (r == HV_AGX_SCANOUT_SERVICE_IDLE_STEP)
            break;
    }
}
static void snap(const char *what)
{
    tr("STATE %s: state=%u result=%u receipt=%llu applied=%llu latched=%llu irq=%#x/%#x "
       "accepted=%llu rejected=%llu swap=%u active=%#llx power=%u caps=%#x abi=%u\n",
       what, gb->state, gb->result, (unsigned long long)gb->receipt_sequence,
       (unsigned long long)gb->applied_sequence, (unsigned long long)gb->latched_sequence,
       gb->irq_status, gb->irq_enable, (unsigned long long)gb->accepted_requests,
       (unsigned long long)gb->rejected_requests, gb->swap_id,
       (unsigned long long)gb->active_offset, gb->power_state, gb->capabilities,
       gb->abi_version);
}
static void command(uint32_t cmd, const char *what)
{
    w64(HV_AGX_SCANOUT_REG_REQUEST_SEQUENCE, ++gseq);
    w32(HV_AGX_SCANOUT_REG_COMMAND, cmd);
    run_service();
    snap(what);
}
static void present(uint32_t w, uint32_t h, uint32_t stride, uint64_t bytes, uint64_t off,
                    uint32_t dorg, uint32_t dsize, const char *what)
{
    w64(HV_AGX_SCANOUT_REG_SURFACE_OFFSET, off);
    w64(HV_AGX_SCANOUT_REG_SURFACE_SIZE, bytes);
    w32(HV_AGX_SCANOUT_REG_WIDTH, w);
    w32(HV_AGX_SCANOUT_REG_HEIGHT, h);
    w32(HV_AGX_SCANOUT_REG_STRIDE, stride);
    w32(HV_AGX_SCANOUT_REG_FORMAT, HV_AGX_SCANOUT_FORMAT_BGRA8888);
    w32(HV_AGX_SCANOUT_REG_DEST_ORIGIN, dorg);
    w32(HV_AGX_SCANOUT_REG_DEST_SIZE, dsize);
    command(HV_AGX_SCANOUT_CMD_PRESENT, what);
}

#endif
