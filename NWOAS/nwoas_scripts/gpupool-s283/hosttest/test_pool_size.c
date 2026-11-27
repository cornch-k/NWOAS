/* SPDX-License-Identifier: MIT */
/* NWOAS g283A host test (no hardware): pool window size from the launcher flags, the GPU broker
 * table that follows it, the overlap/IPA checks, the heap the hypervisor reserves for it, and the
 * pool window code itself above 4 GiB (hv_agx_pool_window.c is linked unchanged).
 *   cc -std=gnu11 -Wall -Wextra -I<src> -I<src>/agx_shared/include test_pool_size.c \
 *      <src>/hv_agx_pool_window.c <src>/hv_agx_gpuva_v5.c -o test_pool_size
 * The g262U numbers below are the 11-27 09:18 boot log (bt-s268/runs/run-s269-20261127-091753.txt
 * lines 7-8) and the g262U constants (nwoas_agx_broker.c 116-117, 317-330, 372-391). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nwoas_agx_pool_size.h"
#include "hv_agx_pool_window.h"
#include "hv_agx_gpuva_v5.h"

static int fails, total;
#define CHECK(c, ...) do { total++; if (c) printf("ok   " __VA_ARGS__); \
    else { fails++; printf("FAIL " __VA_ARGS__); } printf("\n"); } while (0)

/* Daily S269 launcher, 11-27 09:18 boot: flags 0x2 (DCP service), guest RAM 0x83c0e8000..0xc00000000
 * as nwoas_agx_config.memory.boot (agx_hv2_module.py ram_end = host RAM end). */
#define DAILY_FLAGS   0x2u
#define POOL_IPA      UINT64_C(0xd00000000)
#define RAM_BASE      UINT64_C(0x83c0e8000)
#define RAM_END       UINT64_C(0xc00000000)
#define RAM_BYTES     (RAM_END - RAM_BASE)
#define HEAP_BEFORE   UINT64_C(0x80470a680) /* "MEDIATE armed ... heap 0x80470a680->0x8067e2680" */
#define HEAP_AFTER    UINT64_C(0x8067e2680)
#define HEAP_LIMIT    UINT64_C(0x80c0e8000) /* "HVLOG: NWOAS-AGX config ... heap_limit=0x80c0e8000" */

static uint32_t units_flags(uint32_t units) { return DAILY_FLAGS | (units << NWOAS_AGX_CFG_POOL_UNITS_SHIFT); }

/* g262U's pool_window_bytes_needed() with the window size as a parameter (the code is otherwise
 * the same expression; g262U = this at 4 GiB). */
static uint64_t bytes_needed(uint64_t window, uint64_t ram_bytes)
{
    unsigned broker_pages = (unsigned)nwoas_agx_pool_broker_pages(window, ram_bytes);
    return hv_agx_pool_window_pages_bytes(window) + hv_agx_pool_window_present_bytes(ram_bytes) +
           nwoas_agx_pool_l3_tables(window) * 0x4000 +
           (broker_pages > HV_AGX_GPUVA_V5_BACKINGS ? hv_agx_gpuva_v5_storage_bytes(broker_pages) : 0) +
           4 * AGX_POOL_WINDOW_PAGE;
}

/* ---- fake stage-2 for hv_agx_pool_window.c ---- */
static uint64_t map_calls, map_last_ipa;
static uint64_t f_translate(void *c, uint64_t ipa)
{
    (void)c;
    return ipa >= RAM_BASE && ipa < RAM_END ? ipa : 0;
}
static bool f_map(void *c, uint64_t window_ipa, uint64_t pa)
{
    (void)c; (void)pa;
    map_calls++;
    map_last_ipa = window_ipa;
    return true;
}
static void f_sync(void *c, bool inv) { (void)c; (void)inv; }
static bool f_busy(void *c, uint64_t pa) { (void)c; (void)pa; return false; }
static const struct hv_agx_pool_window_ops fops = {NULL, f_translate, f_map, f_sync, f_busy};

static void window_walk(uint64_t window, const char *name)
{
    struct hv_agx_pool_window w;
    uint64_t *pages = calloc(1, hv_agx_pool_window_pages_bytes(window));
    uint64_t *present = calloc(1, hv_agx_pool_window_present_bytes(RAM_BYTES));
    uint64_t v = 0, chunk = UINT64_C(0x40000000), src = RAM_BASE, n;

    map_calls = 0;
    CHECK(pages && present && hv_agx_pool_window_init(&w, POOL_IPA, window, RAM_BASE, RAM_BYTES,
                                                      pages, present, &fops),
          "%s: window init at 0x%llx", name, (unsigned long long)POOL_IPA);
    CHECK(hv_agx_pool_window_mmio(&w, AGX_POOL_WINDOW_REG_CAPACITY, &v, false, 3) && v == window,
          "%s: CAPACITY register reads 0x%llx", name, (unsigned long long)v);
    for (n = 0; n < window / chunk; n++, src += chunk)
        if (hv_agx_pool_window_map_append(&w, src, chunk) != AgxPoolWindowOk)
            break;
    CHECK(n == window / chunk && w.mapped == window,
          "%s: MAP_APPEND of %llu x 1 GiB fills the window (mapped 0x%llx)", name,
          (unsigned long long)n, (unsigned long long)w.mapped);
    CHECK(map_last_ipa == POOL_IPA + window - AGX_POOL_WINDOW_PAGE,
          "%s: last stage-2 page 0x%llx = window end - 16 KiB", name, (unsigned long long)map_last_ipa);
    CHECK(hv_agx_pool_window_map_append(&w, src, AGX_POOL_WINDOW_PAGE) == AgxPoolWindowCapacity,
          "%s: one page more answers Capacity", name);
    CHECK(hv_agx_pool_window_unmap_range(&w, window - chunk, chunk) == AgxPoolWindowOk &&
          w.mapped == window - chunk,
          "%s: UNMAP_RANGE of the last 1 GiB (offset 0x%llx)", name, (unsigned long long)(window - chunk));
    CHECK(hv_agx_pool_window_map_at(&w, window - chunk, src, chunk) == AgxPoolWindowOk &&
          w.mapped == window,
          "%s: MAP_AT the last 1 GiB again", name);
    CHECK(hv_agx_pool_window_unmap_all(&w) == AgxPoolWindowOk && w.mapped == 0, "%s: UNMAP_ALL", name);
    free(pages);
    free(present);
}

int main(void)
{
    uint64_t g262u_wanted = (UINT64_C(0x100000000) + UINT64_C(0x20000000)) / HV_AGX_GPUVA_V5_PAGE;
    uint64_t need4 = bytes_needed(NWOAS_AGX_POOL_DEFAULT_BYTES, RAM_BYTES);
    struct { uint32_t units; const char *name; } sizes[] = {{0, "default"}, {64, "4096 explicit"},
                                                           {96, "6144"}, {128, "8192"}};

    /* 1. default = g262U */
    CHECK(nwoas_agx_pool_units(DAILY_FLAGS) == 0 && nwoas_agx_pool_bytes(DAILY_FLAGS) == UINT64_C(0x100000000),
          "daily flags 0x2 -> 0 units -> 0x100000000 (g262U HV_AGX_POOL_WINDOW_CAPACITY)");
    CHECK(nwoas_agx_pool_size_check(DAILY_FLAGS, POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_OK &&
          nwoas_agx_pool_size_check(DAILY_FLAGS, 0, 36) == NWOAS_AGX_POOL_SIZE_OK &&
          nwoas_agx_pool_size_check(DAILY_FLAGS, POOL_IPA, 0) == NWOAS_AGX_POOL_SIZE_OK &&
          nwoas_agx_pool_size_check(0x7u, UINT64_C(0xF00000000), 36) == NWOAS_AGX_POOL_SIZE_OK,
          "0 units: no new check (pool off, no vaddr_bits, any IPA all pass as in g262U)");
    CHECK(NWOAS_AGX_BROKER_EXTRA_BYTES_S283 == UINT64_C(0x20000000) &&
          nwoas_agx_pool_broker_pages(nwoas_agx_pool_bytes(DAILY_FLAGS), RAM_BYTES) == g262u_wanted &&
          g262u_wanted == 294912,
          "default broker table 294912 pages (log: GPU broker table 294912 system pages)");
    CHECK(hv_agx_gpuva_v5_storage_bytes(294912) == 23937024,
          "default broker storage 23937024 bytes (log: (23937024 bytes))");
    CHECK(nwoas_agx_pool_l3_tables(UINT64_C(0x100000000)) == (UINT64_C(0x100000000) >> 25) &&
          hv_agx_pool_window_pages_bytes(UINT64_C(0x100000000)) == 0x200000,
          "default: 128 stage-2 L3 tables, 2 MiB page array (g262U expressions)");
    CHECK((DAILY_FLAGS & ~(0x7u | NWOAS_AGX_CFG_POOL_UNITS_MASK)) == 0 &&
          (units_flags(96) & ~0x7u) != 0,
          "g262U flags check (~0x7) rejects a sized config; g283A accepts bits 8..15");

    /* 2. sizes */
    printf("\n%-14s %10s %12s %14s %14s %8s %14s\n", "size", "MiB", "window end", "broker pages",
           "broker bytes", "L3 tbl", "heap need +B");
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        uint32_t f = units_flags(sizes[i].units);
        uint64_t win = nwoas_agx_pool_bytes(f);
        uint64_t bp = nwoas_agx_pool_broker_pages(win, RAM_BYTES);
        printf("%-14s %10llu %#12llx %14llu %14zu %8llu %14lld\n", sizes[i].name,
               (unsigned long long)(win >> 20), (unsigned long long)(POOL_IPA + win),
               (unsigned long long)bp, hv_agx_gpuva_v5_storage_bytes((unsigned)bp),
               (unsigned long long)nwoas_agx_pool_l3_tables(win),
               (long long)(bytes_needed(win, RAM_BYTES) - need4));
    }
    printf("\n");
    CHECK(nwoas_agx_pool_bytes(units_flags(96)) == UINT64_C(0x180000000) &&
          nwoas_agx_pool_size_check(units_flags(96), POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_OK,
          "6144 MiB at 0xd00000000 accepted (end 0xe80000000)");
    CHECK(nwoas_agx_pool_broker_pages(UINT64_C(0x180000000), RAM_BYTES) == 425984 &&
          (425984 * HV_AGX_GPUVA_V5_PAGE >> 20) == 6656,
          "6144: broker table 425984 pages = 6656 MiB (window + 512)");
    CHECK(nwoas_agx_pool_size_check(units_flags(128), POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_OK &&
          POOL_IPA + nwoas_agx_pool_bytes(units_flags(128)) == NWOAS_AGX_POOL_VGIC36_BASE,
          "8192 MiB at 0xd00000000 accepted: ends exactly at the vGIC distributor 0xF00000000");
    CHECK(nwoas_agx_pool_broker_pages(UINT64_C(0x200000000), RAM_BYTES) == 557056,
          "8192: broker table 557056 pages = 8704 MiB");

    /* 3. refusals (sized configs only) */
    CHECK(nwoas_agx_pool_size_check(units_flags(129), POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_VGIC,
          "8256 MiB at 0xd00000000 refused: overlaps the vGIC");
    CHECK(nwoas_agx_pool_size_check(units_flags(255), POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_IPA_TOP,
          "16320 MiB (largest encodable) at 0xd00000000 refused: past BIT(36) = 0x1000000000");
    CHECK(nwoas_agx_pool_size_check(units_flags(63), POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_TOO_SMALL &&
          nwoas_agx_pool_size_check(units_flags(1), POOL_IPA, 36) == NWOAS_AGX_POOL_SIZE_TOO_SMALL,
          "below 4096 MiB refused");
    CHECK(nwoas_agx_pool_size_check(units_flags(96), 0, 36) == NWOAS_AGX_POOL_SIZE_NO_IPA,
          "size without a pool IPA refused");
    CHECK(nwoas_agx_pool_size_check(units_flags(96), POOL_IPA + 0x4000, 36) == NWOAS_AGX_POOL_SIZE_ALIGN,
          "IPA not 32 MiB aligned refused");
    CHECK(nwoas_agx_pool_size_check(units_flags(96), UINT64_C(0xF40000000), 36) == NWOAS_AGX_POOL_SIZE_IPA_TOP &&
          nwoas_agx_pool_size_check(units_flags(96), POOL_IPA, 0) == NWOAS_AGX_POOL_SIZE_IPA_TOP,
          "past BIT(36) or vaddr_bits unknown refused");
    CHECK(nwoas_agx_pool_size_check(units_flags(96), UINT64_C(0xE00000000), 36) == NWOAS_AGX_POOL_SIZE_VGIC,
          "6144 MiB at 0xe00000000 refused (would cover 0xF00000000)");
    CHECK(nwoas_agx_pool_size_check(units_flags(96), UINT64_C(0x5000000000) - 0x100000000, 42) ==
              NWOAS_AGX_POOL_SIZE_VGIC,
          "42-bit layout: overlap with the 0x5000000000 vGIC refused");
    CHECK(nwoas_agx_pool_size_check(units_flags(96), UINT64_C(0xc00000000), 36) == NWOAS_AGX_POOL_SIZE_OK,
          "6144 MiB at 0xc00000000 passes this check (RAM/stage-2 checks come later in the HV)");

    /* 4. heap budget against the 11-27 boot */
    {
        uint64_t used = HEAP_AFTER - HEAP_BEFORE, room = HEAP_LIMIT - HEAP_AFTER;
        int64_t d6 = (int64_t)(bytes_needed(UINT64_C(0x180000000), RAM_BYTES) - need4);
        int64_t d8 = (int64_t)(bytes_needed(UINT64_C(0x200000000), RAM_BYTES) - need4);
        printf("\nheap at install (g262U, 11-27 09:18): used %llu B, room after install %llu B; "
               "extra for 6144 %lld B, 8192 %lld B\n\n",
               (unsigned long long)used, (unsigned long long)room, (long long)d6, (long long)d8);
        CHECK(d6 > 0 && (uint64_t)d6 < room && (uint64_t)d8 < room,
              "6144 and 8192 extra heap fit in the room the 4 GiB boot left (budget check is need vs limit-heap_now)");
    }

    /* 5. hv_agx_pool_window.c above 4 GiB */
    window_walk(UINT64_C(0x100000000), "4096");
    window_walk(UINT64_C(0x180000000), "6144");
    window_walk(UINT64_C(0x200000000), "8192");

    printf("POOL SIZE TEST: %s (%d/%d)\n", fails ? "FAIL" : "PASS", total - fails, total);
    return fails ? 1 : 0;
}
