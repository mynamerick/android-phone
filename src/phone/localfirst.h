/* Fork addition: local-first playback policy. One place decides (a) whether a finished download plays instead of
   a stream, and (b) whether a remote stream may be used at all on the current network. */
#ifndef LOCALFIRST_H
#define LOCALFIRST_H
#include "core/stremio.h"
enum { LF_NET_UNKNOWN, LF_NET_NONE, LF_NET_WIFI, LF_NET_MOBILE };
int  lf_net(void);                                   /* the network now, from what the platform last told */
/* A completed (or in-order, still downloading) local copy of this title/episode, ahead of any stream. 1 = *out is it. */
int  lf_resolve(const char *id, const char *vid, Stream *out);
/* May a remote stream be used now? automatic: an automatic next-episode transition (stricter mobile rule).
   0 = no, *why (if given) is a short message for the user. */
int  lf_remote_allowed(int automatic, const char **why);
int  lf_stream_is_local(const Stream *s);            /* file:// or the phone's own server: no network needed */
int  lf_prefetch_ok(const char *id, const char *nextVid); /* background prefetch for the next episode: allowed? */
#endif
