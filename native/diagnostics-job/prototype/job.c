// Narrow fixed-diagnostics synthetic runner. Adapted from the existing
// native audio job ownership/cleanup pattern; not a general launcher.
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "worker_sha.h"
#define MAX_HELPER (512u*1024u)
#define MAX_OUTPUT 8u
#define DEADLINE_MS 15000u
#define NULL_EXIT 0xffffffffu
typedef struct Active {
    HANDLE process,job,output;
    DWORD pid;
    BYTE data[MAX_OUTPUT];
    DWORD length;
    ULONGLONG start,deadline;
    int stopping;
    BOOL assigned;
} Active;
typedef struct Result {int status;DWORD exit_code,pid;ULONGLONG ms;} Result;
static Active active;
static Result last;
static void close_handle(HANDLE*h){if(*h&&*h!=INVALID_HANDLE_VALUE)CloseHandle(*h);*h=0;}
static void drop_done(void){
    close_handle(&active.output);close_handle(&active.process);close_handle(&active.job);
    SecureZeroMemory(&active,sizeof active);
}
static BOOL job_empty(void){
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION info={0};
    return !active.assigned||(active.job&&QueryInformationJobObject(active.job,JobObjectBasicAccountingInformation,&info,sizeof info,0)&&info.ActiveProcesses==0);
}
static BOOL drain_discard(void) {
    // No output forwarded. Only after the process and every job member is gone.
    uint8_t bytes[512];DWORD available=0,got=0,total=0;
    for(unsigned i=0;i<128;i++){
        if(!PeekNamedPipe(active.output,0,0,0,&available,0))return GetLastError()==ERROR_BROKEN_PIPE;
        if(!available)return FALSE; // unexpected live writer: fail closed
        DWORD n=available<sizeof bytes?available:sizeof bytes;
        if(!ReadFile(active.output,bytes,n,&got,0)||!got||got>n)return FALSE;
        total+=got;if(total>65536)return FALSE;
    }
    return FALSE;
}
static void finish(int status,DWORD exit_code){
    last.status=status;last.exit_code=exit_code;last.pid=active.pid;last.ms=GetTickCount64()-active.start;
    drop_done();
}
static int stop_job(int reason){
    if(!active.process)return -1;
    if(!active.stopping)active.stopping=reason;
    if(active.assigned){
        if(!job_empty()&&!TerminateJobObject(active.job,1))return -4;
    }else if(WaitForSingleObject(active.process,0)!=WAIT_OBJECT_0&&!TerminateProcess(active.process,1))return -4;
    ULONGLONG until=GetTickCount64()+1000;
    if(WaitForSingleObject(active.process,1000)!=WAIT_OBJECT_0)return -4;
    while(!job_empty()&&GetTickCount64()<until)Sleep(1);
    if(!job_empty())return -4;
    // Confirm EOF, but a malformed stream never turns into success.
    int result=active.stopping;
    if(!drain_discard())result=-1;
    finish(result,NULL_EXIT);return result;
}
static BOOL identity_equal(const BY_HANDLE_FILE_INFORMATION*a,const BY_HANDLE_FILE_INFORMATION*b){
    return a->dwVolumeSerialNumber==b->dwVolumeSerialNumber&&a->nFileIndexHigh==b->nFileIndexHigh&&a->nFileIndexLow==b->nFileIndexLow;
}
static BOOL regular_single_link(HANDLE file,BY_HANDLE_FILE_INFORMATION*info){
    return GetFileInformationByHandle(file,info)&&!(info->dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&info->nNumberOfLinks==1&&GetFileType(file)==FILE_TYPE_DISK;
}
static BOOL fixed_helper(WCHAR*path,DWORD cap,WCHAR*directory,HANDLE*locked,HANDLE*dir_lock,BY_HANDLE_FILE_INFORMATION*identity){
    WCHAR module[32768];DWORD n=GetModuleFileNameW(0,module,32768);
    if(!n||n>=32768)return FALSE;
    while(n&&module[n-1]!=L'\\'&&module[n-1]!=L'/')n--;
    if(!n)return FALSE;
    module[n-1]=0;
    HANDLE dir=CreateFileW(module,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,
                            FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,0);
    if(dir==INVALID_HANDLE_VALUE)return FALSE;
    BY_HANDLE_FILE_INFORMATION dinfo={0};
    if(!GetFileInformationByHandle(dir,&dinfo)||!(dinfo.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||
       (dinfo.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){CloseHandle(dir);return FALSE;}
    DWORD dn=GetFinalPathNameByHandleW(dir,directory,cap,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    const WCHAR name[]=L"\\dotty-offline-fixture-worker.exe";
    if(!dn||dn>=cap||dn+sizeof(name)/sizeof(name[0])>cap){CloseHandle(dir);return FALSE;}
    memcpy(path,directory,dn*sizeof(WCHAR));memcpy(path+dn,name,sizeof(name));
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,
                            FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,0);
    if(file==INVALID_HANDLE_VALUE){CloseHandle(dir);return FALSE;}
    BOOL ok=FALSE;BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;BYTE *object=0;
    BY_HANDLE_FILE_INFORMATION info={0};LARGE_INTEGER size;
    DWORD object_length=0,actual=0,got=0,total=0;BYTE block[8192],digest[32];WCHAR final[32768];
    if(!regular_single_link(file,&info)||!GetFileSizeEx(file,&size)||size.QuadPart<64||size.QuadPart>MAX_HELPER)goto done;
    DWORD fn=GetFinalPathNameByHandleW(file,final,32768,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!fn||fn>=32768||CompareStringOrdinal(final,-1,path,-1,TRUE)!=CSTR_EQUAL)goto done;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)<0||
       BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&object_length,sizeof(object_length),&actual,0)<0||
       actual!=sizeof(object_length)||!object_length||object_length>65536)goto done;
    object=(BYTE*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,object_length);if(!object)goto done;
    if(BCryptCreateHash(alg,&hash,object,object_length,0,0,0)<0)goto done;
    for(;;){
      if(!ReadFile(file,block,sizeof(block),&got,0))goto done;
      if(!got)break;
      total+=got;if(total>MAX_HELPER||BCryptHashData(hash,block,got,0)<0)goto done;
    }
    if(total!=(DWORD)size.QuadPart||BCryptFinishHash(hash,digest,sizeof(digest),0)<0||memcmp(digest,WORKER_SHA256,32))goto done;
    *identity=info;ok=TRUE;
done:
    if(hash)BCryptDestroyHash(hash);if(object){SecureZeroMemory(object,object_length);HeapFree(GetProcessHeap(),0,object);}if(alg)BCryptCloseAlgorithmProvider(alg,0);
    if(ok){*locked=file;*dir_lock=dir;}else{CloseHandle(file);CloseHandle(dir);}
    return ok;
}
static BOOL verify_suspended_image(HANDLE process,const BY_HANDLE_FILE_INFORMATION*identity,const WCHAR*fixed){
    WCHAR image[32768];DWORD n=32768;
    if(!QueryFullProcessImageNameW(process,0,image,&n)||!n||n>=32768)return FALSE;
    HANDLE file=CreateFileW(image,FILE_READ_ATTRIBUTES,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,0);
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    BY_HANDLE_FILE_INFORMATION info={0};
    WCHAR final[32768];DWORD fn=GetFinalPathNameByHandleW(file,final,32768,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    BOOL ok=regular_single_link(file,&info)&&identity_equal(identity,&info)&&fn&&fn<32768&&CompareStringOrdinal(final,-1,fixed,-1,TRUE)==CSTR_EQUAL;
    CloseHandle(file);return ok;
}
int32_t dotty_job_start(uint32_t mode){
    if(active.process)return -5;
    last.status=-1;last.exit_code=NULL_EXIT;last.pid=0;last.ms=0;
    if(mode>8)return -1;
    HANDLE lock=0,dir_lock=0,in_read=0,in_write=0,out_read=0,out_write=0,err=0,job=0,sentinel=0;
    PROCESS_INFORMATION pi={0};STARTUPINFOEXW si={0};si.StartupInfo.cb=sizeof si;SIZE_T attrs_size=0;
    SECURITY_ATTRIBUTES sa={sizeof(sa),0,TRUE};
    WCHAR path[32768],directory[32768],cmd[32771],env[MAX_PATH+16],windows_dir[MAX_PATH];
    DWORD written=0;BY_HANDLE_FILE_INFORMATION identity={0};
    BOOL attrs_ready=FALSE;int answer=-1;ULONGLONG started=GetTickCount64();
    if(!fixed_helper(path,32768,directory,&lock,&dir_lock,&identity))goto done;
    size_t n=wcslen(path);if(n+3>32771||wcschr(path,L'"'))goto done;
    cmd[0]=L'"';memcpy(cmd+1,path,n*sizeof(WCHAR));cmd[n+1]=L'"';cmd[n+2]=0;
    DWORD wn=GetWindowsDirectoryW(windows_dir,MAX_PATH);
    if(!wn||wn>=MAX_PATH)goto done;
    const WCHAR sr[]=L"SystemRoot=";
    size_t p=sizeof(sr)/sizeof(sr[0])-1;memcpy(env,sr,p*sizeof(WCHAR));memcpy(env+p,windows_dir,(wn+1)*sizeof(WCHAR));p+=wn+1;env[p]=0;
    if(!CreatePipe(&in_read,&in_write,&sa,4096)||!CreatePipe(&out_read,&out_write,&sa,4096)||
       !SetHandleInformation(in_write,HANDLE_FLAG_INHERIT,0)||!SetHandleInformation(out_read,HANDLE_FLAG_INHERIT,0))goto done;
    err=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,0);
    // Allocate high-index decoy to avoid false collision with child CRT's own low handles.
    HANDLE filler[48]={0};
    for(unsigned i=0;i<48;i++)filler[i]=CreateEventW(NULL,TRUE,FALSE,NULL);
    sentinel=CreateEventW(&sa,TRUE,FALSE,0); // Inheritable test decoy, intentionally not allowed into worker.
    for(unsigned i=0;i<48;i++)close_handle(&filler[i]);
    if(err==INVALID_HANDLE_VALUE||!sentinel)goto done;
    job=CreateJobObjectW(0,0);if(!job)goto done;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit={0};
    limit.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS|JOB_OBJECT_LIMIT_PROCESS_MEMORY;
    limit.BasicLimitInformation.ActiveProcessLimit=1;
    limit.ProcessMemoryLimit=128u*1024u*1024u;
    if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limit,sizeof limit))goto done;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION verified={0};
    if(!QueryInformationJobObject(job,JobObjectExtendedLimitInformation,&verified,sizeof verified,NULL)||
       (verified.BasicLimitInformation.LimitFlags&limit.BasicLimitInformation.LimitFlags)!=limit.BasicLimitInformation.LimitFlags||
       verified.BasicLimitInformation.ActiveProcessLimit!=1||verified.ProcessMemoryLimit!=limit.ProcessMemoryLimit)goto done;
    InitializeProcThreadAttributeList(0,1,0,&attrs_size);
    if(!attrs_size||attrs_size>65536)goto done;
    si.lpAttributeList=(LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(),0,attrs_size);
    if(!si.lpAttributeList||!InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&attrs_size))goto done;
    attrs_ready=TRUE;
    HANDLE only[3]={in_read,out_write,err};
    if(!UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,only,sizeof only,0,0))goto done;
    si.StartupInfo.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    si.StartupInfo.wShowWindow=SW_HIDE;si.StartupInfo.hStdInput=in_read;si.StartupInfo.hStdOutput=out_write;si.StartupInfo.hStdError=err;
    if(!CreateProcessW(path,cmd,0,0,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED|EXTENDED_STARTUPINFO_PRESENT|CREATE_UNICODE_ENVIRONMENT,
                       env,directory,&si.StartupInfo,&pi))goto done;
    close_handle(&in_read);close_handle(&out_write);close_handle(&err);
    // Transfer ownership immediately; cleanup retains exact process/job.
    active.process=pi.hProcess;pi.hProcess=0;active.job=job;job=0;active.output=out_read;out_read=0;
    active.pid=pi.dwProcessId;active.start=started;active.deadline=started+DEADLINE_MS;
    if(!AssignProcessToJobObject(active.job,active.process)){answer=stop_job(-1);goto done;}
    active.assigned=TRUE;
    BOOL in_job=FALSE;
    if(!IsProcessInJob(active.process,active.job,&in_job)||!in_job){answer=stop_job(-1);goto done;}
    if(!verify_suspended_image(active.process,&identity,path)){answer=stop_job(-1);goto done;}
    // Bounded fixed binary private request. No path, argv, user data or command.
    BYTE frame[16]={'D','T','R','1',(BYTE)mode,0,0,0};
    uint64_t decoy=(uint64_t)(uintptr_t)sentinel;
    for(unsigned i=0;i<8;i++)frame[8+i]=(BYTE)(decoy>>(8*i));
    if(ResumeThread(pi.hThread)==(DWORD)-1||!WriteFile(in_write,frame,sizeof frame,&written,0)||written!=sizeof frame){
        answer=stop_job(-1);goto done;
    }
    close_handle(&in_write);answer=1;
done:
    if(pi.hProcess){TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,1000);}
    close_handle(&pi.hThread);close_handle(&pi.hProcess);close_handle(&lock);close_handle(&dir_lock);close_handle(&sentinel);
    close_handle(&in_read);close_handle(&in_write);close_handle(&out_read);close_handle(&out_write);close_handle(&err);close_handle(&job);
    if(attrs_ready)DeleteProcThreadAttributeList(si.lpAttributeList);if(si.lpAttributeList)HeapFree(GetProcessHeap(),0,si.lpAttributeList);
    return answer;
}
static int drain(BOOL*eof){
    *eof=FALSE;
    for(unsigned i=0;i<16;i++){
        DWORD available=0,got=0;
        if(!PeekNamedPipe(active.output,0,0,0,&available,0)){
            if(GetLastError()==ERROR_BROKEN_PIPE){*eof=TRUE;return 0;}
            return -1;
        }
        if(!available)return 0;
        if(available>MAX_OUTPUT-active.length)return -1;
        if(!ReadFile(active.output,active.data+active.length,available,&got,0)||!got||got>available)return -1;
        active.length+=got;
    }
    return 0;
}
int32_t dotty_job_poll(uint32_t wait_ms){
    if(!active.process||wait_ms>20)return -1;
    if(active.stopping)return stop_job(active.stopping);
    if(GetTickCount64()>=active.deadline)return stop_job(-3);
    BOOL eof=FALSE;
    if(drain(&eof)<0)return stop_job(-1);
    DWORD state=WaitForSingleObject(active.process,wait_ms);
    if(state==WAIT_TIMEOUT)return 0;
    if(state!=WAIT_OBJECT_0)return stop_job(-1);
    if(!job_empty()){Sleep(1);return 0;}
    if(drain(&eof)<0||!eof)return stop_job(-1);
    DWORD code=NULL_EXIT;int result=-1;
    if(GetTickCount64()>=active.deadline)result=-3;
    else if(GetExitCodeProcess(active.process,&code)&&active.length==8&&!memcmp(active.data,"DTRS",4)&&
      !active.data[5]&&!active.data[6]&&!active.data[7]&&active.data[4]<=1&&code==active.data[4])result=code?2:1;
    finish(result,(result==1||result==2)?code:NULL_EXIT);
    return result;
}
int32_t dotty_job_cancel(void){return stop_job(-2);}
uint32_t dotty_job_owned(void){return active.process?1:0;}
uint32_t dotty_job_pid(void){return last.pid;}
uint32_t dotty_job_active_pid(void){return active.pid;}
uint32_t dotty_job_exit(void){return last.exit_code;}
uint64_t dotty_job_duration(void){return last.ms;}
uint64_t dotty_job_tick(void){return GetTickCount64();}
uint32_t dotty_job_handles(void){DWORD n=0;if(!GetProcessHandleCount(GetCurrentProcess(),&n))return 0;return n;}
uint32_t dotty_job_selector(void){
    uint8_t b[2]={0};DWORD got=0;HANDLE in=GetStdHandle(STD_INPUT_HANDLE);
    if(!ReadFile(in,b,sizeof b,&got,0)||got!=1)return 0;
    uint8_t extra=0; if(ReadFile(in,&extra,1,&got,0)||GetLastError()!=ERROR_BROKEN_PIPE)return 0;
    return b[0];
}
