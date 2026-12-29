#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <sapi.h>

// Voice labels only. No synthesis object, recording, registry edits, audio
// playback, token activation, text input or device changes.
static unsigned hex_lcid(LPCWSTR s) {
    unsigned v=0,n=0;
    for (;*s && *s!=L';';++s) {
        unsigned d;
        if (*s>=L'0'&&*s<=L'9') d=*s-L'0';
        else if (*s>=L'a'&&*s<=L'f') d=*s-L'a'+10;
        else if (*s>=L'A'&&*s<=L'F') d=*s-L'A'+10;
        else return 0;
        if (++n>8) return 0;
        v=(v<<4)|d;
    }
    return v;
}
static void put16(unsigned char *p,unsigned n) { p[0]=(unsigned char)(n&255); p[1]=(unsigned char)(n>>8); }

int dotty_sapi_list(unsigned char *out, size_t capacity) {
    ISpObjectTokenCategory *cat=0;
    IEnumSpObjectTokens *tokens=0;
    int answer=-1;
    HRESULT init=CoInitializeEx(0,COINIT_MULTITHREADED);
    if (FAILED(init)) return -1;
    if (!out||capacity<6||capacity>32768) goto done;
    HRESULT hr=CoCreateInstance(&CLSID_SpObjectTokenCategory,0,CLSCTX_INPROC_SERVER,&IID_ISpObjectTokenCategory,(void**)&cat);
    if (FAILED(hr)||!cat) goto done;
    hr=ISpObjectTokenCategory_SetId(cat,SPCAT_VOICES,FALSE);
    if (FAILED(hr)) goto done;
    hr=ISpObjectTokenCategory_EnumTokens(cat,0,0,&tokens);
    if (FAILED(hr)||!tokens) goto done;
    unsigned count=0; size_t pos=6;
    for (;;) {
        ISpObjectToken *token=0; ISpDataKey *attrs=0;
        WCHAR *name=0,*lang=0; WCHAR locale[LOCALE_NAME_MAX_LENGTH]={0};
        ULONG next=0;
        int ok=0;
        hr=IEnumSpObjectTokens_Next(tokens,1,&token,&next);
        if (hr==S_FALSE&&next==0) break;
        if (FAILED(hr)||next!=1||!token) goto done;
        if (count>=128) goto voice_done;
        hr=ISpObjectToken_OpenKey(token,L"Attributes",&attrs);
        if (FAILED(hr)||!attrs) goto voice_done;
        if (FAILED(ISpDataKey_GetStringValue(attrs,L"Name",&name))||!name||!*name) goto voice_done;
        if (FAILED(ISpDataKey_GetStringValue(attrs,L"Language",&lang))||!lang||!*lang) goto voice_done;
        unsigned lcid=hex_lcid(lang);
        if (!lcid || !LCIDToLocaleName(lcid,locale,LOCALE_NAME_MAX_LENGTH,LOCALE_ALLOW_NEUTRAL_NAMES)) goto voice_done;
        int nl=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,name,-1,0,0,0,0);
        int ll=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,locale,-1,0,0,0,0);
        if (nl<=1||nl>2049||ll<=1||ll>129||pos+4+(size_t)nl+(size_t)ll>capacity) goto voice_done;
        put16(out+pos,(unsigned)(nl-1));
        put16(out+pos+2,(unsigned)(ll-1));
        if (WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,name,-1,(char*)out+pos+4,nl,0,0)!=nl) goto voice_done;
        if (WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,locale,-1,(char*)out+pos+4+nl-1,ll,0,0)!=ll) goto voice_done;
        pos+=4+(size_t)nl+(size_t)ll-2;
        ++count;ok=1;
voice_done:
        if(lang)CoTaskMemFree(lang);if(name)CoTaskMemFree(name);
        if(attrs)ISpDataKey_Release(attrs);
        ISpObjectToken_Release(token);
        // Unknown/invalid voice is not silently discarded; ask the caller to
        // fall back to the existing System.Speech enumeration path.
        if(!ok)goto done;
    }
    out[0]='D';out[1]='S';out[2]='V';out[3]='1';
    put16(out+4,count);answer=(int)pos;
done:
    if(tokens)IEnumSpObjectTokens_Release(tokens);
    if(cat)ISpObjectTokenCategory_Release(cat);
    CoUninitialize();return answer;
}
