#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#include <windows.h>
#include <sapi.h>

// Strictly fixture-only, memory output. This executable accepts exactly
// one selector byte from stdin, never chat/user text. A timeout fixture
// waits briefly without creating a COM voice or audio endpoint.
static ISpObjectToken *find_voice(LPCWSTR label) {
    ISpObjectTokenCategory *cat=0;
    IEnumSpObjectTokens *tokens=0;
    ISpObjectToken *found=0;
    HRESULT hr=CoCreateInstance(&CLSID_SpObjectTokenCategory,0,CLSCTX_INPROC_SERVER,&IID_ISpObjectTokenCategory,(void**)&cat);
    if(FAILED(hr)||!cat) goto done;
    hr=ISpObjectTokenCategory_SetId(cat,SPCAT_VOICES,FALSE);
    if(FAILED(hr)) goto done;
    hr=ISpObjectTokenCategory_EnumTokens(cat,0,0,&tokens);
    if(FAILED(hr)||!tokens) goto done;
    for(unsigned i=0;i<128;i++){
        ISpObjectToken *token=0; ISpDataKey *attrs=0; WCHAR *name=0; ULONG fetched=0;
        hr=IEnumSpObjectTokens_Next(tokens,1,&token,&fetched);
        if(FAILED(hr)||fetched!=1||!token){if(token)ISpObjectToken_Release(token);break;}
        if(SUCCEEDED(ISpObjectToken_OpenKey(token,L"Attributes",&attrs))&&attrs&&
          SUCCEEDED(ISpDataKey_GetStringValue(attrs,L"Name",&name))&&name&&
          CompareStringOrdinal(name,-1,label,-1,FALSE)==CSTR_EQUAL){found=token;token=0;}
        if(name)CoTaskMemFree(name);
        if(attrs)ISpDataKey_Release(attrs);
        if(token)ISpObjectToken_Release(token);
        if(found)break;
    }
done:
    if(tokens)IEnumSpObjectTokens_Release(tokens);
    if(cat)ISpObjectTokenCategory_Release(cat);
    return found;
}
static void put16(unsigned char *p,unsigned v){p[0]=(unsigned char)(v&255);p[1]=(unsigned char)((v>>8)&255);}
static void put32(unsigned char *p,unsigned v){put16(p,v&65535);put16(p+2,v>>16);}
static void four(unsigned char *p,const char *s){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)s[i];}

int dotty_sapi_fixture(unsigned mode,unsigned char*out,size_t capacity){
    if(mode==2){Sleep(1200);return -1;} // bounded hang fixture, no COM
    if(mode>4||!out||capacity<46||capacity>2097152)return -1;
    const BOOL german=(mode==0||mode==3);
    const LPCWSTR label=german?L"Microsoft Hedda Desktop":L"Microsoft David Desktop";
    const LPCWSTR text=german?L"Guten Morgen, dies ist ein kurzer Test.":L"Good morning, this is a short test.";
    const long rate=mode==3?-2:mode==4?2:0;
    const USHORT volume=mode==3?70:mode==4?60:100;
    ISpVoice *voice=0; ISpObjectToken *token=0; ISpStream *spstream=0; IStream *memory=0;
    WAVEFORMATEX format={0},*observed=0;
    GUID observedGuid={0}; STATSTG st={0}; LARGE_INTEGER zero;zero.QuadPart=0;
    int answer=-1;
    HRESULT hr=CoInitializeEx(0,COINIT_MULTITHREADED);
    if(FAILED(hr))return -1;
    token=find_voice(label);
    if(!token)goto done;
    hr=CreateStreamOnHGlobal(0,TRUE,&memory);
    if(FAILED(hr)||!memory)goto done;
    hr=CoCreateInstance(&CLSID_SpStream,0,CLSCTX_INPROC_SERVER,&IID_ISpStream,(void**)&spstream);
    if(FAILED(hr)||!spstream)goto done;
    format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;
    format.nSamplesPerSec=22050;format.nAvgBytesPerSec=44100;
    format.nBlockAlign=2;format.wBitsPerSample=16;format.cbSize=0;
    hr=ISpStream_SetBaseStream(spstream,memory,&SPDFID_WaveFormatEx,&format);
    if(FAILED(hr))goto done;
    hr=CoCreateInstance(&CLSID_SpVoice,0,CLSCTX_INPROC_SERVER,&IID_ISpVoice,(void**)&voice);
    if(FAILED(hr)||!voice)goto done;
    // Never call Speak unless a memory-backed stream is explicitly attached.
    hr=ISpVoice_SetOutput(voice,(IUnknown*)spstream,FALSE);
    if(FAILED(hr))goto done;
    hr=ISpVoice_SetVoice(voice,token);
    if(FAILED(hr))goto done;
    hr=ISpVoice_SetOutput(voice,(IUnknown*)spstream,FALSE);
    if(FAILED(hr))goto done;
    if(FAILED(ISpVoice_SetRate(voice,rate))||FAILED(ISpVoice_SetVolume(voice,volume)))goto done;
    hr=ISpStream_GetFormat(spstream,&observedGuid,&observed);
    if(FAILED(hr)||!observed||!IsEqualGUID(&observedGuid,&SPDFID_WaveFormatEx)||
       observed->wFormatTag!=format.wFormatTag||observed->nChannels!=format.nChannels||
       observed->nSamplesPerSec!=format.nSamplesPerSec||observed->wBitsPerSample!=format.wBitsPerSample)goto done;
    CoTaskMemFree(observed);observed=0;
    hr=ISpVoice_Speak(voice,text,SPF_IS_NOT_XML,0);
    if(FAILED(hr))goto done;
    ISpVoice_Release(voice);voice=0;
    hr=IStream_Stat(memory,&st,STATFLAG_NONAME);
    if(FAILED(hr)||st.cbSize.QuadPart<2||st.cbSize.QuadPart>capacity-46||(st.cbSize.QuadPart&1))goto done;
    ULONG want=(ULONG)st.cbSize.QuadPart,read=0;
    hr=IStream_Seek(memory,zero,STREAM_SEEK_SET,0);
    if(FAILED(hr))goto done;
    hr=IStream_Read(memory,out+46,want,&read);
    if(FAILED(hr)||read!=want)goto done;
    four(out,"RIFF");put32(out+4,want+38);four(out+8,"WAVE");
    four(out+12,"fmt ");put32(out+16,18);
    put16(out+20,1);put16(out+22,1);put32(out+24,22050);put32(out+28,44100);
    put16(out+32,2);put16(out+34,16);put16(out+36,0);
    four(out+38,"data");put32(out+42,want);
    answer=(int)(want+46);
done:
    if(observed)CoTaskMemFree(observed);
    if(voice)ISpVoice_Release(voice);
    if(spstream){ISpStream_Close(spstream);ISpStream_Release(spstream);}
    if(memory)IStream_Release(memory);
    if(token)ISpObjectToken_Release(token);
    CoUninitialize();return answer;
}
