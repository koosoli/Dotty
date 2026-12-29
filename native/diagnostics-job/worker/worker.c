#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdint.h>
#include <string.h>
// Fixed synthetic worker only. No command, user data, filesystem, network,
// actual offline tests or subprocess API.
uint32_t dotty_worker_receive(void) {
    HANDLE in=GetStdHandle(STD_INPUT_HANDLE),out=GetStdHandle(STD_OUTPUT_HANDLE),err=GetStdHandle(STD_ERROR_HANDLE);
    if(GetFileType(in)!=FILE_TYPE_PIPE||GetFileType(out)!=FILE_TYPE_PIPE||GetFileType(err)!=FILE_TYPE_CHAR)return 99;
    uint8_t bytes[16]={0};DWORD used=0,got=0;
    while(used<sizeof bytes){if(!ReadFile(in,bytes+used,(DWORD)sizeof bytes-used,&got,NULL)||!got)return 99;used+=got;}
    if(memcmp(bytes,"DTR1",4)||bytes[4]>8||bytes[5]||bytes[6]||bytes[7])return 99;
    uint64_t sentinel=0;for(int i=7;i>=0;i--)sentinel=sentinel*256+bytes[8+i];
    DWORD flags=0;
    // The test-created inheritable parent event must NOT reach this process.
    if(!sentinel||GetHandleInformation((HANDLE)(uintptr_t)sentinel,&flags))return 99;
    uint8_t extra=0;
    if(ReadFile(in,&extra,1,&got,NULL)||GetLastError()!=ERROR_BROKEN_PIPE)return 99;
    return bytes[4];
}
uint32_t dotty_worker_write(const uint8_t *bytes,uint64_t len) {
    if(!bytes||!len||len>80)return 0;
    DWORD wrote=0;return WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),bytes,(DWORD)len,&wrote,NULL)&&wrote==len;
}
void dotty_worker_delay(uint32_t ms){if(ms==40||ms==300||ms==60000)Sleep(ms);}
void dotty_worker_stderr(void){
    static const char message[]="synthetic-stderr-must-not-leak\n";DWORD wrote;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE),message,sizeof(message)-1,&wrote,NULL);
}
