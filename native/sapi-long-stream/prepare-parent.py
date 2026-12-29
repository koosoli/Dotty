from pathlib import Path
import sys
p=Path(__file__).parent
old=(Path(sys.argv[1]) if len(sys.argv)>1 else p.parents[1]/'native/native-audio/prototype/audio_job.c')
s=old.read_text(encoding='utf-8-sig');s=s.replace('#include "worker_sha.h"','#include "stream_worker_sha.h"').replace('#define MAX_PCM (2u*1024u*1024u)','#define MAX_PCM 52920000u\n#define PACKET 65536u\n#define MAX_OWNER 9007199254740991ULL').replace('#define MAX_FRAME 1688u','#define MAX_FRAME 24672u').replace('#define WAV_HEADER 46u','#define FRAME_OVERHEAD 52u\n#define DONE (-5)').replace('    BYTE *data;\n    DWORD length,cap;','    DWORD received,cap;\n    ULONGLONG owner;').replace('static void close_handle','static ULONGLONG le64(const BYTE*p){return (ULONGLONG)le32(p)|((ULONGLONG)le32(p+4)<<32);}\nstatic void close_handle').replace('    if(active.data){SecureZeroMemory(active.data,active.cap);HeapFree(GetProcessHeap(),0,active.data);}\n','').replace('L"dotty-sapi-render.exe"','L"dotty-sapi-stream-render.exe"').replace('memcmp(digest,WORKER_SHA256,32)','memcmp(digest,STREAM_WORKER_SHA256,32)')
s=s.replace('int dotty_audio_job_start(const BYTE*frame,size_t len,unsigned timeout_ms){\n    if(active.process||!frame||len<24||len>MAX_FRAME||memcmp(frame,"DSR1",4)||timeout_ms<1||timeout_ms>120000)return -1;','int dotty_stream_job_start(const BYTE*frame,size_t len,unsigned timeout_ms){\n    if(active.process||!frame||len<32||len>MAX_FRAME||memcmp(frame,"DSR2",4)||timeout_ms<1||timeout_ms>1200000)return -1;')
s=s.replace('if(max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1))return -1;','ULONGLONG owner=le64(frame+24);\n    if(max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1)||!owner||owner>MAX_OWNER)return -1;')
s=s.replace('    BYTE*data=(BYTE*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,max_pcm+WAV_HEADER);\n    if(!data)return -1;\n','')
s=s.replace('if(!CreatePipe(&in_read,&in_write,&sa,4096)||!CreatePipe(&out_read,&out_write,&sa,4096)||','if(!CreatePipe(&in_read,&in_write,&sa,32768)||!CreatePipe(&out_read,&out_write,&sa,4096)||')
# Confirm actual capacity before synchronous prefill; no child or UI blocked on
# provider reading. Parent writes at most verified capacity, sole writer.
s=s.replace('    err=CreateFileW(L"NUL"','    DWORD out_cap=0,in_cap=0;\n    if(!GetNamedPipeInfo(in_write,0,&out_cap,&in_cap,0)||out_cap<len)return -1;\n    if(!WriteFile(in_write,frame,(DWORD)len,&written,0)||written!=len)goto done;\n    close_handle(&in_write);\n    err=CreateFileW(L"NUL"')
s=s.replace('!GetNamedPipeInfo(in_write,0,&out_cap,&in_cap,0)||out_cap<len)return -1;','!GetNamedPipeInfo(in_write,0,&out_cap,&in_cap,0)||out_cap<len)goto done;')
s=s.replace('active.data=data;data=0;active.cap=max_pcm+WAV_HEADER;active.deadline=GetTickCount64()+timeout_ms;','active.owner=owner;active.cap=max_pcm+FRAME_OVERHEAD+20u*((max_pcm+PACKET-1)/PACKET);active.deadline=GetTickCount64()+timeout_ms;')
s=s.replace('if(ResumeThread(pi.hThread)==(DWORD)-1||!WriteFile(in_write,frame,(DWORD)len,&written,0)||written!=len){','if(ResumeThread(pi.hThread)==(DWORD)-1){')
s=s.replace('    if(data){SecureZeroMemory(data,max_pcm+WAV_HEADER);HeapFree(GetProcessHeap(),0,data);}\n','')
a=s.index('static BOOL valid_wave');s=s[:a]+'''// Sole private actor thread, no unbounded output allocation. Read at most caller
// requested bytes and only data reported available on exact child pipe. Return
// positive byte count, 0 pending, -5 exact EOF/reaped exit0, -1 failure,
// -2 cancellation, -3 timeout, -4 quarantine. Parent pure Blood checks frames.
int dotty_stream_job_read(ULONGLONG owner,BYTE*out,size_t capacity){
 if(!active.process||owner!=active.owner||!out||!capacity||capacity>PACKET+20)return -1;
 if(active.stopping)return stop_job(active.stopping);
 if(GetTickCount64()>=active.deadline)return stop_job(-3);
 DWORD available=0;if(!PeekNamedPipe(active.output,0,0,0,&available,0)){
  if(GetLastError()!=ERROR_BROKEN_PIPE)return stop_job(-1);
  DWORD status=WaitForSingleObject(active.process,0);if(status==WAIT_TIMEOUT||!job_empty())return 0;
  if(status!=WAIT_OBJECT_0)return stop_job(-1);DWORD code=1;int result=GetExitCodeProcess(active.process,&code)&&code==0?DONE:-1;drop_done();return result;
 }
 if(!available)return 0;
 if(available>active.cap-active.received)return stop_job(-1);
 DWORD take=available<capacity?available:(DWORD)capacity,got=0;
 if(!ReadFile(active.output,out,take,&got,0)||!got||got>take)return stop_job(-1);
 active.received+=got;return (int)got;
}
int dotty_stream_job_cancel(ULONGLONG owner){return active.process&&owner==active.owner?stop_job(-2):-1;}
ULONGLONG dotty_stream_job_owned(void){return active.process?active.owner:0;}
'''
assert 'active.data' not in s and 'max_pcm+WAV_HEADER' not in s and 'dotty_stream_job_read' in s
(p/'stream_job.c').write_text(s,encoding='utf-8',newline='\n')
