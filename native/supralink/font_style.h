#ifndef SUPRALINK_FONT_STYLE_H
#define SUPRALINK_FONT_STYLE_H
#include "guest_io.h"

// Options > Display > Fonts. Only an explicit GT7 Bold selection overrides Standard.
namespace fonts {
#if __STDC_HOSTED__
typedef FILE File;
#else
typedef void File;
#endif
inline bool load(const char* path) {
    File* f=fopen(path,"rb");
    if(!f) return false;
    unsigned style=0;
    char extra;
    const bool bold=fread(&style,sizeof style,1,f)==1 && style==1 && !fread(&extra,1,1,f);
    fclose(f);
    return bold;
}
inline bool save(const char* path,const char* temporary,bool bold) {
    File* f=fopen(temporary,"wb");
    if(!f) return false;
    const unsigned style=bold?1u:0u;
    const bool written=fwrite(&style,sizeof style,1,f)==1;
    return fclose(f)==0 && written && rename(temporary,path)==0;
}
}
#endif
