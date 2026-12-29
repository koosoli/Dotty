/* One static C translation unit: includes prior preferences root and
 * private atomic adapters once. Distinct consent-only root; no profile access. */
#include "preview-app-root.c"
#define CONSENT_ROOT L"DottyNativePreviewConsent"
static size_t consent_path(const WCHAR* parent,size_t n,WCHAR* full){
    size_t child=units(CONSENT_ROOT);
    if(!path_ok(parent,n)||n+child+1>MAX_BASE)return 0;
    for(size_t i=0;i<n;++i)full[i]=parent[i];
    full[n]=L'\\';
    for(size_t i=0;i<child;++i)full[n+i+1]=CONSENT_ROOT[i];
    full[n+1+child]=0;return n+child+1;
}
API uint32_t dotty_mic_consent_root_validate(uint64_t parent,const uint16_t* path,size_t n,const uint8_t* id,size_t len,
    uint64_t app,const uint8_t* app_id,size_t app_len){
    WCHAR full[MAX_BASE+1];size_t f=consent_path((const WCHAR*)path,n,full);
    if(!f||!dir_bound(parent,(const WCHAR*)path,n,id,len)||
       !dir_bound(app,full,f,app_id,app_len)||
       !sec_verify((HANDLE)(uintptr_t)app,1))return 3;
    return 0;
}
API uint32_t dotty_mic_consent_root_probe(uint64_t parent,const uint16_t* path,size_t n,const uint8_t* id,size_t len,
     uint64_t* out,uint32_t create,uint32_t consent){
    if(!out)return 2;*out=0;
    if(create>1||(create&&consent!=1))return 2;
    WCHAR full[MAX_BASE+1];size_t f=consent_path((const WCHAR*)path,n,full);
    if(!f||!dir_bound(parent,(const WCHAR*)path,n,id,len))return 3;
    NTSTATUS st;
    HANDLE h=private_open((HANDLE)(uintptr_t)parent,CONSENT_ROOT,units(CONSENT_ROOT),
     FILE_LIST_DIRECTORY|FILE_ADD_SUBDIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,
     FILE_SHARE_READ|FILE_SHARE_WRITE,create?FILE_CREATE:FILE_OPEN,FILE_DIRECTORY_FILE,1,&st);
    if(!valid_handle(h))return !create&&(uint32_t)st==0xc0000034u?1:4;
    uint8_t app_id[24];
    if(dotty_os_base_identity((uint64_t)(uintptr_t)h,app_id,24)||
       dotty_mic_consent_root_validate(parent,path,n,id,len,(uint64_t)(uintptr_t)h,app_id,24)){
      CloseHandle(h);return 4;
    }
    *out=(uint64_t)(uintptr_t)h;return 0;
}
