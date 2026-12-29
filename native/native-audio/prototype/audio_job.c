#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <string.h>
#include "worker_sha.h"

#define MAX_PCM (2u*1024u*1024u)
#define MAX_FRAME 1688u
#define MAX_HELPER (512u*1024u)
#define WAV_HEADER 46u
// One native-host-owned synthetic memory worker. No device API. No arbitrary
// program, args, path or shell. Only sibling executable with generated SHA.
typedef struct AudioJob {
    HANDLE process,job,output;
    BYTE *data;
    DWORD length,cap;
    ULONGLONG deadline;
    int stopping; BOOL assigned;
} AudioJob;
static AudioJob active;
static unsigned le16(const BYTE*p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static unsigned le32(const BYTE*p){return le16(p)|(le16(p+2)<<16);}
static void close_handle(HANDLE*h){if(*h&&*h!=INVALID_HANDLE_VALUE){CloseHandle(*h);}*h=0;}
static void drop_done(void){
    close_handle(&active.output);close_handle(&active.process);close_handle(&active.job);
    if(active.data){SecureZeroMemory(active.data,active.cap);HeapFree(GetProcessHeap(),0,active.data);}
    SecureZeroMemory(&active,sizeof(active));
}
static BOOL job_empty(void){
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION info={0};
    return !active.assigned||(active.job&&QueryInformationJobObject(active.job,JobObjectBasicAccountingInformation,&info,sizeof(info),0)&&info.ActiveProcesses==0);
}
static int stop_job(int reason){
    if(!active.process)return -1;
    if(!active.stopping)active.stopping=reason;
    // Do not claim terminal cancellation until the exact process is reaped
    // and job confirms no member remains. Quarantine on failure.
    if(active.assigned){if(!job_empty()&&!TerminateJobObject(active.job,1))return -4;}
    else if(WaitForSingleObject(active.process,0)!=WAIT_OBJECT_0&&!TerminateProcess(active.process,1))return -4;
    ULONGLONG until=GetTickCount64()+1000;
    if(WaitForSingleObject(active.process,1000)!=WAIT_OBJECT_0)return -4;
    while(!job_empty()&&GetTickCount64()<until)Sleep(1);
    if(!job_empty())return -4;
    int result=active.stopping;drop_done();return result;
}
static BOOL fixed_helper(WCHAR*path,DWORD cap,HANDLE*locked){
    DWORD n=GetModuleFileNameW(0,path,cap);
    if(!n||n>=cap)return FALSE;
    while(n&&path[n-1]!=L'\\'&&path[n-1]!=L'/')n--;
    const WCHAR name[]=L"dotty-sapi-render.exe";
    if(!n||n+sizeof(name)/sizeof(name[0])>cap)return FALSE;
    memcpy(path+n,name,sizeof(name));
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,
                            FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,0);
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    BOOL ok=FALSE;BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;BYTE *object=0;
    BY_HANDLE_FILE_INFORMATION info={0};LARGE_INTEGER size;
    DWORD object_length=0,actual=0,got=0,total=0;BYTE block[8192],digest[32];
    if(!GetFileInformationByHandle(file,&info)||(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||
      !GetFileSizeEx(file,&size)||size.QuadPart<64||size.QuadPart>MAX_HELPER)goto done;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)<0||
       BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&object_length,sizeof(object_length),&actual,0)<0||
       actual!=sizeof(object_length)||!object_length||object_length>65536)goto done;
    object=(BYTE*)HeapAlloc(GetProcessHeap(),0,object_length);if(!object)goto done;
    if(BCryptCreateHash(alg,&hash,object,object_length,0,0,0)<0)goto done;
    for(;;){
      if(!ReadFile(file,block,sizeof(block),&got,0))goto done;
      if(!got)break;
      total+=got;if(total>MAX_HELPER||BCryptHashData(hash,block,got,0)<0)goto done;
    }
    if(total!=(DWORD)size.QuadPart||BCryptFinishHash(hash,digest,sizeof(digest),0)<0||memcmp(digest,WORKER_SHA256,32))goto done;
    ok=TRUE;
done:
    if(hash)BCryptDestroyHash(hash);if(object)HeapFree(GetProcessHeap(),0,object);if(alg)BCryptCloseAlgorithmProvider(alg,0);
    if(ok)*locked=file;else CloseHandle(file);
    return ok;
}
int dotty_audio_job_start(const BYTE*frame,size_t len,unsigned timeout_ms){
    if(active.process||!frame||len<24||len>MAX_FRAME||memcmp(frame,"DSR1",4)||timeout_ms<1||timeout_ms>120000)return -1;
    DWORD max_pcm=le32(frame+16);
    if(max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1))return -1;
    HANDLE lock=0,in_read=0,in_write=0,out_read=0,out_write=0,err=0,job=0;
    PROCESS_INFORMATION pi={0};STARTUPINFOEXW si={0};si.StartupInfo.cb=sizeof(si);SIZE_T attrs_size=0;
    SECURITY_ATTRIBUTES sa={sizeof(sa),0,TRUE};
    WCHAR path[32768],cmd[32771],env[2*MAX_PATH+32],windows_dir[MAX_PATH];DWORD written=0;
    BOOL attrs_ready=FALSE;int answer=-1;
    BYTE*data=(BYTE*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,max_pcm+WAV_HEADER);
    if(!data)return -1;
    if(!fixed_helper(path,32768,&lock))goto done;
    size_t n=wcslen(path);if(n+3>32771||wcschr(path,L'"'))goto done;
    cmd[0]=L'"';memcpy(cmd+1,path,n*sizeof(WCHAR));cmd[n+1]=L'"';cmd[n+2]=0;
    // Minimal explicit inherited environment, no personal configuration.
    DWORD wn=GetWindowsDirectoryW(windows_dir,MAX_PATH);
    if(!wn||wn>=MAX_PATH)goto done;
    const WCHAR sr[]=L"SystemRoot=",wr[]=L"WINDIR=";
    size_t p=0;memcpy(env+p,sr,(sizeof(sr)/sizeof(sr[0])-1)*sizeof(WCHAR));p+=sizeof(sr)/sizeof(sr[0])-1;
    memcpy(env+p,windows_dir,(wn+1)*sizeof(WCHAR));p+=wn+1;
    memcpy(env+p,wr,(sizeof(wr)/sizeof(wr[0])-1)*sizeof(WCHAR));p+=sizeof(wr)/sizeof(wr[0])-1;
    memcpy(env+p,windows_dir,(wn+1)*sizeof(WCHAR));p+=wn+1;env[p]=0;
    if(!CreatePipe(&in_read,&in_write,&sa,4096)||!CreatePipe(&out_read,&out_write,&sa,4096)||
       !SetHandleInformation(in_write,HANDLE_FLAG_INHERIT,0)||!SetHandleInformation(out_read,HANDLE_FLAG_INHERIT,0))goto done;
    err=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,0);
    if(err==INVALID_HANDLE_VALUE)goto done;
    job=CreateJobObjectW(0,0);if(!job)goto done;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit={0};limit.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limit,sizeof(limit)))goto done;
    InitializeProcThreadAttributeList(0,1,0,&attrs_size);
    if(!attrs_size||attrs_size>65536)goto done;
    si.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(),0,attrs_size);
    if(!si.lpAttributeList||!InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&attrs_size))goto done;
    attrs_ready=TRUE;
    HANDLE only[3]={in_read,out_write,err};
    if(!UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,only,sizeof(only),0,0))goto done;
    si.StartupInfo.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    si.StartupInfo.wShowWindow=SW_HIDE;si.StartupInfo.hStdInput=in_read;si.StartupInfo.hStdOutput=out_write;si.StartupInfo.hStdError=err;
    if(!CreateProcessW(path,cmd,0,0,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT|CREATE_UNICODE_ENVIRONMENT,
                       env,0,&si.StartupInfo,&pi))goto done;
    close_handle(&in_read);close_handle(&out_write);close_handle(&err);
    // Transfer ownership before resume; any subsequent failure retains or
    // reaps exact job via stop_job, never loses child ownership.
    active.process=pi.hProcess;pi.hProcess=0;active.job=job;job=0;active.output=out_read;out_read=0;
    active.data=data;data=0;active.cap=max_pcm+WAV_HEADER;active.deadline=GetTickCount64()+timeout_ms;
    if(!AssignProcessToJobObject(active.job,active.process)){answer=stop_job(-1);goto done;}
    active.assigned=TRUE;
    if(ResumeThread(pi.hThread)==(DWORD)-1||!WriteFile(in_write,frame,(DWORD)len,&written,0)||written!=len){
        answer=stop_job(-1);goto done;
    }
    close_handle(&in_write);answer=1;
done:
    if(pi.hProcess){
      // Suspended child never executed; terminate before closing. If assignment
      // failed, still explicitly terminate exact process.
      TerminateProcess(pi.hProcess,1);
      WaitForSingleObject(pi.hProcess,1000);
    }
    close_handle(&pi.hThread);close_handle(&pi.hProcess);close_handle(&lock);
    close_handle(&in_read);close_handle(&in_write);close_handle(&out_read);close_handle(&out_write);close_handle(&err);close_handle(&job);
    if(attrs_ready)DeleteProcThreadAttributeList(si.lpAttributeList);if(si.lpAttributeList)HeapFree(GetProcessHeap(),0,si.lpAttributeList);
    if(data){SecureZeroMemory(data,max_pcm+WAV_HEADER);HeapFree(GetProcessHeap(),0,data);}
    return answer;
}
static BOOL valid_wave(const BYTE*b,DWORD n,DWORD cap){
    return n>=48&&n<=cap&&!(n&1)&&!memcmp(b,"RIFF",4)&&le32(b+4)==n-8&&!memcmp(b+8,"WAVEfmt ",8)&&le32(b+16)==18&&
       le16(b+20)==1&&le16(b+22)==1&&le32(b+24)==22050&&le32(b+28)==44100&&le16(b+32)==2&&le16(b+34)==16&&le16(b+36)==0&&
       !memcmp(b+38,"data",4)&&le32(b+42)==n-46;
}
int dotty_audio_job_poll(BYTE*out,size_t capacity,unsigned wait_ms){
    if(!active.process||!out||capacity<active.cap||capacity>MAX_PCM+WAV_HEADER||wait_ms>20)return -1;
    if(active.stopping)return stop_job(active.stopping);
    if(GetTickCount64()>=active.deadline)return stop_job(-3);
    DWORD available=0,read=0;
    for(unsigned i=0;i<64;i++){
       if(!PeekNamedPipe(active.output,0,0,0,&available,0)){if(GetLastError()==ERROR_BROKEN_PIPE)break;return stop_job(-1);}
       if(!available)break;
       if(available>active.cap-active.length)return stop_job(-1);
       if(!ReadFile(active.output,active.data+active.length,available,&read,0)||!read||read>available)return stop_job(-1);
       active.length+=read;
    }
    DWORD status=WaitForSingleObject(active.process,wait_ms);
    if(status==WAIT_TIMEOUT)return 0;
    if(status!=WAIT_OBJECT_0)return stop_job(-1);
    // Output may have arrived after first drain; drain remaining bytes once
    // process closes. Child job must contain no live members.
    if(!job_empty()){Sleep(1);return 0;}
    for(;;){
      if(!PeekNamedPipe(active.output,0,0,0,&available,0)){if(GetLastError()==ERROR_BROKEN_PIPE)break;return stop_job(-1);}
      if(!available)break;
      if(available>active.cap-active.length)return stop_job(-1);
      if(!ReadFile(active.output,active.data+active.length,available,&read,0)||!read||read>available)return stop_job(-1);
      active.length+=read;
    }
    DWORD code=1;int result=GetTickCount64()>=active.deadline?-3:-1;
    if(GetExitCodeProcess(active.process,&code)&&code==0&&GetTickCount64()<active.deadline&&valid_wave(active.data,active.length,active.cap)){
        memcpy(out,active.data,active.length);result=(int)active.length;
    }
    drop_done();return result;
}
int dotty_audio_job_cancel(void){return stop_job(-2);}
int dotty_audio_job_owned(void){return active.process?1:0;}
