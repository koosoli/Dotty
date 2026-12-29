#include <stdio.h>
#include <stdint.h>
#include <io.h>
#include <fcntl.h>
// Test fixture only. Private pipe; no profile/network/child-process API.
uint32_t dotty_fixture_readline(uint8_t *out, uint64_t cap) {
    if(cap!=8192 || !out)return 0;
    _setmode(_fileno(stdin),_O_BINARY);
    uint64_t n=0; int c; int excess=0;
    while ((c=fgetc(stdin))!=EOF) {
        if(c=='\n')return excess?8194:(uint32_t)n+1;
        if(n==cap)excess=1; else out[n++]=(uint8_t)c;
    }
    return 0; // discard incomplete line, even valid JSON
}
uint32_t dotty_fixture_writeline(const uint8_t *p,uint64_t n) {
    if(!p||n==0||n>2048)return 0;
    _setmode(_fileno(stdout),_O_BINARY);
    return fwrite(p,1,(size_t)n,stdout)==n && fflush(stdout)==0;
}
