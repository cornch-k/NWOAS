/* SPDX-License-Identifier: MIT */
/* NWOAS S285 host test (no device): src/nwoas_hpd_watch.h of m1n1-g285A.
 *   cc -std=gnu11 -Wall -Wextra -Werror -I<src-g285A/src> test_hpd_watch.c -o t && ./t
 * 1. fix == 0 is g284A: ref_finish() below is display.c of g284A lines 1737-1761
 *    (nwsvc_watch_finish) with nwsvc_watch_drain()'s "powered = false" (1773-1776) as the
 *    `powered` argument and nwsvc_watch_reconnect() (1722-1735) / the reconnect end in
 *    display_nwoas_svc_watch_tick() (1796-1797) / the S284 restore failure (2267) as
 *    outside events.  Every sequence of 3 steps over the input domain, then random ones.
 * 2. Each switch on its own and both together, by scenario.
 * 3. The record decision (first / change / aux / heartbeat / line budgets). */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nwoas_hpd_watch.h"

static int fails, total;
#define CHECK(c, ...)                                                                              \
    do {                                                                                           \
        total++;                                                                                   \
        if (!(c)) {                                                                                \
            fails++;                                                                               \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                            \
            printf(__VA_ARGS__);                                                                   \
            printf("\n");                                                                          \
        }                                                                                          \
    } while (0)

/* ---------- g284A transcription ---------- */
struct ref {
    bool watch_lost;
    int watch_tcnt;
};
enum { OUT_NONE = 0, OUT_PRINT_DISCONNECTED, OUT_RECONNECT, OUT_ERROR };

static int ref_finish(struct ref *s, int hpd, int tcnt, int ccnt, bool powered)
{
    if (hpd < 0)
        return OUT_ERROR;
    if (!(hpd > 0 && tcnt > 0 && ccnt > 0)) {
        int out = !s->watch_lost ? OUT_PRINT_DISCONNECTED : OUT_NONE;
        s->watch_lost = true;
        return out;
    }
    bool changed = s->watch_lost || (s->watch_tcnt && tcnt != s->watch_tcnt);
    s->watch_tcnt = tcnt;
    if (changed && powered)
        return OUT_RECONNECT;
    return OUT_NONE;
}

static int new_out(enum nwoas_hpdw_action a)
{
    switch (a) {
    case NWOAS_HPDW_ERROR:
        return OUT_ERROR;
    case NWOAS_HPDW_LOST_NEW:
        return OUT_PRINT_DISCONNECTED;
    case NWOAS_HPDW_RECONNECT:
        return OUT_RECONNECT;
    default:
        return OUT_NONE;
    }
}

/* one step: an answer, or an outside "lost = true" (S284 restore failure) */
struct step {
    int kind; /* 0 answer, 1 outside lost */
    int hpd, tcnt, ccnt;
    bool powered;
    int reconnect; /* if a reconnect runs: 0 start fails, 1 done, 2 start ok then fails */
};

static const int HPDS[] = {-1, 0, 1};
static const int TCNTS[] = {0, 33, 45};
static const int CCNTS[] = {0, 35, 36};
#define NSTEP (3 * 3 * 3 * 2 * 3 + 1)

static struct step step_n(int n)
{
    struct step s = {0};
    if (n == NSTEP - 1) {
        s.kind = 1;
        return s;
    }
    s.reconnect = n % 3;
    n /= 3;
    s.powered = n % 2;
    n /= 2;
    s.ccnt = CCNTS[n % 3];
    n /= 3;
    s.tcnt = TCNTS[n % 3];
    n /= 3;
    s.hpd = HPDS[n % 3];
    return s;
}

static void apply_reconnect(bool *lost, int how)
{
    *lost = how != 1; /* start fails -> true; done -> false; done FAILED -> true */
}

static bool run_pair(const struct step *seq, int len, unsigned int fix_for_new, bool verbose)
{
    struct ref r = {0};
    struct nwoas_hpd_watch w = {0};
    for (int i = 0; i < len; i++) {
        const struct step *s = &seq[i];
        if (s->kind == 1) {
            r.watch_lost = true;
            w.lost = true;
            continue;
        }
        int a = ref_finish(&r, s->hpd, s->tcnt, s->ccnt, s->powered);
        unsigned int why;
        enum nwoas_hpdw_action act =
            nwoas_hpdw_decide(&w, s->hpd, s->tcnt, s->ccnt, s->powered, fix_for_new, &why);
        int b = new_out(act);
        if (a == OUT_RECONNECT)
            apply_reconnect(&r.watch_lost, s->reconnect);
        if (b == OUT_RECONNECT) {
            w.deferred = false; /* as nwsvc_watch_reconnect() */
            apply_reconnect(&w.lost, s->reconnect);
        }
        if (a != b || r.watch_lost != w.lost || r.watch_tcnt != w.tcnt) {
            if (verbose)
                printf("  step %d: hpd=%d t=%d c=%d powered=%d: ref out %d lost %d tcnt %d / new "
                       "out %d lost %d tcnt %d\n",
                       i, s->hpd, s->tcnt, s->ccnt, s->powered, a, r.watch_lost, r.watch_tcnt, b,
                       w.lost, w.tcnt);
            return false;
        }
    }
    return true;
}

static void test_equivalence(void)
{
    struct step seq[40];
    long n = 0, bad = 0;
    for (int a = 0; a < NSTEP; a++)
        for (int b = 0; b < NSTEP; b++)
            for (int c = 0; c < NSTEP; c++) {
                seq[0] = step_n(a);
                seq[1] = step_n(b);
                seq[2] = step_n(c);
                n++;
                if (!run_pair(seq, 3, 0, bad < 3))
                    bad++;
            }
    CHECK(bad == 0, "fix=0 vs g284A: %ld of %ld 3-step sequences differ", bad, n);
    printf("ok   fix=0 equals g284A on all %ld 3-step sequences (%d inputs per step)\n", n, NSTEP);
    srand(285);
    long rn = 0, rbad = 0;
    for (int k = 0; k < 400000; k++) {
        for (int i = 0; i < 40; i++)
            seq[i] = step_n(rand() % NSTEP);
        rn++;
        if (!run_pair(seq, 40, 0, rbad < 3))
            rbad++;
    }
    CHECK(rbad == 0, "fix=0 vs g284A: %ld of %ld random 40-step sequences differ", rbad, rn);
    printf("ok   fix=0 equals g284A on %ld random 40-step sequences\n", rn);
    /* the switches must be able to differ (else the test above would not see them) */
    long d1 = 0, d2 = 0;
    for (int a = 0; a < NSTEP; a++)
        for (int b = 0; b < NSTEP; b++)
            for (int c = 0; c < NSTEP; c++) {
                seq[0] = step_n(a);
                seq[1] = step_n(b);
                seq[2] = step_n(c);
                d1 += !run_pair(seq, 3, NWOAS_HPDW_FIX_CCNT, false);
                d2 += !run_pair(seq, 3, NWOAS_HPDW_FIX_DEFER, false);
            }
    CHECK(d1 > 0 && d2 > 0, "each switch changes some sequence (ccnt %ld, defer %ld)", d1, d2);
    printf("ok   sequences that differ from g284A: colour-count %ld, drain-defer %ld\n", d1, d2);
}

static enum nwoas_hpdw_action D(struct nwoas_hpd_watch *w, int hpd, int t, int c, bool p,
                                unsigned fix, unsigned *why)
{
    return nwoas_hpdw_decide(w, hpd, t, c, p, fix, why);
}

static void test_scenarios(void)
{
    struct nwoas_hpd_watch w;
    unsigned why;

    /* 11-27 20:3x log: disconnected (hpd 0, modes 45/0) -> reconnected (45) */
    memset(&w, 0, sizeof(w));
    CHECK(D(&w, 1, 45, 35, true, 0, &why) == NWOAS_HPDW_SAME, "baseline");
    CHECK(D(&w, 0, 45, 0, true, 0, &why) == NWOAS_HPDW_LOST_NEW, "hpd 0, 45/0 -> disconnected");
    CHECK(D(&w, 0, 45, 0, true, 0, &why) == NWOAS_HPDW_LOST, "again: no second line");
    CHECK(D(&w, 1, 45, 35, true, 0, &why) == NWOAS_HPDW_RECONNECT && why == NWOAS_HPDW_WHY_LOST,
          "back -> reconnect (hpd was low)");

    /* colour count 0 alone (hpd 1, timing count unchanged) is "lost" already in g284A */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, 0, &why);
    CHECK(D(&w, 1, 45, 0, true, 0, &why) == NWOAS_HPDW_LOST_NEW, "ccnt 0 with hpd 1 -> lost (g284A)");
    CHECK(D(&w, 1, 45, 35, true, 0, &why) == NWOAS_HPDW_RECONNECT, "ccnt back -> reconnect (g284A)");

    /* values that never change: nothing, with or without switches */
    memset(&w, 0, sizeof(w));
    for (int i = 0; i < 10; i++)
        CHECK(D(&w, 1, 45, 35, true, NWOAS_HPDW_FIX_CCNT | NWOAS_HPDW_FIX_DEFER, &why) ==
                  NWOAS_HPDW_SAME,
              "constant answers: nothing (%d)", i);

    /* FIX_CCNT: 35 -> 36 */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, 0, &why);
    CHECK(D(&w, 1, 45, 36, true, 0, &why) == NWOAS_HPDW_SAME, "ccnt 35->36 without switch: same");
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, NWOAS_HPDW_FIX_CCNT, &why);
    CHECK(D(&w, 1, 45, 36, true, NWOAS_HPDW_FIX_CCNT, &why) == NWOAS_HPDW_RECONNECT &&
              why == NWOAS_HPDW_WHY_CCNT,
          "ccnt 35->36 with FIX_CCNT: reconnect, why=ccnt");
    CHECK(D(&w, 1, 45, 36, true, NWOAS_HPDW_FIX_CCNT, &why) == NWOAS_HPDW_SAME, "then same");
    /* first connected answer never counts as a change (tcnt/ccnt 0 = unknown) */
    memset(&w, 0, sizeof(w));
    CHECK(D(&w, 1, 45, 35, true, NWOAS_HPDW_FIX_CCNT, &why) == NWOAS_HPDW_SAME, "first answer: same");

    /* drain reads a timing-count change: g284A drops it */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, 0, &why);
    CHECK(D(&w, 1, 33, 35, false, 0, &why) == NWOAS_HPDW_SWALLOWED, "drain 45->33: swallowed");
    CHECK(D(&w, 1, 33, 35, true, 0, &why) == NWOAS_HPDW_SAME, "next answer: nothing (g284A)");
    /* ... FIX_DEFER keeps it */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, NWOAS_HPDW_FIX_DEFER, &why);
    CHECK(D(&w, 1, 33, 35, false, NWOAS_HPDW_FIX_DEFER, &why) == NWOAS_HPDW_DEFERRED && w.deferred,
          "drain 45->33 with FIX_DEFER: deferred");
    CHECK(D(&w, 1, 33, 35, true, NWOAS_HPDW_FIX_DEFER, &why) == NWOAS_HPDW_RECONNECT &&
              why == NWOAS_HPDW_WHY_DEFERRED,
          "next answer: reconnect (kept)");
    /* deferred survives a disconnect and is then redone once */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, NWOAS_HPDW_FIX_DEFER, &why);
    D(&w, 1, 33, 35, false, NWOAS_HPDW_FIX_DEFER, &why);
    CHECK(D(&w, 0, 33, 0, true, NWOAS_HPDW_FIX_DEFER, &why) == NWOAS_HPDW_LOST_NEW, "then lost");
    CHECK(D(&w, 1, 33, 35, true, NWOAS_HPDW_FIX_DEFER, &why) == NWOAS_HPDW_RECONNECT &&
              why == (NWOAS_HPDW_WHY_LOST | NWOAS_HPDW_WHY_DEFERRED),
          "back: one reconnect for both");
    /* hpd low read by a drain is kept by g284A (lost persists) */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, 0, &why);
    CHECK(D(&w, 0, 45, 0, false, 0, &why) == NWOAS_HPDW_LOST_NEW, "drain sees hpd 0: lost");
    CHECK(D(&w, 1, 45, 35, false, 0, &why) == NWOAS_HPDW_KEPT, "drain sees it back: kept");
    CHECK(D(&w, 1, 45, 35, true, 0, &why) == NWOAS_HPDW_RECONNECT, "next answer: reconnect");
    /* errors change nothing */
    memset(&w, 0, sizeof(w));
    D(&w, 1, 45, 35, true, 3, &why);
    struct nwoas_hpd_watch before = w;
    CHECK(D(&w, -1, 0, 0, true, 3, &why) == NWOAS_HPDW_ERROR && !memcmp(&before, &w, sizeof(w)),
          "error: state unchanged");
    printf("ok   scenarios (%d checks so far)\n", total);
}

static void test_record(void)
{
    struct nwoas_hpdw_rec r;
    memset(&r, 0, sizeof(r));
    unsigned long polls = 0;
    CHECK(nwoas_hpdw_record(&r, 1, 45, 35, 0x0c000000, 0, ++polls) == NWOAS_HPDW_REC_FIRST, "first");
    CHECK(nwoas_hpdw_record(&r, 1, 45, 35, 0x0c000000, 0, ++polls) == NWOAS_HPDW_REC_NONE, "same");
    CHECK(nwoas_hpdw_record(&r, 0, 45, 0, 0x0c000000, 0, ++polls) == NWOAS_HPDW_REC_CHANGE, "change");
    CHECK(nwoas_hpdw_record(&r, 0, 45, 0, 0x0c000000, 0, ++polls) == NWOAS_HPDW_REC_NONE, "same 2");
    CHECK(nwoas_hpdw_record(&r, 1, 45, 35, 0x0c000000, 0, ++polls) == NWOAS_HPDW_REC_CHANGE, "back");
    CHECK(nwoas_hpdw_record(&r, 1, 45, 35, 0x0c000001, 0, ++polls) == NWOAS_HPDW_REC_AUX, "pad");
    CHECK(nwoas_hpdw_record(&r, 1, 45, 35, 0x0c000001, 1, ++polls) == NWOAS_HPDW_REC_AUX, "unsol");
    CHECK(nwoas_hpdw_record(&r, -1, 0, 0, 0xffffff, 1, ++polls) == NWOAS_HPDW_REC_CHANGE, "error");
    /* heartbeat on every 300th answer, even if nothing changed */
    int hb = 0, other = 0;
    while (polls < 3000) {
        enum nwoas_hpdw_rec_kind k = nwoas_hpdw_record(&r, -1, 0, 0, 0xffffff, 1, ++polls);
        hb += k == NWOAS_HPDW_REC_HEARTBEAT;
        other += k != NWOAS_HPDW_REC_HEARTBEAT && k != NWOAS_HPDW_REC_NONE;
    }
    CHECK(hb == 10 && other == 0, "3000 answers: 10 heartbeats (%d), no other line (%d)", hb, other);
    /* flapping: change lines stop at the budget, heartbeats go on */
    memset(&r, 0, sizeof(r));
    polls = 0;
    int ch = 0;
    hb = 0;
    for (int i = 0; i < 3000; i++) {
        enum nwoas_hpdw_rec_kind k = nwoas_hpdw_record(&r, i & 1, 45, (i & 1) ? 35 : 0, 0, 0, ++polls);
        ch += k == NWOAS_HPDW_REC_CHANGE;
        hb += k == NWOAS_HPDW_REC_HEARTBEAT;
    }
    CHECK(ch == NWOAS_HPDW_CHANGE_LINES, "flapping: %d change lines (budget %u)", ch,
          NWOAS_HPDW_CHANGE_LINES);
    CHECK(hb >= 9, "flapping: heartbeats continue after the budget (%d)", hb);
    memset(&r, 0, sizeof(r));
    polls = 0;
    int ax = 0;
    for (int i = 0; i < 100; i++)
        ax += nwoas_hpdw_record(&r, 1, 45, 35, (unsigned)i, 0, ++polls) == NWOAS_HPDW_REC_AUX;
    CHECK(ax == NWOAS_HPDW_AUX_LINES, "aux budget %d", ax);
    printf("ok   record decision\n");
}

int main(void)
{
    test_equivalence();
    test_scenarios();
    test_record();
    printf("HPD WATCH TEST: %s (%d/%d)\n", fails ? "FAIL" : "PASS", total - fails, total);
    return fails ? 1 : 0;
}
