#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "font_style.h"

int main() {
    char dir[]="/tmp/supralink-fonts-XXXXXX";
    assert(mkdtemp(dir));
    char path[128], temporary[128];
    snprintf(path,sizeof path,"%s/font-style",dir);
    snprintf(temporary,sizeof temporary,"%s/font-style.tmp",dir);

    assert(!fonts::load(path));
    assert(fonts::save(path,temporary,true) && fonts::load(path));
    assert(access(temporary,F_OK)!=0);
    assert(!fonts::save(path,dir,false)); // failed write preserves GT7 Bold
    assert(fonts::load(path));
    assert(fonts::save(path,temporary,false) && !fonts::load(path));

    // Only one complete word equal to 1 selects GT7 Bold.
    for(unsigned length=0;length<=8;++length) {
        const unsigned words[]={length==4?2u:1u,0};
        FILE* f=fopen(path,"wb");
        assert(f && fwrite(words,1,length,f)==length && !fclose(f));
        assert(!fonts::load(path));
    }
    unlink(path);
    rmdir(dir);
    puts("PASS: Fonts persists the selected style and falls back to Standard");
    return 0;
}
