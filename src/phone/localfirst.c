/* Fork addition: local-first playback policy (see localfirst.h). Settings live in the app's own store:
     lfPreferLocal (1)   play a finished download ahead of any stream
     lfAllowFallback (1) stream when there is no local copy
     lfAllowMobile (1)   stream over mobile data
     lfAutoMobile (1)    automatic next-episode streaming over mobile data
     lfOfflineOnly (0)   never use the network for playback
     lfAskMobile (0)     ask (press play again) before the first stream on mobile data
   Defaults keep upstream's behaviour except that downloads are now preferred everywhere. */
#include <string.h>
#include <stdio.h>
#include "phone/localfirst.h"
#include "core/store.h"
#include "core/i18n.h"
#include "core/app.h"

extern const char *crashrep_net(void);

int lf_net(void) {
  const char *n = crashrep_net();
  if (!n || !*n || !strcmp(n, "?")) return LF_NET_UNKNOWN;
  if (!strncmp(n, "none", 4) || strstr(n, "no internet")) return LF_NET_NONE;
  if (!strncmp(n, "mobile", 6)) return LF_NET_MOBILE;
  return LF_NET_WIFI;
}

int lf_stream_is_local(const Stream *s) {
  return !strncmp(s->url, "file:", 5) || !strncmp(s->url, "http://127.0.0.1", 16);
}

int lf_resolve(const char *id, const char *vid, Stream *out) {
  if (!store_bool("lfPreferLocal", 1) || !sb_local_stream) return 0;
  if (!sb_local_stream(id, vid, out)) return 0;
  fprintf(stderr, "[localfirst] %s %s: playing the local copy, no stream looked for\n", id, vid ? vid : "");
  return 1;
}

/* "Ask before streaming over mobile data" (lfAskMobile): the first manual play on mobile data is held with a toast; pressing play
   again within 8 s goes ahead. (An automatic next episode never waits for an answer: lfAutoMobile decides that.) */
static double askArmedAt = -100;
static int policy(int automatic, const char **why, int quiet) {
  const char *w = NULL; int net = lf_net();
  if (store_bool("lfOfflineOnly", 0)) w = T("Offline-only mode is on");
  else if (net == LF_NET_NONE) w = T("No internet connection");
  else if (!store_bool("lfAllowFallback", 1)) w = T("Streaming is turned off in settings");
  else if (net == LF_NET_MOBILE && !store_bool("lfAllowMobile", 1)) w = T("Streaming over mobile data is turned off");
  else if (net == LF_NET_MOBILE && automatic && !store_bool("lfAutoMobile", 1)) w = T("Automatic streaming over mobile data is turned off");
  if (!w && !automatic && !quiet && net == LF_NET_MOBILE && store_bool("lfAskMobile", 0)) {
    if (app_now() - askArmedAt < 8) askArmedAt = -100; else { askArmedAt = app_now(); w = T("This uses mobile data. Press play again to continue"); }
  }
  if (why) *why = w;
  if (w && !quiet) fprintf(stderr, "[localfirst] remote playback refused: %s\n", w);
  return w == NULL;
}
int lf_remote_allowed(int automatic, const char **why) { return policy(automatic, why, 0); }
static int lf_remote_allowed_quiet(int automatic) { return policy(automatic, NULL, 1); }

/* Pre-fetching the next episode's previews uses the network before anyone asked: only when its streams could be used
   and it is not already downloaded. */
int lf_prefetch_ok(const char *id, const char *nextVid) {
  extern int ph_dl_local_has(const char *id, const char *vid); /* a plain lookup: sb_local_stream shows a toast and starts a server, and this runs every frame */
  if (ph_dl_local_has(id, nextVid)) return 0;
  return lf_remote_allowed_quiet(1);
}
