/* Fork addition: automatic download housekeeping on top of the existing downloads (phone/downloads.c); no second system.
     dlNextN        "off" | 1 | 2 | 3 | 5 | 10   keep the next N aired episodes of a series downloaded, once you
                    watch an episode of a series you already have downloads of (the downloads' own Wi-Fi-only
                    and quality settings apply: they are the same queue)
     dlKeepWatched  "off" | "0" | "1" | "7" | "30"   delete a downloaded episode that is watched, that many days
                    after the app first saw it watched ("0": at once, but never while it plays)
   Episodes shared with another entry's file (a season pack) are never deleted. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "phone/phone.h"
#include "core/store.h"
#include "core/stremio.h"
#include "core/app.h"
#include "core/i18n.h"
#include "core/json.h"

extern const char *player_vid(void);
extern int  ph_dl_count(void);
extern const Dl *ph_dl_get(int i);
extern void ph_dl_remove(int i);
extern void ph_download_group(const Item *it, const char *const *vids, const char *const *eps, int n, const char *group);

/* ---- keep the next N ---- */
typedef struct { int rank, s, e; char id[SB_VID], nm[200]; } Ep;
static int ep_cmp(const void *a, const void *b) { return ((const Ep *)a)->rank - ((const Ep *)b)->rank; }

void autodl_episode_started(const char *id, const char *type, const char *name, const char *poster, const cJSON *meta, const char *curVid) {
  static char lastKey[SB_VID + SB_ID + 2];
  const char *ns = store_get("dlNextN", "off"); int n = atoi(ns); if (n <= 0 || !meta || !id || !*id || strcmp(type, "series")) return;
  char key[sizeof lastKey]; snprintf(key, sizeof key, "%s|%s", id, curVid); if (!strcmp(key, lastKey)) return; snprintf(lastKey, sizeof lastKey, "%s", key); /* (once per episode played: a failed one is not asked again by it) */
  extern int ph_dl_done_any(const char *id); if (!ph_dl_done_any(id)) return; /* only a series you already download from */
  const cJSON *videos = cJSON_GetObjectItemCaseSensitive(meta, "videos"); if (!cJSON_IsArray(videos)) return;
  extern int lib_ep_rank(const cJSON *videos, const char *vid, int *season); int cs = 0, cur = lib_ep_rank(videos, curVid, &cs); if (cur < 0) return;
  static Ep eps[600]; int ne = 0; const cJSON *v; time_t now = time(NULL);
  cJSON_ArrayForEach(v, videos) { if (ne >= 600) break; int se = (int)js_num(v, "season", -1), ep = (int)js_num(v, "episode", -1); if (se <= 0 || ep < 0) continue; /* (specials left out) */
    const char *vid = js_str(v, "id", ""); if (!*vid) continue; int s2 = 0, r = lib_ep_rank(videos, vid, &s2); if (r <= cur) continue;
    const char *rel = js_str(v, "released", ""); struct tm tm; memset(&tm, 0, sizeof tm); if (strlen(rel) >= 10 && sscanf(rel, "%d-%d-%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday) == 3) { tm.tm_year -= 1900; tm.tm_mon--; if (timegm(&tm) > now) continue; } /* (not out yet) */
    Ep *x = &eps[ne++]; x->rank = r; x->s = se; x->e = ep; snprintf(x->id, sizeof x->id, "%s", vid); snprintf(x->nm, sizeof x->nm, "%s", js_str(v, "name", js_str(v, "title", ""))); }
  if (!ne) return; qsort(eps, (size_t)ne, sizeof eps[0], ep_cmp); if (n > ne) n = ne;
  static const char *vs[16], *es[16]; static char lb[16][240]; if (n > 16) n = 16; int k = 0;
  for (int i = 0; i < n; i++) { extern int ph_dl_local_has(const char *id, const char *vid); extern const Dl *ph_dl_find(const char *id, const char *vid); if (ph_dl_find(id, eps[i].id)) continue; /* (already there, in any state: nothing re-queued) */
    snprintf(lb[k], sizeof lb[k], "S%d E%d  %s", eps[i].s, eps[i].e, eps[i].nm); vs[k] = eps[i].id; es[k] = lb[k]; k++; }
  if (!k) return;
  Item it; memset(&it, 0, sizeof it); snprintf(it.id, sizeof it.id, "%s", id); snprintf(it.type, sizeof it.type, "%s", type); snprintf(it.name, sizeof it.name, "%s", name ? name : ""); snprintf(it.poster, sizeof it.poster, "%s", poster ? poster : "");
  snprintf(it.background, sizeof it.background, "%s", js_str(meta, "background", ""));
  fprintf(stderr, "[autodl] %s: keeping the next %d episode(s) downloaded (%d new)\n", id, n, k);
  { extern long long ph_dl_free(void); long long fr = ph_dl_free(); if (fr >= 0 && fr < (2LL << 30)) { fprintf(stderr, "[autodl] %s: not enough storage, nothing queued\n", id); return; } }
  ph_download_group(&it, vs, es, k, "");
}

/* ---- delete watched ---- */
#define MAXW 512
static struct { char key[SB_ID + SB_VID + 2]; long at; } W[MAXW]; static int nw, wLoaded;
static void w_load(void) { if (wLoaded) return; wLoaded = 1; const char *s = store_get("dlWatchedSeen", ""); const char *p = s;
  while (*p && nw < MAXW) { const char *e = strchr(p, ';'); size_t L = e ? (size_t)(e - p) : strlen(p); char tmp[SB_ID + SB_VID + 32]; if (L >= sizeof tmp) L = sizeof tmp - 1; memcpy(tmp, p, L); tmp[L] = 0;
    char *eq = strrchr(tmp, '='); if (eq) { *eq = 0; snprintf(W[nw].key, sizeof W[nw].key, "%s", tmp); W[nw].at = atol(eq + 1); nw++; } if (!e) break; p = e + 1; } }
static void w_save(void) { static char b[MAXW * (SB_ID + SB_VID + 24)]; size_t L = 0; b[0] = 0; for (int i = 0; i < nw; i++) { int w = snprintf(b + L, sizeof b - L, "%s%s=%ld", L ? ";" : "", W[i].key, W[i].at); if (w < 0 || (size_t)w >= sizeof b - L) break; L += (size_t)w; } store_set("dlWatchedSeen", b); }
static long w_seen(const char *key, long now) { for (int i = 0; i < nw; i++) if (!strcmp(W[i].key, key)) return W[i].at; if (nw < MAXW) { snprintf(W[nw].key, sizeof W[nw].key, "%s", key); W[nw].at = now; nw++; w_save(); return now; } return now; }

/* the sweep: every finished watched episode older than that many days goes; returns how many (and the bytes freed) */
static int sweep(long days, long long *freed) { long now = (long)time(NULL); int n = 0; w_load();
  for (int i = ph_dl_count() - 1; i >= 0; i--) {
    const Dl *d = ph_dl_get(i); if (!d || d->state != DL_DONE || !d->file[0] || strcmp(d->type, "series")) continue;
    if (lib_episode_is_watched(d->id, d->vid) != 1) continue; /* (unknown or not watched: kept) */
    int shared = 0; for (int j = 0; j < ph_dl_count(); j++) { const Dl *o = ph_dl_get(j); if (j != i && o && (!strcmp(o->file, d->file) || (o->state == DL_INPACK && !strcmp(o->url, d->url)))) shared = 1; } if (shared) continue;
    const char *pv = player_vid(); if (pv && !strcmp(pv, d->vid)) continue; /* (never while it plays) */
    char key[SB_ID + SB_VID + 2]; snprintf(key, sizeof key, "%s|%s", d->id, d->vid); long at = w_seen(key, now);
    if (now - at >= days * 86400L) { fprintf(stderr, "[autodl] %s %s: watched, deleted after %ld day(s)\n", d->name, d->ep, days); if (freed) *freed += d->size; ph_dl_remove(i); n++; }
  }
  return n; }
void autodl_tick(void) {
  static double last; double t = app_now(); if (t - last < 60) return; last = t;
  const char *ks = store_get("dlKeepWatched", "off"); if (!strcmp(ks, "off")) return; sweep(atol(ks), NULL); }
/* the Storage page's "delete watched now": no waiting, whatever the setting */
int autodl_clear_watched(long long *freed) { if (freed) *freed = 0; return sweep(0, freed); }
