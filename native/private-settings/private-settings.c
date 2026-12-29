/* Dedicated experimental private preview settings namespace adapter.
 * Reuses verified native atomic helpers in adapter.c. No real profile path
 * discovery; trusted app-owned parent supplied by native host. Only fixed
 * DottyPreviewSettings and generated immutable sequence records. */
#include "adapter.c"
#include <aclapi.h>
#include <sddl.h>

#define SETTINGS_DIR L"DottyPreviewSettings"
#define SETTINGS_LOCK L".writer.lock"
#define SETTINGS_MAX 262144u
#define SETTINGS_MAX_GENERATIONS 8u
#define SETTINGS_MAX_ENTRIES 16u

typedef struct {
    TOKEN_USER *user;
    BYTE system[SECURITY_MAX_SID_SIZE];
    ACL *acl;
    SECURITY_DESCRIPTOR sd;
} SettingsSecurity;

static void sec_free(SettingsSecurity *s){
    if(s->acl)HeapFree(GetProcessHeap(),0,s->acl);
    if(s->user)HeapFree(GetProcessHeap(),0,s->user);
    s->acl=NULL;s->user=NULL;
}
static int sec_open(SettingsSecurity *s,int directory){
    s->user=NULL;s->acl=NULL;
    HANDLE token=NULL;DWORD need=0,system_size=sizeof s->system;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return 0;
    GetTokenInformation(token,TokenUser,NULL,0,&need);
    if(!need||need>65536){CloseHandle(token);return 0;}
    s->user=(TOKEN_USER*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,need);
    int ok=s->user&&GetTokenInformation(token,TokenUser,s->user,need,&need);
    CloseHandle(token);
    if(!ok||!IsValidSid(s->user->User.Sid)||!CreateWellKnownSid(WinLocalSystemSid,NULL,s->system,&system_size)||
       EqualSid(s->user->User.Sid,s->system)){sec_free(s);return 0;}
    DWORD bytes=sizeof(ACL)+2*(sizeof(ACCESS_ALLOWED_ACE)-sizeof(DWORD))+
        GetLengthSid(s->user->User.Sid)+GetLengthSid(s->system);
    s->acl=(ACL*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,bytes);
    DWORD flags=directory?(OBJECT_INHERIT_ACE|CONTAINER_INHERIT_ACE):0;
    if(!s->acl||!InitializeAcl(s->acl,bytes,ACL_REVISION)||
       !AddAccessAllowedAceEx(s->acl,ACL_REVISION,flags,FILE_ALL_ACCESS,s->user->User.Sid)||
       !AddAccessAllowedAceEx(s->acl,ACL_REVISION,flags,FILE_ALL_ACCESS,s->system)||
       !InitializeSecurityDescriptor(&s->sd,SECURITY_DESCRIPTOR_REVISION)||
       !SetSecurityDescriptorOwner(&s->sd,s->user->User.Sid,FALSE)||
       !SetSecurityDescriptorDacl(&s->sd,TRUE,s->acl,FALSE)||
       !SetSecurityDescriptorControl(&s->sd,SE_DACL_PROTECTED,SE_DACL_PROTECTED)){
        sec_free(s);return 0;
    }
    return 1;
}
static int sec_verify(HANDLE h,int directory){
    SettingsSecurity s;
    if(!valid_handle(h)||!sec_open(&s,directory))return 0;
    PSID owner=NULL;PACL dacl=NULL;PSECURITY_DESCRIPTOR sd=NULL;
    DWORD result=GetSecurityInfo(h,SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,
        &owner,NULL,&dacl,NULL,&sd);
    SECURITY_DESCRIPTOR_CONTROL ctl=0;DWORD rev=0;ACL_SIZE_INFORMATION info;
    int ok=result==ERROR_SUCCESS&&owner&&EqualSid(owner,s.user->User.Sid)&&dacl&&sd&&
        GetSecurityDescriptorControl(sd,&ctl,&rev)&&(ctl&SE_DACL_PROTECTED)&&
        GetAclInformation(dacl,&info,sizeof info,AclSizeInformation)&&info.AceCount==2;
    unsigned user=0,system=0;BYTE flags=directory?(OBJECT_INHERIT_ACE|CONTAINER_INHERIT_ACE):0;
    if(ok)for(DWORD i=0;i<info.AceCount;i++){
        void *raw=NULL;
        if(!GetAce(dacl,i,&raw)||!raw){ok=0;break;}
        ACCESS_ALLOWED_ACE *ace=(ACCESS_ALLOWED_ACE*)raw;
        PSID sid=&ace->SidStart;
        if(ace->Header.AceType!=ACCESS_ALLOWED_ACE_TYPE||ace->Header.AceFlags!=flags||
           ace->Header.AceSize<sizeof(ACCESS_ALLOWED_ACE)||ace->Mask!=FILE_ALL_ACCESS||!IsValidSid(sid)){ok=0;break;}
        if(EqualSid(sid,s.user->User.Sid))user++;
        else if(EqualSid(sid,s.system))system++;
        else {ok=0;break;}
    }
    if(sd)LocalFree(sd);sec_free(&s);return ok&&user==1&&system==1;
}
static HANDLE private_open(HANDLE dir,const WCHAR *leaf,size_t n,ACCESS_MASK access,ULONG share,ULONG disposition,ULONG options,int directory,NTSTATUS *status){
    if(status)*status=(NTSTATUS)0xc000000du;
    if(!n||n>128||!clean_dir(dir))return INVALID_HANDLE_VALUE;
    SettingsSecurity security;
    if(!sec_open(&security,directory))return INVALID_HANDLE_VALUE;
    UNICODE_STRING us;
    us.Buffer=(PWSTR)leaf;us.Length=(USHORT)(2*n);us.MaximumLength=us.Length;
    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa,&us,OBJ_CASE_INSENSITIVE|OBJ_DONT_REPARSE,dir,
        disposition==FILE_OPEN?NULL:&security.sd);
    IO_STATUS_BLOCK iosb;
    HANDLE h=NULL;
    NTSTATUS st=NtCreateFile(&h,access|READ_CONTROL,&oa,&iosb,NULL,FILE_ATTRIBUTE_NORMAL,share,disposition,
        options|FILE_SYNCHRONOUS_IO_NONALERT|FILE_OPEN_REPARSE_POINT,NULL,0);
    sec_free(&security);
    if(status)*status=st;
    if(st<0||!valid_handle(h))return INVALID_HANDLE_VALUE;
    if(!sec_verify(h,directory)){CloseHandle(h);if(status)*status=(NTSTATUS)0xc0000022u;return INVALID_HANDLE_VALUE;}
    return h;
}
static size_t settings_path(const WCHAR *root,size_t rn,WCHAR *out){
    if(!path_ok(root,rn))return 0;
    size_t len=units(SETTINGS_DIR);
    if(rn+1+len>MAX_BASE)return 0;
    for(size_t i=0;i<rn;i++)out[i]=root[i];
    out[rn]=L'\\';
    for(size_t i=0;i<len;i++)out[rn+1+i]=SETTINGS_DIR[i];
    out[rn+1+len]=0;return rn+1+len;
}
static int settings_dir_bound(uint64_t parent,const WCHAR *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen){
    WCHAR full[MAX_BASE+1];size_t n=settings_path(path,plen,full);
    return n&&dir_bound(parent,path,plen,parent_id,ilen)&&dir_bound(dir,full,n,dir_id,dlen)&&
        sec_verify((HANDLE)(uintptr_t)dir,1);
}
API uint32_t dotty_preview_settings_probe(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,uint64_t *out,uint32_t create,uint32_t consent){
    if(!out)return 2;*out=0;
    if(create>1||(create&&consent!=1))return 2;
    WCHAR full[MAX_BASE+1];size_t n=settings_path((const WCHAR*)path,plen,full);
    if(!n||!dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen))return 3;
    NTSTATUS status;
    HANDLE h=private_open((HANDLE)(uintptr_t)parent,SETTINGS_DIR,units(SETTINGS_DIR),
        FILE_LIST_DIRECTORY|FILE_ADD_FILE|FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        create?FILE_CREATE:FILE_OPEN,FILE_DIRECTORY_FILE,1,&status);
    if(!valid_handle(h))return !create&&(uint32_t)status==0xc0000034u?1:4;
    if(!clean_dir(h)||!exact_path(h,full,n)||!dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen)){
        CloseHandle(h);return 4;
    }
    *out=(uint64_t)(uintptr_t)h;return 0;
}
static int leaf_private(HANDLE h,const WCHAR *name,size_t n,FILE_STANDARD_INFO *s,FILE_ID_INFO *i){
    return file_meta(h,s,i)&&exact_leaf(h,name,n)&&sec_verify(h,0);
}
API uint32_t dotty_preview_settings_lock(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t *out,uint32_t consent){
    if(!out)return 2;*out=0;
    if(consent!=1)return 2;
    if(!settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen))return 3;
    HANDLE file=private_open((HANDLE)(uintptr_t)dir,SETTINGS_LOCK,units(SETTINGS_LOCK),
        FILE_READ_DATA|FILE_READ_ATTRIBUTES|SYNCHRONIZE,0,FILE_OPEN_IF,FILE_NON_DIRECTORY_FILE,0,NULL);
    FILE_STANDARD_INFO s;FILE_ID_INFO i;
    if(!valid_handle(file)||!leaf_private(file,SETTINGS_LOCK,units(SETTINGS_LOCK),&s,&i)||s.EndOfFile.QuadPart!=0){
        if(valid_handle(file))CloseHandle(file);return 4;
    }
    *out=(uint64_t)(uintptr_t)file;return 0;
}
static int lock_bound(HANDLE dir,HANDLE lock){
    FILE_STANDARD_INFO s;FILE_ID_INFO i;
    if(!leaf_private(lock,SETTINGS_LOCK,units(SETTINGS_LOCK),&s,&i)||s.EndOfFile.QuadPart!=0)return 0;
    // Compare exact full lock path against pinned directory canonical path.
    WCHAR full[512],target[512];
    DWORD a=GetFinalPathNameByHandleW(dir,full,512,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    DWORD b=GetFinalPathNameByHandleW(lock,target,512,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    size_t n=units(SETTINGS_LOCK);
    return a>0&&a<512&&b==a+1+n&&b<512&&equal_units(full,target,a)&&target[a]==L'\\'&&equal_units(target+a+1,SETTINGS_LOCK,n);
}
static size_t generation_name(uint64_t seq,WCHAR *name){
    const WCHAR *prefix=L"PreviewSettings-";
    size_t at=units(prefix);for(size_t i=0;i<at;i++)name[i]=prefix[i];
    const WCHAR *digits=L"0123456789abcdef";
    for(unsigned i=0;i<16;i++)name[at+i]=digits[(seq>>(4*(15-i)))&15];
    at+=16;const WCHAR *ext=L".json";
    for(unsigned i=0;i<5;i++)name[at+i]=ext[i];
    name[at+5]=0;return at+5;
}
static int generation_parse(const WCHAR *name,size_t n,uint64_t *seq){
    const WCHAR *prefix=L"PreviewSettings-";size_t l=units(prefix);
    if(n!=l+16+5||!equal_units(name,prefix,l)||!equal_units(name+l+16,L".json",5))return 0;
    uint64_t v=0;
    for(unsigned i=0;i<16;i++){
        WCHAR c=name[l+i];if(!hex(c))return 0;
        v=(v<<4)|(uint64_t)(digit(c)?c-L'0':c-L'a'+10);
    }
    if(!v)return 0;*seq=v;return 1;
}
static int staging_name(const WCHAR *name,size_t n){
    uint64_t ignored;
    return n>5&&name[0]==L'.'&&equal_units(name+n-4,L".tmp",4)&&generation_parse(name+1,n-5,&ignored);
}
static int inspect_entry(HANDLE dir,const WCHAR *name,size_t n,int generation){
    HANDLE file=private_open(dir,name,n,FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ,FILE_OPEN,FILE_NON_DIRECTORY_FILE,0,NULL);
    if(!valid_handle(file))return 0;
    FILE_STANDARD_INFO s;FILE_ID_INFO i;
    int ok=leaf_private(file,name,n,&s,&i)&&s.EndOfFile.QuadPart>=0&&s.EndOfFile.QuadPart<=SETTINGS_MAX&&(!generation||s.EndOfFile.QuadPart>0);
    CloseHandle(file);return ok;
}
/* List ONLY the dedicated protected namespace. Fixed generated names,
 * bound entry count (including interrupted stages), exact ACL/identity
 * verification by relative file handles. No deletion, no recursion. */
static uint32_t settings_list(HANDLE dir,HANDLE lock,uint64_t *seq,size_t cap,uint32_t *count,uint32_t *stages){
    if(!count||!stages)return 2;*count=0;*stages=0;
    if(!seq||cap!=SETTINGS_MAX_GENERATIONS||!lock_bound(dir,lock)||!sec_verify(dir,1))return 3;
    __declspec(align(8)) BYTE data[2048];
    unsigned total=0;int restart=1;
    for(;;){
        if(!GetFileInformationByHandleEx(dir,restart?FileIdBothDirectoryRestartInfo:FileIdBothDirectoryInfo,data,sizeof data)){
            if(GetLastError()==ERROR_NO_MORE_FILES)break;return 4;
        }
        restart=0;size_t offset=0;
        for(;;){
            if(offset>sizeof data-sizeof(FILE_ID_BOTH_DIR_INFO))return 4;
            FILE_ID_BOTH_DIR_INFO *entry=(FILE_ID_BOTH_DIR_INFO*)(data+offset);
            size_t bytes=entry->FileNameLength,n=bytes/2;
            if(bytes%2||bytes>sizeof data-offset-offsetof(FILE_ID_BOTH_DIR_INFO,FileName))return 4;
            const WCHAR *name=entry->FileName;
            if(!same_literal(name,n,L".")&&!same_literal(name,n,L"..")){
                if(++total>SETTINGS_MAX_ENTRIES)return 5;
                uint64_t value=0;
                if(same_literal(name,n,SETTINGS_LOCK)){
                    if(!lock_bound(dir,lock))return 3;
                }else if(generation_parse(name,n,&value)){
                    if(*count>=cap||!inspect_entry(dir,name,n,1))return 5;
                    seq[(*count)++]=value;
                }else if(staging_name(name,n)){
                    if(!inspect_entry(dir,name,n,0))return 5;
                    (*stages)++;
                }else return 5;
            }
            if(!entry->NextEntryOffset)break;
            if(entry->NextEntryOffset<offsetof(FILE_ID_BOTH_DIR_INFO,FileName)+bytes||
               entry->NextEntryOffset>sizeof data-offset)return 4;
            offset+=entry->NextEntryOffset;
        }
    }
    for(unsigned a=1;a<*count;a++){
        uint64_t v=seq[a];unsigned b=a;
        while(b>0&&seq[b-1]>v){seq[b]=seq[b-1];b--;}
        seq[b]=v;
    }
    for(unsigned a=1;a<*count;a++)if(seq[a-1]==seq[a])return 5;
    return 0;
}
API uint32_t dotty_preview_settings_list(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t *seq,size_t cap,uint32_t *count,uint32_t *stages){
    if(!count||!stages)return 2;*count=*stages=0;
    if(!settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen))return 3;
    return settings_list((HANDLE)(uintptr_t)dir,(HANDLE)(uintptr_t)lock,seq,cap,count,stages);
}
static uint32_t preview_settings_read_impl(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t seq,uint8_t *out,size_t cap,uint32_t *length,uint8_t *bound_id){
    if(!length)return 2;*length=0;if(bound_id)for(unsigned z=0;z<24;z++)bound_id[z]=0;
    if(!seq||!out||!cap||cap>SETTINGS_MAX)return 2;
    if(!settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)||!lock_bound((HANDLE)(uintptr_t)dir,(HANDLE)(uintptr_t)lock))return 3;
    WCHAR name[64];size_t n=generation_name(seq,name);
    HANDLE file=private_open((HANDLE)(uintptr_t)dir,name,n,FILE_READ_DATA|FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ,FILE_OPEN,FILE_NON_DIRECTORY_FILE,0,NULL);
    if(!valid_handle(file))return 4;
    FILE_STANDARD_INFO s,last;FILE_ID_INFO i,j;uint32_t status=6;
    if(leaf_private(file,name,n,&s,&i)&&s.EndOfFile.QuadPart>0&&s.EndOfFile.QuadPart<=(LONGLONG)cap){
        DWORD total=(DWORD)s.EndOfFile.QuadPart,at=0;
        while(at<total){DWORD got=0;if(!ReadFile(file,out+at,total-at,&got,NULL)||!got)break;at+=got;}
        if(at==total&&leaf_private(file,name,n,&last,&j)&&same_id(&i,&j)&&s.EndOfFile.QuadPart==last.EndOfFile.QuadPart&&
           settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)){
            *length=total;if(bound_id)serialize_id(&j,bound_id);status=0;
        }
    }
    CloseHandle(file);if(status){volatile uint8_t *clear=out;for(size_t z=0;z<cap;z++)clear[z]=0;}return status;
}

API uint32_t dotty_preview_settings_read(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t seq,uint8_t *out,size_t cap,uint32_t *length){
    return preview_settings_read_impl(parent,path,plen,parent_id,ilen,dir,dir_id,dlen,lock,seq,out,cap,length,NULL);
}
API uint32_t dotty_preview_settings_read_bound(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t seq,uint8_t *out,size_t cap,uint32_t *length,uint8_t *file_id,size_t fidlen){
    if(!file_id||fidlen!=24){if(length)*length=0;return 2;}
    return preview_settings_read_impl(parent,path,plen,parent_id,ilen,dir,dir_id,dlen,lock,seq,out,cap,length,file_id);
}
API uint32_t dotty_preview_settings_publish(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t seq,const uint8_t *bytes,size_t size,uint32_t consent){
    if(consent!=1)return 1;
    if(!seq||!bytes||!size||size>SETTINGS_MAX)return 2;
    HANDLE directory=(HANDLE)(uintptr_t)dir,writer=(HANDLE)(uintptr_t)lock;
    if(!settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)||!lock_bound(directory,writer))return 3;
    uint64_t generations[SETTINGS_MAX_GENERATIONS];uint32_t count=0,stages=0;
    uint32_t list=settings_list(directory,writer,generations,SETTINGS_MAX_GENERATIONS,&count,&stages);
    if(list||count>=SETTINGS_MAX_GENERATIONS||(count&&seq<=generations[count-1]))return 10;
    WCHAR name[64],temp[64];size_t n=generation_name(seq,name);temp[0]=L'.';
    for(size_t i=0;i<n;i++)temp[i+1]=name[i];for(size_t i=0;i<4;i++)temp[n+1+i]=L".tmp"[i];size_t tn=n+5;
    HANDLE file=private_open(directory,temp,tn,FILE_WRITE_DATA|FILE_READ_ATTRIBUTES|DELETE|SYNCHRONIZE,0,FILE_CREATE,FILE_NON_DIRECTORY_FILE,0,NULL);
    if(!valid_handle(file))return 5;
    FILE_STANDARD_INFO before,after;FILE_ID_INFO first,last;uint32_t status=6;
    if(leaf_private(file,temp,tn,&before,&first)&&before.EndOfFile.QuadPart==0){
        DWORD written=0;
        if(WriteFile(file,bytes,(DWORD)size,&written,NULL)&&written==size&&FlushFileBuffers(file)&&
           leaf_private(file,temp,tn,&after,&last)&&same_id(&first,&last)&&after.EndOfFile.QuadPart==(LONGLONG)size&&
           settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)&&lock_bound(directory,writer)){
            status=7;
            if(rename_new(file,directory,name,n)){
                status=leaf_private(file,name,n,&after,&last)&&same_id(&first,&last)&&
                    settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)&&lock_bound(directory,writer)?0:9;
                CloseHandle(file);return status;
            }
        }
    }
    if(!remove_open_temp(file))status=8;
    CloseHandle(file);return status;
}

/* Explicit bounded retention: only the verified oldest generation when
 * >3 committed records, private ACL and exact file ID rechecked by held
 * file handle. No path-based deletion or automatic cleanup, never latest 3.
 */
API uint32_t dotty_preview_settings_generation_id(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t seq,uint8_t *file_id,size_t cap){
    if(!seq||!file_id||cap!=24)return 2;
    for(unsigned z=0;z<24;z++)file_id[z]=0;
    HANDLE directory=(HANDLE)(uintptr_t)dir;
    if(!settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)||!lock_bound(directory,(HANDLE)(uintptr_t)lock))return 3;
    WCHAR name[64];size_t n=generation_name(seq,name);
    HANDLE file=private_open(directory,name,n,FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ,FILE_OPEN,FILE_NON_DIRECTORY_FILE,0,NULL);
    if(!valid_handle(file))return 4;
    FILE_STANDARD_INFO s;FILE_ID_INFO i;uint32_t status=6;
    if(leaf_private(file,name,n,&s,&i)&&s.EndOfFile.QuadPart>0&&s.EndOfFile.QuadPart<=SETTINGS_MAX){
        serialize_id(&i,file_id);status=0;
    }
    CloseHandle(file);return status;
}
API uint32_t dotty_preview_settings_prune_oldest(uint64_t parent,const uint16_t *path,size_t plen,const uint8_t *parent_id,size_t ilen,
    uint64_t dir,const uint8_t *dir_id,size_t dlen,uint64_t lock,uint64_t seq,const uint8_t *expected,size_t expected_len,uint32_t consent){
    if(consent!=1)return 1;
    if(!seq||!expected||expected_len!=24)return 2;
    HANDLE directory=(HANDLE)(uintptr_t)dir,writer=(HANDLE)(uintptr_t)lock;
    if(!settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)||!lock_bound(directory,writer))return 3;
    uint64_t generations[SETTINGS_MAX_GENERATIONS];uint32_t count=0,stages=0;
    if(settings_list(directory,writer,generations,SETTINGS_MAX_GENERATIONS,&count,&stages)||count<=3||seq!=generations[0])return 10;
    WCHAR name[64];size_t n=generation_name(seq,name);
    HANDLE file=private_open(directory,name,n,FILE_READ_ATTRIBUTES|DELETE|SYNCHRONIZE,0,FILE_OPEN,FILE_NON_DIRECTORY_FILE,0,NULL);
    if(!valid_handle(file))return 4;
    uint32_t status=6;FILE_STANDARD_INFO s;FILE_ID_INFO i;uint8_t actual[24];
    if(leaf_private(file,name,n,&s,&i)&&s.EndOfFile.QuadPart>0&&s.EndOfFile.QuadPart<=SETTINGS_MAX){
        serialize_id(&i,actual);int equal=1;for(unsigned z=0;z<24;z++)if(actual[z]!=expected[z])equal=0;
        if(equal&&settings_dir_bound(parent,(const WCHAR*)path,plen,parent_id,ilen,dir,dir_id,dlen)&&lock_bound(directory,writer)){
            status=remove_open_temp(file)?0:8;
        }
    }
    CloseHandle(file);return status;
}
