#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <sapi.h>
#include <limits.h>
#include <string.h>

// DSR2 paged memory-only worker, bounded pipe output after successful close. Fixed PCM 22050/mono/16 profile is explicit:
// other profiles unavailable, no output-device negotiation.
#define MAX_PCM 52920000u
#define PACKET 65536u
#define MAX_OWNER 9007199254740991ULL
#define MAX_TEXT 12000u
#define MAX_LABEL 256u
#define MAX_LOCALE 64u
#define HEADER 32u

typedef struct Bounded {
    IStream stream;
    LONG refs;
    ULONG cap, used, pos, committed, page;
    BOOL failed, sealed;
    BYTE *data;
    CRITICAL_SECTION mutex;
} Bounded;
static Bounded *obj(IStream *s){return (Bounded*)s;}
static HRESULT STDMETHODCALLTYPE qi(IStream *s, REFIID id, void **out){
    if(!out)return E_POINTER;*out=0;
    if(!IsEqualIID(id,&IID_IUnknown)&&!IsEqualIID(id,&IID_ISequentialStream)&&!IsEqualIID(id,&IID_IStream))return E_NOINTERFACE;
    *out=s;InterlockedIncrement(&obj(s)->refs);return S_OK;
}
static ULONG STDMETHODCALLTYPE retain(IStream*s){return (ULONG)InterlockedIncrement(&obj(s)->refs);}
static ULONG STDMETHODCALLTYPE release(IStream*s){
    Bounded*b=obj(s);LONG refs=InterlockedDecrement(&b->refs);
    if(!refs){if(b->committed)SecureZeroMemory(b->data,b->committed);VirtualFree(b->data,0,MEM_RELEASE);DeleteCriticalSection(&b->mutex);HeapFree(GetProcessHeap(),0,b);}
    return (ULONG)refs;
}
static HRESULT STDMETHODCALLTYPE read_buf(IStream*s,void*dest,ULONG n,ULONG*got){
    Bounded*b=obj(s);if(got)*got=0;if(!dest&&n)return STG_E_INVALIDPOINTER;
    EnterCriticalSection(&b->mutex);
    ULONG available=b->pos<=b->used?b->used-b->pos:0;
    ULONG count=n<available?n:available;
    if(count)memcpy(dest,b->data+b->pos,count);b->pos+=count;if(got)*got=count;
    LeaveCriticalSection(&b->mutex);return count==n?S_OK:S_FALSE;
}
/* Must hold mutex. Reserve full bounded address span, commit only pages actually
 * written/resized. No physical output or file mapping. OS may page memory. */
static BOOL commit_to(Bounded*b,ULONG required){
 if(required>b->cap||!b->page)return FALSE;if(required<=b->committed)return TRUE;
 ULONG rounded=((required+b->page-1)/b->page)*b->page;
 if(rounded<=b->committed)return FALSE;
 if(!VirtualAlloc(b->data+b->committed,rounded-b->committed,MEM_COMMIT,PAGE_READWRITE))return FALSE;
 b->committed=rounded;return TRUE;
}
static HRESULT STDMETHODCALLTYPE write_buf(IStream*s,const void*src,ULONG n,ULONG*written){
    Bounded*b=obj(s);if(written)*written=0;if(!src&&n)return STG_E_INVALIDPOINTER;
    EnterCriticalSection(&b->mutex);
    if(b->sealed||b->failed||n>b->cap-b->pos||!commit_to(b,b->pos+n)){b->failed=TRUE;LeaveCriticalSection(&b->mutex);return STG_E_MEDIUMFULL;}
    if(b->pos>b->used)memset(b->data+b->used,0,b->pos-b->used);
    if(n)memcpy(b->data+b->pos,src,n);b->pos+=n;if(b->pos>b->used)b->used=b->pos;if(written)*written=n;
    LeaveCriticalSection(&b->mutex);return S_OK;
}
static HRESULT STDMETHODCALLTYPE seek_buf(IStream*s,LARGE_INTEGER delta,DWORD origin,ULARGE_INTEGER*where){
    Bounded*b=obj(s);EnterCriticalSection(&b->mutex);
    LONGLONG base=origin==STREAM_SEEK_SET?0:origin==STREAM_SEEK_CUR?b->pos:origin==STREAM_SEEK_END?b->used:-1;
    if(base<0||delta.QuadPart< -base||delta.QuadPart>(LONGLONG)b->cap-base){b->failed=TRUE;LeaveCriticalSection(&b->mutex);return STG_E_INVALIDFUNCTION;}
    b->pos=(ULONG)(base+delta.QuadPart);if(where)where->QuadPart=b->pos;
    LeaveCriticalSection(&b->mutex);return S_OK;
}
static HRESULT STDMETHODCALLTYPE resize_buf(IStream*s,ULARGE_INTEGER n){
    Bounded*b=obj(s);EnterCriticalSection(&b->mutex);
    if(b->sealed||b->failed||n.QuadPart>b->cap){b->failed=TRUE;LeaveCriticalSection(&b->mutex);return STG_E_MEDIUMFULL;}
    ULONG size=(ULONG)n.QuadPart;
    if(size>b->used&&!commit_to(b,size)){b->failed=TRUE;LeaveCriticalSection(&b->mutex);return STG_E_MEDIUMFULL;}
    if(size>b->used)memset(b->data+b->used,0,size-b->used);
    else if(size<b->used)SecureZeroMemory(b->data+size,b->used-size);
    b->used=size; // COM SetSize does not change seek pointer
    LeaveCriticalSection(&b->mutex);return S_OK;
}
static HRESULT STDMETHODCALLTYPE copy_buf(IStream*s,IStream*d,ULARGE_INTEGER n,ULARGE_INTEGER*r,ULARGE_INTEGER*w){(void)s;(void)d;(void)n;if(r)r->QuadPart=0;if(w)w->QuadPart=0;return E_NOTIMPL;}
static HRESULT STDMETHODCALLTYPE commit_buf(IStream*s,DWORD flags){(void)s;(void)flags;return S_OK;}
static HRESULT STDMETHODCALLTYPE revert_buf(IStream*s){(void)s;return E_NOTIMPL;}
static HRESULT STDMETHODCALLTYPE lock_buf(IStream*s,ULARGE_INTEGER a,ULARGE_INTEGER b,DWORD t){(void)s;(void)a;(void)b;(void)t;return STG_E_INVALIDFUNCTION;}
static HRESULT STDMETHODCALLTYPE stat_buf(IStream*s,STATSTG*st,DWORD flags){
    if(!st)return STG_E_INVALIDPOINTER;if(flags!=STATFLAG_NONAME&&flags!=STATFLAG_DEFAULT)return STG_E_INVALIDFLAG;
    Bounded*b=obj(s);EnterCriticalSection(&b->mutex);memset(st,0,sizeof(*st));
    st->type=STGTY_STREAM;st->cbSize.QuadPart=b->used;st->grfMode=STGM_READWRITE;
    LeaveCriticalSection(&b->mutex);return S_OK;
}
static HRESULT STDMETHODCALLTYPE clone_buf(IStream*s,IStream**out){(void)s;if(out)*out=0;return E_NOTIMPL;}
static IStreamVtbl bounded_vtbl={qi,retain,release,read_buf,write_buf,seek_buf,resize_buf,copy_buf,commit_buf,revert_buf,lock_buf,lock_buf,stat_buf,clone_buf};
static Bounded* create_bounded(ULONG cap){
    Bounded*b=(Bounded*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(Bounded));if(!b)return 0;
    SYSTEM_INFO si;GetSystemInfo(&si);b->page=si.dwPageSize;if(!b->page||b->page>65536){HeapFree(GetProcessHeap(),0,b);return 0;}
    b->data=(BYTE*)VirtualAlloc(0,cap,MEM_RESERVE,PAGE_READWRITE);
    if(!b->data){HeapFree(GetProcessHeap(),0,b);return 0;}
    b->stream.lpVtbl=&bounded_vtbl;b->refs=1;b->cap=cap;InitializeCriticalSection(&b->mutex);return b;
}
static unsigned hex_lcid(LPCWSTR s){
    unsigned v=0,n=0;for(;*s&&*s!=L';';++s){unsigned d;
      if(*s>=L'0'&&*s<=L'9')d=*s-L'0';else if(*s>=L'a'&&*s<=L'f')d=*s-L'a'+10;else if(*s>=L'A'&&*s<=L'F')d=*s-L'A'+10;else return 0;
      if(++n>8)return 0;v=(v<<4)|d;}
    return v;
}
static ISpObjectToken* find_voice(LPCWSTR label,LPCWSTR wantlocale){
    ISpObjectTokenCategory *cat=0;IEnumSpObjectTokens*tokens=0;ISpObjectToken*found=0;BOOL complete=FALSE;
    HRESULT hr=CoCreateInstance(&CLSID_SpObjectTokenCategory,0,CLSCTX_INPROC_SERVER,&IID_ISpObjectTokenCategory,(void**)&cat);
    if(FAILED(hr)||!cat)goto done;
    if(FAILED(ISpObjectTokenCategory_SetId(cat,SPCAT_VOICES,FALSE)))goto done;
    if(FAILED(ISpObjectTokenCategory_EnumTokens(cat,0,0,&tokens))||!tokens)goto done;
    for(unsigned i=0;i<=128;i++){
        ISpObjectToken* token=0;ISpDataKey* attrs=0;WCHAR *name=0,*lang=0;WCHAR locale[LOCALE_NAME_MAX_LENGTH]={0};ULONG fetched=0;
        hr=IEnumSpObjectTokens_Next(tokens,1,&token,&fetched);
        if(hr==S_FALSE&&fetched==0&&!token){complete=TRUE;break;}
        if(FAILED(hr)||fetched!=1||!token){if(token)ISpObjectToken_Release(token);break;}
        BOOL ok=i<128&&SUCCEEDED(ISpObjectToken_OpenKey(token,L"Attributes",&attrs))&&attrs
          &&SUCCEEDED(ISpDataKey_GetStringValue(attrs,L"Name",&name))&&name&&*name
          &&SUCCEEDED(ISpDataKey_GetStringValue(attrs,L"Language",&lang))&&lang&&*lang;
        if(ok){unsigned lcid=hex_lcid(lang);ok=lcid&&LCIDToLocaleName(lcid,locale,LOCALE_NAME_MAX_LENGTH,LOCALE_ALLOW_NEUTRAL_NAMES);}
        if(ok&&CompareStringOrdinal(name,-1,label,-1,FALSE)==CSTR_EQUAL&&CompareStringOrdinal(locale,-1,wantlocale,-1,FALSE)==CSTR_EQUAL){
            if(found)ok=FALSE;else{found=token;token=0;}
        }
        if(name)CoTaskMemFree(name);if(lang)CoTaskMemFree(lang);if(attrs)ISpDataKey_Release(attrs);if(token)ISpObjectToken_Release(token);
        if(!ok)break;
    }
done:
    if(tokens)IEnumSpObjectTokens_Release(tokens);if(cat)ISpObjectTokenCategory_Release(cat);
    if(!complete&&found){ISpObjectToken_Release(found);found=0;}return found;
}
static BOOL same_selected_voice(ISpVoice *voice, ISpObjectToken *expected) {
    ISpObjectToken *actual=0;WCHAR *a=0,*b=0;BOOL same=FALSE;
    if(SUCCEEDED(ISpVoice_GetVoice(voice,&actual))&&actual
        &&SUCCEEDED(ISpObjectToken_GetId(expected,&a))&&a
        &&SUCCEEDED(ISpObjectToken_GetId(actual,&b))&&b)
        same=CompareStringOrdinal(a,-1,b,-1,FALSE)==CSTR_EQUAL;
    if(a)CoTaskMemFree(a);if(b)CoTaskMemFree(b);if(actual)ISpObjectToken_Release(actual);
    return same;
}
static unsigned get16(const BYTE*p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static unsigned get32(const BYTE*p){return get16(p)|(get16(p+2)<<16);}
static void put16(BYTE*p,unsigned v){p[0]=(BYTE)v;p[1]=(BYTE)(v>>8);}
static void put32(BYTE*p,unsigned v){put16(p,v);put16(p+2,v>>16);}
static BOOL decode16(const BYTE*p,unsigned units,WCHAR*out,BOOL text){
    for(unsigned i=0;i<units;i++){
        unsigned ch=get16(p+2*i);
        if(!ch||ch==0xfffe||ch==0xffff||ch<32&&!(text&&(ch==9||ch==10||ch==13)))return FALSE;
        if(ch>=0xd800&&ch<=0xdbff){
            if(i+1==units)return FALSE;unsigned next=get16(p+2*(i+1));if(next<0xdc00||next>0xdfff)return FALSE;
            out[i++]=(WCHAR)ch;out[i]=(WCHAR)next;
        }else{if(ch>=0xdc00&&ch<=0xdfff)return FALSE;out[i]=(WCHAR)ch;}
    }out[units]=0;return TRUE;
}
static ULONGLONG get64(const BYTE*p){return (ULONGLONG)get32(p)|((ULONGLONG)get32(p+4)<<32);}
static void put64(BYTE*p,ULONGLONG v){put32(p,(unsigned)v);put32(p+4,(unsigned)(v>>32));}
static BOOL send_exact(HANDLE h,const BYTE*p,unsigned n){while(n){DWORD wrote=0;if(!WriteFile(h,p,n,&wrote,0)||!wrote||wrote>n)return FALSE;p+=wrote;n-=wrote;}return TRUE;}
static BOOL output_pcm(HANDLE out,ULONGLONG owner,const BYTE*data,unsigned n){
 BYTE h[32]={0};memcpy(h,"DSW2",4);put64(h+8,owner);put32(h+16,n);put32(h+20,22050);put16(h+24,1);put16(h+26,16);
 if(!send_exact(out,h,sizeof(h)))return FALSE;
 for(unsigned at=0;at<n;){unsigned count=n-at;if(count>PACKET)count=PACKET;BYTE p[20]={0};memcpy(p,"PCM2",4);put32(p+4,at);put32(p+8,count);put64(p+12,owner);
  if(!send_exact(out,p,sizeof(p))||!send_exact(out,data+at,count))return FALSE;at+=count;}
 BYTE end[20]={0};memcpy(end,"END2",4);put32(end+4,n);put64(end+12,owner);return send_exact(out,end,sizeof(end));
}
int dotty_sapi_render_stream(const BYTE*request,size_t len){
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);if(!out||out==INVALID_HANDLE_VALUE||GetFileType(out)!=FILE_TYPE_PIPE)return -1;
    if(!request||len<HEADER||len>HEADER+2*(MAX_LABEL+MAX_LOCALE+MAX_TEXT))return -1;
    if(memcmp(request,"DSR2",4))return -1;
    unsigned nl=get16(request+4),ll=get16(request+6),tl=get16(request+8),r=get16(request+10),volume=get16(request+12),profile=get16(request+14),max_pcm=get32(request+16);
    ULONGLONG owner=get64(request+24);
    long rate=r<=32767?(long)r:(long)r-65536;
    if(!nl||nl>MAX_LABEL||!ll||ll>MAX_LOCALE||!tl||tl>MAX_TEXT||len!=HEADER+2u*(nl+ll+tl)||rate< -10||rate>10||volume>100||profile!=1||get32(request+20)||!owner||owner>MAX_OWNER||max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1))return -1;
    WCHAR label[MAX_LABEL+1],locale[MAX_LOCALE+1],text[MAX_TEXT+1];
    if(!decode16(request+HEADER,nl,label,FALSE)||!decode16(request+HEADER+2u*nl,ll,locale,FALSE)||!decode16(request+HEADER+2u*(nl+ll),tl,text,TRUE))return -1;
    for(unsigned i=0;i<ll;i++){WCHAR ch=locale[i];if(!((ch>=L'a'&&ch<=L'z')||(ch>=L'A'&&ch<=L'Z')||(ch>=L'0'&&ch<=L'9')||ch==L'-'))return -1;}
    ISpVoice*voice=0;ISpObjectToken*token=0;ISpStream*spstream=0;Bounded*memory=0;
    WAVEFORMATEX format={0},*observed=0;GUID observed_guid={0};
    int answer=-1;HRESULT hr=CoInitializeEx(0,COINIT_MULTITHREADED);
    if(FAILED(hr))goto fail_early;
    token=find_voice(label,locale);if(!token)goto done;
    memory=create_bounded(max_pcm);if(!memory)goto done;
    hr=CoCreateInstance(&CLSID_SpStream,0,CLSCTX_INPROC_SERVER,&IID_ISpStream,(void**)&spstream);if(FAILED(hr)||!spstream)goto done;
    format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;format.nSamplesPerSec=22050;format.nAvgBytesPerSec=44100;format.nBlockAlign=2;format.wBitsPerSample=16;
    if(FAILED(ISpStream_SetBaseStream(spstream,&memory->stream,&SPDFID_WaveFormatEx,&format)))goto done;
    hr=CoCreateInstance(&CLSID_SpVoice,0,CLSCTX_INPROC_SERVER,&IID_ISpVoice,(void**)&voice);if(FAILED(hr)||!voice)goto done;
    if(FAILED(ISpVoice_SetOutput(voice,(IUnknown*)spstream,FALSE)))goto done;
    if(FAILED(ISpVoice_SetVoice(voice,token)))goto done;
    if(FAILED(ISpVoice_SetOutput(voice,(IUnknown*)spstream,FALSE)))goto done;
        if(!same_selected_voice(voice,token))goto done;
    if(FAILED(ISpVoice_SetRate(voice,rate))||FAILED(ISpVoice_SetVolume(voice,(USHORT)volume)))goto done;
    long actual_rate=0;USHORT actual_volume=0;
    if(FAILED(ISpVoice_GetRate(voice,&actual_rate))||FAILED(ISpVoice_GetVolume(voice,&actual_volume))||actual_rate!=rate||actual_volume!=volume)goto done;
    hr=ISpStream_GetFormat(spstream,&observed_guid,&observed);
    if(FAILED(hr)||!observed||!IsEqualGUID(&observed_guid,&SPDFID_WaveFormatEx)||observed->wFormatTag!=format.wFormatTag||observed->nChannels!=format.nChannels||observed->nSamplesPerSec!=format.nSamplesPerSec||observed->nAvgBytesPerSec!=format.nAvgBytesPerSec||observed->nBlockAlign!=format.nBlockAlign||observed->wBitsPerSample!=format.wBitsPerSample||observed->cbSize!=0)goto done;
    CoTaskMemFree(observed);observed=0;
    hr=ISpVoice_Speak(voice,text,SPF_IS_NOT_XML,0);if(FAILED(hr))goto done;
    ISpVoice_Release(voice);voice=0;
    hr=ISpStream_Close(spstream);if(FAILED(hr))goto done;
    ISpStream_Release(spstream);spstream=0;
    // Seal and copy only after successful engine completion and stream close.
    EnterCriticalSection(&memory->mutex);memory->sealed=TRUE;
    if(!memory->failed&&memory->used>=2&&memory->used<=max_pcm&&!(memory->used&1)){
        unsigned n=memory->used;
        // Synthesis and stream close completed successfully. Only now emit
        // bounded frames. Blocking pipe backpressure is owned by parent job;
        // it must cancel/reap exact worker on timeout or sink failure.
        answer=output_pcm(out,owner,memory->data,n)?0:-1;
    }
    LeaveCriticalSection(&memory->mutex);
done:
    if(observed)CoTaskMemFree(observed);if(voice)ISpVoice_Release(voice);
    if(spstream){ISpStream_Close(spstream);ISpStream_Release(spstream);}
    if(memory)IStream_Release(&memory->stream);if(token)ISpObjectToken_Release(token);CoUninitialize();
fail_early:
    SecureZeroMemory(text,sizeof(text));return answer;
}
