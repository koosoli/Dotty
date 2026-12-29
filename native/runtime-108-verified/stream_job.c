#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <string.h>
#include "stream_worker_sha.h"

#define MAX_PCM 52920000u
#define PACKET 65536u
#define MAX_OWNER 9007199254740991ULL
#define MAX_FRAME 24672u
#define MAX_HELPER (512u*1024u)
#define FRAME_OVERHEAD 52u
#define DONE (-5)
// One native-host-owned synthetic memory worker. No device API. No arbitrary
// program, args, path or shell. Only sibling executable with generated SHA.
typedef struct AudioJob {
    HANDLE process,job,output;
    DWORD received,cap;
    ULONGLONG owner;
    ULONGLONG deadline;
    int stopping; BOOL assigned;
} AudioJob;
static AudioJob active;
static unsigned le16(const BYTE*p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static unsigned le32(const BYTE*p){return le16(p)|(le16(p+2)<<16);}
static ULONGLONG le64(const BYTE*p){return (ULONGLONG)le32(p)|((ULONGLONG)le32(p+4)<<32);}
static void close_handle(HANDLE*h){if(*h&&*h!=INVALID_HANDLE_VALUE){CloseHandle(*h);}*h=0;}
static void drop_done(void){
    close_handle(&active.output);close_handle(&active.process);close_handle(&active.job);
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
    const WCHAR name[]=L"dotty-sapi-stream-render.exe";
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
    if(total!=(DWORD)size.QuadPart||BCryptFinishHash(hash,digest,sizeof(digest),0)<0||memcmp(digest,STREAM_WORKER_SHA256,32))goto done;
    ok=TRUE;
done:
    if(hash)BCryptDestroyHash(hash);if(object)HeapFree(GetProcessHeap(),0,object);if(alg)BCryptCloseAlgorithmProvider(alg,0);
    if(ok)*locked=file;else CloseHandle(file);
    return ok;
}
int dotty_stream_job_start(const BYTE*frame,size_t len,unsigned timeout_ms){
    if(active.process||!frame||len<32||len>MAX_FRAME||memcmp(frame,"DSR2",4)||timeout_ms<1||timeout_ms>1200000)return -1;
    DWORD max_pcm=le32(frame+16);
    ULONGLONG owner=le64(frame+24);
    if(max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1)||!owner||owner>MAX_OWNER)return -1;
    HANDLE lock=0,in_read=0,in_write=0,out_read=0,out_write=0,err=0,job=0;
    PROCESS_INFORMATION pi={0};STARTUPINFOEXW si={0};si.StartupInfo.cb=sizeof(si);SIZE_T attrs_size=0;
    SECURITY_ATTRIBUTES sa={sizeof(sa),0,TRUE};
    WCHAR path[32768],cmd[32771],env[2*MAX_PATH+32],windows_dir[MAX_PATH];DWORD written=0;
    BOOL attrs_ready=FALSE;int answer=-1;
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
    if(!CreatePipe(&in_read,&in_write,&sa,32768)||!CreatePipe(&out_read,&out_write,&sa,4096)||
       !SetHandleInformation(in_write,HANDLE_FLAG_INHERIT,0)||!SetHandleInformation(out_read,HANDLE_FLAG_INHERIT,0))goto done;
    DWORD out_cap=0,in_cap=0;
    if(!GetNamedPipeInfo(in_write,0,&out_cap,&in_cap,0)||out_cap<len)goto done;
    if(!WriteFile(in_write,frame,(DWORD)len,&written,0)||written!=len)goto done;
    close_handle(&in_write);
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
    active.owner=owner;active.cap=max_pcm+FRAME_OVERHEAD+20u*((max_pcm+PACKET-1)/PACKET);active.deadline=GetTickCount64()+timeout_ms;
    if(!AssignProcessToJobObject(active.job,active.process)){answer=stop_job(-1);goto done;}
    active.assigned=TRUE;
    if(ResumeThread(pi.hThread)==(DWORD)-1){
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
    return answer;
}
// Sole private actor thread, no unbounded output allocation. Read at most caller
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
