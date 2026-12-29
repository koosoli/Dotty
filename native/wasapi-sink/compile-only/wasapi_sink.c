#define WIN32_LEAN_AND_MEAN
#define CINTERFACE
#define COBJMACROS
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <string.h>
#include "audio_sink.h"

/* COMPILE-ONLY experimental implementation. Never linked into test host.
 * No global volume/mute/routing API, no capture, no background startup. A
 * real user-authorized physical-device proof is required before production. */
typedef struct WasapiSink {
    IMMDeviceEnumerator *enumerator;
    IMMDevice *device;
    IAudioClient *client;
    IAudioRenderClient *render;
    uint64_t owner, submitted;
    UINT32 buffer_frames,max_frames; DWORD owner_thread;
    BOOL com, initialized, started, draining, quarantine;
} WasapiSink;
static WasapiSink sink;
static BOOL matching(uint64_t owner){return owner!=0&&owner==sink.owner&&GetCurrentThreadId()==sink.owner_thread;}
uint64_t dotty_sink_owned(void){return sink.owner;}
static void release_all(void){
    if(sink.render)IAudioRenderClient_Release(sink.render);
    if(sink.client)IAudioClient_Release(sink.client);
    if(sink.device)IMMDevice_Release(sink.device);
    if(sink.enumerator)IMMDeviceEnumerator_Release(sink.enumerator);
    if(sink.com)CoUninitialize();
    SecureZeroMemory(&sink,sizeof(sink));
}
static int close_exact(int terminal){
    // If Stop or Reset fails, retain exact owner and interfaces; do not
    // pretend drained or allow a second session. Retrying cancel is allowed.
    if(sink.started){
        HRESULT hr=IAudioClient_Stop(sink.client);
        if(FAILED(hr)){sink.quarantine=TRUE;return DOTTY_SINK_QUARANTINE;}
        sink.started=FALSE;
    }
    if(sink.initialized){
        HRESULT hr=IAudioClient_Reset(sink.client);
        if(FAILED(hr)){sink.quarantine=TRUE;return DOTTY_SINK_QUARANTINE;}
    }
    release_all();return terminal;
}
static int fail_exact(void){
    int r=close_exact(DOTTY_SINK_ERROR);
    return r;
}
int dotty_sink_open(uint64_t owner,unsigned authorization,unsigned rate,unsigned channels,unsigned bits){
    // No endpoint enumeration/COM before exact trusted owner authorization
    // and supported descriptor, and only if old stream fully released.
    if(!owner||authorization!=1||sink.owner||(rate!=22050&&rate!=24000)||channels!=1||bits!=16)return DOTTY_SINK_ERROR;
    sink.owner=owner;sink.owner_thread=GetCurrentThreadId();sink.max_frames=rate==24000?DOTTY_NANO_MAX_FRAMES:DOTTY_MAX_FRAMES;
    HRESULT hr=CoInitializeEx(0,COINIT_MULTITHREADED);
    if(FAILED(hr))goto fail;
    sink.com=TRUE;
    hr=CoCreateInstance(&CLSID_MMDeviceEnumerator,0,CLSCTX_INPROC_SERVER,&IID_IMMDeviceEnumerator,(void**)&sink.enumerator);
    if(FAILED(hr)||!sink.enumerator)goto fail;
    // Use current default render endpoint only, never change the user's
    // default device, endpoint volume, app/session volume or mute state.
    hr=IMMDeviceEnumerator_GetDefaultAudioEndpoint(sink.enumerator,eRender,eMultimedia,&sink.device);
    if(FAILED(hr)||!sink.device)goto fail;
    hr=IMMDevice_Activate(sink.device,&IID_IAudioClient,CLSCTX_INPROC_SERVER,0,(void**)&sink.client);
    if(FAILED(hr)||!sink.client)goto fail;
    WAVEFORMATEX fmt={0};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;
    fmt.nSamplesPerSec=rate;fmt.nAvgBytesPerSec=rate*2u;fmt.nBlockAlign=2;fmt.wBitsPerSample=16;
    // Explicit fixed source profile; shared engine may auto-convert to mix
    // format. Unsupported configuration fails closed, no silent fallback.
    hr=IAudioClient_Initialize(sink.client,AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
        1000000,0,&fmt,0);
    if(FAILED(hr))goto fail;
    sink.initialized=TRUE;
    hr=IAudioClient_GetBufferSize(sink.client,&sink.buffer_frames);
    if(FAILED(hr)||!sink.buffer_frames||sink.buffer_frames>sink.max_frames)goto fail;
    hr=IAudioClient_GetService(sink.client,&IID_IAudioRenderClient,(void**)&sink.render);
    if(FAILED(hr)||!sink.render)goto fail;
    return DOTTY_SINK_OPEN;
fail:
    if(sink.initialized)return fail_exact();
    release_all();return DOTTY_SINK_ERROR;
}
int dotty_sink_write(uint64_t owner,uint64_t offset_frames,const uint8_t *pcm,size_t nbytes){
    if(!matching(owner)||sink.quarantine||sink.draining||!pcm||!nbytes||nbytes>(size_t)sink.max_frames*2u||(nbytes&1)||
       offset_frames!=sink.submitted||sink.submitted>sink.max_frames||nbytes/2>sink.max_frames-sink.submitted)
        return DOTTY_SINK_ERROR;
    UINT32 padding=0;
    HRESULT hr=IAudioClient_GetCurrentPadding(sink.client,&padding);
    if(FAILED(hr)||padding>sink.buffer_frames)return fail_exact();
    UINT32 room=sink.buffer_frames-padding;
    if(!room)return 0;
    UINT32 frames=(UINT32)(nbytes/2);
    if(frames>room)frames=room;
    BYTE *dest=0;
    hr=IAudioRenderClient_GetBuffer(sink.render,frames,&dest);
    if(FAILED(hr)||!dest)return fail_exact();
    memcpy(dest,pcm,(size_t)frames*2);
    hr=IAudioRenderClient_ReleaseBuffer(sink.render,frames,0);
    if(FAILED(hr))return fail_exact();
    sink.submitted+=frames;
    if(!sink.started){
        hr=IAudioClient_Start(sink.client);
        if(FAILED(hr))return fail_exact();
        sink.started=TRUE;
    }
    return (int)frames;
}
int dotty_sink_end(uint64_t owner){
    if(!matching(owner)||sink.quarantine)return DOTTY_SINK_ERROR;
    sink.draining=TRUE;
    return DOTTY_SINK_PENDING;
}
int dotty_sink_poll(uint64_t owner){
    if(!matching(owner)||!sink.draining)return DOTTY_SINK_ERROR;
    if(sink.quarantine)return DOTTY_SINK_QUARANTINE;
    if(!sink.started)return close_exact(DOTTY_SINK_DRAINED);
    UINT32 padded=0;
    HRESULT hr=IAudioClient_GetCurrentPadding(sink.client,&padded);
    if(FAILED(hr)||padded>sink.buffer_frames)return fail_exact();
    if(padded)return DOTTY_SINK_PENDING;
    // Engine-reported queue empty, then exact Stop+Reset. This is not a
    // separately measured acoustic/audible completion proof.
    return close_exact(DOTTY_SINK_DRAINED);
}
int dotty_sink_cancel(uint64_t owner){
    if(!matching(owner))return DOTTY_SINK_ERROR;
    return close_exact(DOTTY_SINK_CANCELLED);
}
