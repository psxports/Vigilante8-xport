#ifndef ONLINE_H
#define ONLINE_H

#include "net.h"

#if USE_NET
    #include "input.h"

void online_defaults(NET_SESSION_SETTINGS *settings);
NET_SESSION *online_open(const char *endpoint);

typedef struct ONLINE_BROWSER
{
    NET_SESSION *directory, *local, *scan;
    uint64 next_scan, scan_end;
    uint32 count;
    const NET_SESSION_ROOM *rooms[NET_SESSION_ROOMS * 2];
    NET_SESSION *routes[NET_SESSION_ROOMS * 2];
} ONLINE_BROWSER;

NET_SESSION *online_browser_open(ONLINE_BROWSER *browser, const char *endpoint);
void online_browser_refresh(ONLINE_BROWSER *browser);
void online_browser_poll(ONLINE_BROWSER *browser);
NET_SESSION *online_browser_host(const ONLINE_BROWSER *browser);
void online_browser_close(ONLINE_BROWSER *browser);
#endif
#endif
