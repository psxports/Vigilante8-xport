#include "online.h"

#if USE_NET
    #include <string.h>

void online_defaults(NET_SESSION_SETTINGS *settings)
{
    net_session_defaults(settings);
    settings->score_limit = 10;
}

NET_SESSION *online_open(const char *endpoint)
{
    static const NET_SESSION_CONFIG config = {
        "v8", "V8DM", "V8NP", "V8LN", 17, 10, 13, 0x414E4C56, 37818, xport_frame, 0, 1
    };
    return net_session_open(&config, endpoint ? endpoint : "https://xport-net.xproger.workers.dev");
}

NET_SESSION *online_browser_open(ONLINE_BROWSER *browser, const char *endpoint)
{
    memset(browser, 0, sizeof(*browser));
#if defined(AP_WIN)
    browser->local = online_open("lan");
    browser->next_scan = xport_frame() + FIELD_RATE * 5;
    if (endpoint && !strcmp(endpoint, "lan"))
        return browser->local;
#endif
    browser->directory = online_open(endpoint);
    return browser->directory ? browser->directory : browser->local;
}

void online_browser_refresh(ONLINE_BROWSER *browser)
{
    if (browser->directory)
        net_session_refresh(browser->directory);
    browser->next_scan = 0;
}

static void online_browser_merge(ONLINE_BROWSER *browser, NET_SESSION *source)
{
    if (!source)
        return;
    const NET_SESSION_VIEW *view = net_session_view(source);
    for (uint32 i = 0; i < view->room_count; ++i)
    {
        const NET_SESSION_ROOM *room = &view->rooms[i];
        uint32 row = 0;
        while (row < browser->count && strcmp(browser->rooms[row]->directory.id, room->directory.id))
        {
            ++row;
        }
        if (row == browser->count)
        {
            browser->rooms[row] = room;
            browser->routes[row] = source;
            ++browser->count;
        }
    }
}

void online_browser_poll(ONLINE_BROWSER *browser)
{
    if (browser->directory)
        net_session_poll(browser->directory);
#if defined(AP_WIN)
    uint64 now = xport_frame();
    if (browser->local)
        net_session_poll(browser->local);
    // keep the previous LAN addresses usable until the next sweep has replies
    if (!browser->scan && now >= browser->next_scan)
    {
        browser->scan = online_open("lan");
        browser->scan_end = now + FIELD_RATE;
        browser->next_scan = now + FIELD_RATE * 5;
    }
    if (browser->scan)
    {
        net_session_poll(browser->scan);
        if (now >= browser->scan_end)
        {
            net_session_close(browser->local);
            browser->local = browser->scan;
            browser->scan = NULL;
        }
    }
#endif
    browser->count = 0;
    online_browser_merge(browser, browser->local);
    online_browser_merge(browser, browser->directory);
}

NET_SESSION *online_browser_host(const ONLINE_BROWSER *browser)
{
    if (browser->directory && (!browser->local || net_session_directory_ready(browser->directory)))
        return browser->directory;
    return browser->local;
}

void online_browser_close(ONLINE_BROWSER *browser)
{
    net_session_close(browser->directory);
    net_session_close(browser->local);
    net_session_close(browser->scan);
    memset(browser, 0, sizeof(*browser));
}
#endif
