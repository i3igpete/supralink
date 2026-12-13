#ifndef SUPRALINK_FREE_NOTICE_H
#define SUPRALINK_FREE_NOTICE_H
#include <stdint.h>
#include "guest_io.h"
// The notice that SupraLink is free (artwork/page-9.png, notice_art.py)
// covers the dashboard pages in the first SHOWS head unit starts in which the
// owner opens the dashboard. A seller may close it while installing, so the
// buyer still sees it on the next starts. A tap or swipe on the page only
// closes it, so Got it never reaches the Overview targets below. Turning the
// controller onto another tab or choosing a footer tab closes it and selects
// that tab.
//
// free-notice in the plugin folder counts the starts that showed it to the
// owner: one 32-bit word, as Peak markers. The Windows installer carries it over on an
// update, so only a fresh install shows the notice again.
namespace freenotice {
enum { SHOWS=3 };
#if __STDC_HOSTED__
typedef FILE File;
#else
typedef void File;
#endif
inline unsigned load(const char* path) {
    File* f=fopen(path,"rb");
    if(!f) return 0;
    unsigned shown=0;
    char extra;
    const bool whole=fread(&shown,1,sizeof shown,f)==sizeof shown && !fread(&extra,1,1,f);
    fclose(f);
    // A damaged count shows the notice again rather than never.
    return whole && shown<=SHOWS?shown:0;
}
inline bool save(const char* path,const char* temporary,unsigned shown) {
    if(shown>SHOWS) return false;
    File* f=fopen(temporary,"wb");
    if(!f) return false;
    const bool written=fwrite(&shown,sizeof shown,1,f)==1;
    return fclose(f)==0 && written && rename(temporary,path)==0;
}
// Input within GRACE_MS after the dashboard appears or takes focus leaves the
// notice, so no event of the opening itself hides it before it can be read.
enum { GRACE_MS=800 };
// One instance per plugin lifetime. My Vehicle can show a preview before
// focus arrives, or the HMI can send focus before visibility.
struct Notice {
    bool checked, counted, visible;
    uint64_t since;
    Notice():checked(false),counted(false),visible(false),since(0) {}
    void appear(const char* path,const char* temporary,bool focused,uint64_t now) {
        if(!checked) {
            checked=true;
            visible=load(path)<SHOWS;
        }
        since=now;
        if(focused) opened(path,temporary,now);
    }
    void opened(const char* path,const char* temporary,uint64_t now) {
        if(!visible) return;
        since=now;
        if(counted) return;
        counted=true;
        const unsigned shown=load(path);
        if(shown<SHOWS) save(path,temporary,shown+1);
    }
    bool dismiss(uint64_t now) {
        if(!visible || !counted || now<since+GRACE_MS) return false;
        visible=false;
        return true;
    }
    // A body tap or swipe is consumed even during the opening grace period.
    bool consumeGesture(uint64_t now) {
        if(!visible) return false;
        dismiss(now);
        return true;
    }
    // Filter RHMI echoes before testing the target. A focus gain may be
    // the only event for this detent. Use its time, not the queued paint.
    template<class Footer> bool focusChanged(Footer& footer,unsigned page,bool gained,int current,uint64_t now) {
        if(!footer.focusChanged(page,gained)) return false;
        if(int(page)!=current) dismiss(now);
        return true;
    }
    template<class Footer> bool rotarySelect(Footer& footer,unsigned page,int current,uint64_t now) {
        if(!footer.selects(page)) return false;
        if(int(page)!=current) dismiss(now);
        return true;
    }
};
}
#endif
