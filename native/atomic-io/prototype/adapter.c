/* Synthetic Windows native-host proof, not integrated in Dotty.
 * Only trusted UI-side caller may hold these handles / call these ABI symbols.
 * A boolean test gate is not an authorization credential: production caller
 * must bind a one-shot approval to directory identity, name, kind and bytes.
 */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <winternl.h>
#include <stdint.h>
#include <stddef.h>

#ifndef API
#define API __declspec(dllexport)
#endif
#define MAX_BASE 480
#define MAX_FILE (16u*1024u*1024u)
#define MAX_READ 262144u
typedef NTSTATUS (NTAPI *nt_set_info_fn)(HANDLE,PIO_STATUS_BLOCK,PVOID,ULONG,FILE_INFORMATION_CLASS);

static int valid_handle(HANDLE h) { return h != NULL && h != INVALID_HANDLE_VALUE; }
static int equal_units(const WCHAR *a,const WCHAR *b,size_t n) {
    for(size_t i=0;i<n;++i)if(a[i]!=b[i])return 0;
    return 1;
}
static size_t units(const WCHAR *s){ size_t n=0;while(s[n])++n;return n; }
static int invalid_unit(WCHAR c) {
    return c<32 || (c>=0x202a && c<=0x202e) || (c>=0x2066 && c<=0x2069)
        || c==L'<' || c==L'>' || c==L':' || c==L'"' || c==L'|' || c==L'?' || c==L'*' || c==L'/';
}
static int path_ok(const WCHAR *s,size_t n) {
    if(!s||n<4||n>MAX_BASE||!((s[0]>=L'A'&&s[0]<=L'Z')||(s[0]>=L'a'&&s[0]<=L'z'))||s[1]!=L':'||s[2]!=L'\\')return 0;
    size_t start=3;
    for(size_t i=3;i<=n;++i){
        if(i==n||s[i]==L'\\'){
            size_t len=i-start;
            if(!len || s[i-1]==L'.' || s[i-1]==L' ')return 0;
            start=i+1;continue;
        }
        if(invalid_unit(s[i]))return 0;
        if(s[i]>=0xd800 && s[i]<=0xdbff){if(i+1>=n||s[i+1]<0xdc00||s[i+1]>0xdfff)return 0;++i;}
        else if(s[i]>=0xdc00&&s[i]<=0xdfff)return 0;
    }
    return 1;
}
static int exact_path(HANDLE h,const WCHAR *path,size_t n){
    WCHAR final[512];
    DWORD k=GetFinalPathNameByHandleW(h,final,512,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    return k==n+4 && k<512 && final[0]==L'\\'&&final[1]==L'\\'&&final[2]==L'?'&&final[3]==L'\\'
        && equal_units(final+4,path,n);
}
static int exact_leaf(HANDLE h,const WCHAR *name,size_t n){
    WCHAR final[512];
    DWORD k=GetFinalPathNameByHandleW(h,final,512,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    return k>n && k<512 && final[k-(DWORD)n-1]==L'\\' && equal_units(final+k-n,name,n);
}
static int clean_dir(HANDLE h){
    FILE_ATTRIBUTE_TAG_INFO a;
    return valid_handle(h)&&GetFileInformationByHandleEx(h,FileAttributeTagInfo,&a,sizeof a)
        && (a.FileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&!(a.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT);
}
static int file_meta(HANDLE h,FILE_STANDARD_INFO *s,FILE_ID_INFO *i){
    FILE_ATTRIBUTE_TAG_INFO a;
    return valid_handle(h)&&GetFileInformationByHandleEx(h,FileAttributeTagInfo,&a,sizeof a)
        && !(a.FileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))
        && GetFileInformationByHandleEx(h,FileStandardInfo,s,sizeof *s)
        && s->NumberOfLinks==1 && !s->DeletePending && !s->Directory
        && GetFileInformationByHandleEx(h,FileIdInfo,i,sizeof *i);
}
static int same_id(FILE_ID_INFO *a,FILE_ID_INFO *b){
    if(a->VolumeSerialNumber!=b->VolumeSerialNumber)return 0;
    for(int i=0;i<16;++i)if(a->FileId.Identifier[i]!=b->FileId.Identifier[i])return 0;
    return 1;
}
static HANDLE rel_open(HANDLE dir,const WCHAR *leaf,size_t n,ACCESS_MASK access,ULONG share,ULONG disposition,ULONG opts) {
    if(!n||n>128||!clean_dir(dir))return INVALID_HANDLE_VALUE;
    UNICODE_STRING us;
    us.Buffer=(PWSTR)leaf;us.Length=(USHORT)(2*n);us.MaximumLength=us.Length;
    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa,&us,OBJ_CASE_INSENSITIVE|OBJ_DONT_REPARSE,dir,NULL);
    IO_STATUS_BLOCK iosb;
    HANDLE h=NULL;
    NTSTATUS st=NtCreateFile(&h,access,&oa,&iosb,NULL,FILE_ATTRIBUTE_NORMAL,share,disposition,
        opts|FILE_SYNCHRONOUS_IO_NONALERT|FILE_OPEN_REPARSE_POINT,NULL,0);
    if(st<0||!valid_handle(h))return INVALID_HANDLE_VALUE;
    return h;
}
API uint64_t dotty_os_open_base(const uint16_t *path,size_t n){
    const WCHAR *s=(const WCHAR*)path;
    if(!path_ok(s,n))return 0;
    WCHAR base[MAX_BASE+1];
    for(size_t i=0;i<n;++i)base[i]=s[i];
    base[n]=0;
    HANDLE h=CreateFileW(base,FILE_LIST_DIRECTORY|FILE_ADD_SUBDIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(!clean_dir(h)||!exact_path(h,s,n)){if(valid_handle(h))CloseHandle(h);return 0;}
    return (uint64_t)(uintptr_t)h;
}
API void dotty_os_close_base(uint64_t base){
    HANDLE h=(HANDLE)(uintptr_t)base;
    if(valid_handle(h))CloseHandle(h);
}
static int digit(WCHAR c){return c>=L'0'&&c<=L'9';}
static int hex(WCHAR c){return digit(c)||(c>=L'a'&&c<=L'f');}
static int same_literal(const WCHAR *leaf,size_t n,const WCHAR *literal){
    return n==units(literal)&&equal_units(leaf,literal,n);
}
static int output_name_ok(const WCHAR *name,size_t n,uint32_t kind){
    if(!name||n<29||n>30||!equal_units(name,L"Dotty-",6))return 0;
    for(size_t i=6;i<16;++i){if(i==10||i==13){if(name[i]!=L'-')return 0;}else if(!digit(name[i]))return 0;}
    if(name[16]!=L'-'||name[25]!=L'.')return 0;
    for(size_t i=17;i<25;++i)if(!hex(name[i]))return 0;
    const WCHAR *e=name+26;size_t len=n-26;
    if(kind==1)return same_literal(e,len,L"json");
    if(kind!=0)return 0;
    return same_literal(e,len,L"pdf")||same_literal(e,len,L"txt")||same_literal(e,len,L"csv")||
        same_literal(e,len,L"xlsx")||same_literal(e,len,L"pptx")||same_literal(e,len,L"png")||same_literal(e,len,L"jpg");
}
static int rename_new(HANDLE temp,HANDLE dir,const WCHAR *name,size_t n){
    struct { BOOLEAN ReplaceIfExists; HANDLE RootDirectory; ULONG FileNameLength; WCHAR FileName[64]; } info;
    info.ReplaceIfExists=FALSE;info.RootDirectory=dir;info.FileNameLength=(ULONG)(n*2);
    for(size_t i=0;i<n;++i)info.FileName[i]=name[i];
    HMODULE ntdll=GetModuleHandleW(L"ntdll.dll");
    nt_set_info_fn fn=ntdll?(nt_set_info_fn)GetProcAddress(ntdll,"NtSetInformationFile"):NULL;
    if(!fn)return 0;
    IO_STATUS_BLOCK iosb;
    NTSTATUS s=fn(temp,&iosb,&info,(ULONG)(offsetof(typeof(info),FileName)+n*2),(FILE_INFORMATION_CLASS)10);
    return s>=0;
}
static int remove_open_temp(HANDLE h){
    FILE_DISPOSITION_INFO d;d.DeleteFile=TRUE;
    return SetFileInformationByHandle(h,FileDispositionInfo,&d,sizeof d)!=0;
}
/* 0 OK; 1 consent refused; 2 validation; 3 invalid base;
 * 4 target dir refused; 5 temp collision/failure; 6 file identity/write;
 * 7 rename refused (including existing target); 8 cleanup failure.
 * Rename moves the same open, exclusively shared temp handle, not a path.
 */
typedef int (*directory_guard)(void *);
static uint32_t publish_pinned(HANDLE root,HANDLE dir,const WCHAR *name,size_t n,
    const uint8_t *bytes,size_t size,directory_guard guard,void *context){
    /* Caller owns both directory handles; no close inside shared writer. */
    if(guard&&!guard(context))return 4;
    WCHAR tmp[64];
    tmp[0]=L'.';
    for(size_t i=0;i<n;++i)tmp[i+1]=name[i];
    const WCHAR *suffix=L".tmp";
    for(size_t i=0;i<4;++i)tmp[n+1+i]=suffix[i];
    size_t tn=n+5;
    HANDLE file=rel_open(dir,tmp,tn,FILE_WRITE_DATA|FILE_READ_ATTRIBUTES|DELETE|SYNCHRONIZE,0,FILE_CREATE,FILE_NON_DIRECTORY_FILE);
    if(!valid_handle(file))return 5;
    uint32_t outcome=6;
    FILE_STANDARD_INFO before,after;
    FILE_ID_INFO first,last;
    if(file_meta(file,&before,&first)&&before.EndOfFile.QuadPart==0&&exact_leaf(file,tmp,tn)){
        size_t at=0;
        while(at<size){
            DWORD written=0;
            DWORD chunk=(DWORD)((size-at)>1048576u?1048576u:(size-at));
            if(!WriteFile(file,bytes+at,chunk,&written,NULL)||!written)break;
            at+=written;
        }
        if(at==size&&FlushFileBuffers(file)&&file_meta(file,&after,&last)&&same_id(&first,&last)
            &&after.EndOfFile.QuadPart==(LONGLONG)size&&clean_dir(dir)&&clean_dir(root)
            &&(!guard||guard(context))){
            outcome=7;
            if(rename_new(file,dir,name,n)){
                // Publication boundary crossed: never delete a successful final
                // path merely because a later verification reports an error.
                uint32_t result=0;
                if(guard&&(!guard(context)||!exact_leaf(file,name,n)))result=9;
                CloseHandle(file);return result;
            }
        }
    }
    if(!remove_open_temp(file))outcome=8;
    CloseHandle(file);return outcome;
}
/* Old probe ABI kept solely for existing synthetic regression fixtures.
 * Production candidate must use preapproved bound child API below instead. */
API uint32_t dotty_os_publish(uint64_t base,uint32_t kind,const uint16_t *filename,size_t n,const uint8_t *bytes,size_t size,uint32_t consent){
    if(consent!=1)return 1;
    const WCHAR *name=(const WCHAR*)filename;
    if(!output_name_ok(name,n,kind)||!bytes||!size||size>MAX_FILE)return 2;
    HANDLE root=(HANDLE)(uintptr_t)base;
    if(!clean_dir(root))return 3;
    const WCHAR *child=kind==1?L"workflows":L"outputs";
    HANDLE dir=rel_open(root,child,units(child),FILE_LIST_DIRECTORY|FILE_ADD_FILE|FILE_READ_ATTRIBUTES|SYNCHRONIZE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,FILE_OPEN_IF,FILE_DIRECTORY_FILE);
    if(!clean_dir(dir)||!exact_leaf(dir,child,units(child))){if(valid_handle(dir))CloseHandle(dir);return 4;}
    uint32_t status=publish_pinned(root,dir,name,n,bytes,size,NULL,NULL);
    CloseHandle(dir);return status;
}
static int read_name_ok(const WCHAR *name,size_t n){
    if(!name||n<3||n>120||name[0]==L'.'||name[n-1]==L'.'||name[n-1]==L' ')return 0;
    size_t dot=n;
    for(size_t i=0;i<n;++i){if(invalid_unit(name[i])||name[i]==L'\\')return 0;if(name[i]==L'.')dot=i;}
    if(dot==0||dot==n)return 0;
    const WCHAR *ext=name+dot+1;size_t len=n-dot-1;
    return same_literal(ext,len,L"js")||same_literal(ext,len,L"cjs")||same_literal(ext,len,L"mjs")||same_literal(ext,len,L"ts")||same_literal(ext,len,L"json");
}
/* Bounded synthetic read-only leaf proof; actual project-check still owns
 * nested path traversal, fatal UTF-8/NUL policy, and syntax-only compilation.
 */
API uint32_t dotty_os_read_leaf(uint64_t base,const uint16_t *filename,size_t n,uint8_t *out,size_t cap,uint32_t *length){
    if(!length)return 2;*length=0;
    const WCHAR *name=(const WCHAR*)filename;
    if(!read_name_ok(name,n)||!out||cap>MAX_READ)return 2;
    HANDLE root=(HANDLE)(uintptr_t)base;
    if(!clean_dir(root))return 3;
    HANDLE file=rel_open(root,name,n,FILE_READ_DATA|FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ,FILE_OPEN,FILE_NON_DIRECTORY_FILE);
    if(!valid_handle(file))return 4;
    FILE_STANDARD_INFO before,after;FILE_ID_INFO first,last;
    uint32_t outcome=6;
    if(file_meta(file,&before,&first)&&exact_leaf(file,name,n)&&before.EndOfFile.QuadPart>=0&&before.EndOfFile.QuadPart<=(LONGLONG)cap){
        DWORD total=(DWORD)before.EndOfFile.QuadPart,at=0;
        while(at<total){DWORD got=0;if(!ReadFile(file,out+at,total-at,&got,NULL)||!got)break;at+=got;}
        if(at==total&&file_meta(file,&after,&last)&&same_id(&first,&last)&&before.EndOfFile.QuadPart==after.EndOfFile.QuadPart){
            *length=total;outcome=0;
        }
    }
    CloseHandle(file);return outcome;
}

/* Private host helper: export identity of the already-pinned directory handle.
 * 24 bytes are volume serial then complete 128-bit file id. No paths accepted.
 */
API uint32_t dotty_os_base_identity(uint64_t base,uint8_t *out,size_t cap){
    HANDLE h=(HANDLE)(uintptr_t)base;
    FILE_ID_INFO info;
    if(cap!=24||!out||!clean_dir(h)||!GetFileInformationByHandleEx(h,FileIdInfo,&info,sizeof info))return 1;
    for(unsigned i=0;i<8;i++)out[i]=(uint8_t)(info.VolumeSerialNumber>>(8*i));
    for(unsigned i=0;i<16;i++)out[8+i]=info.FileId.Identifier[i];
    return 0;
}

/* Fixed default-workspace child. Parent is the trusted OS Downloads selection,
 * not a renderer-supplied path. Existing exact Dotty child is pinned before
 * approval; missing child is created exclusively after approval. No generic
 * mkdir, OPEN_IF, retry or path-based fallback.
 *
 * Return status: 0 existing child or created; 1 genuinely absent (probe only);
 * 2 consent/invalid input; 3 parent identity/path mismatch; 4 unsafe child,
 * collision, access error or unexpected filesystem outcome. Out always zero
 * on non-success. Caller owns/ closes returned handles.
 */
static int default_parent(HANDLE root,const WCHAR *path,size_t n,const uint8_t *id,size_t idlen){
    uint8_t actual[24];
    if(!id||idlen!=24||!path_ok(path,n)||n+6>MAX_BASE||!exact_path(root,path,n))return 0;
    if(dotty_os_base_identity((uint64_t)(uintptr_t)root,actual,24))return 0;
    for(unsigned i=0;i<24;i++)if(actual[i]!=id[i])return 0;
    return 1;
}
static uint32_t default_child(uint64_t parent,const uint16_t *parent_path,size_t plen,
    const uint8_t *identity,size_t idlen,uint64_t *out,int create){
    if(!out)return 2;
    *out=0;
    HANDLE root=(HANDLE)(uintptr_t)parent;
    const WCHAR *pp=(const WCHAR*)parent_path;
    if(!default_parent(root,pp,plen,identity,idlen))return 3;
    WCHAR full[MAX_BASE+1];
    for(size_t i=0;i<plen;i++)full[i]=pp[i];
    const WCHAR *suffix=L"\\Dotty";
    for(size_t i=0;i<6;i++)full[plen+i]=suffix[i];
    full[plen+6]=0;
    UNICODE_STRING us;
    us.Buffer=(PWSTR)L"Dotty";us.Length=10;us.MaximumLength=10;
    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa,&us,OBJ_CASE_INSENSITIVE|OBJ_DONT_REPARSE,root,NULL);
    IO_STATUS_BLOCK iosb;
    HANDLE h=NULL;
    NTSTATUS st=NtCreateFile(&h,FILE_LIST_DIRECTORY|FILE_ADD_SUBDIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,&oa,&iosb,
        NULL,FILE_ATTRIBUTE_NORMAL,FILE_SHARE_READ|FILE_SHARE_WRITE,create?FILE_CREATE:FILE_OPEN,
        FILE_DIRECTORY_FILE|FILE_SYNCHRONOUS_IO_NONALERT|FILE_OPEN_REPARSE_POINT,NULL,0);
    // Only the precise NT STATUS_OBJECT_NAME_NOT_FOUND may mean absence.
    // Wrong type, reparse, ACL, sharing or path errors are NOT absence.
    if(st<0||!valid_handle(h))return !create&&(uint32_t)st==0xc0000034u?1:4;
    if(!clean_dir(h)||!exact_path(h,full,plen+6)||
       !default_parent(root,pp,plen,identity,idlen)){
        CloseHandle(h);return 4;
    }
    *out=(uint64_t)(uintptr_t)h;return 0;
}
API uint32_t dotty_os_default_probe(uint64_t parent,const uint16_t *path,size_t plen,
    const uint8_t *identity,size_t idlen,uint64_t *out){
    return default_child(parent,path,plen,identity,idlen,out,0);
}
API uint32_t dotty_os_default_create(uint64_t parent,const uint16_t *path,size_t plen,
    const uint8_t *identity,size_t idlen,uint64_t *out,uint32_t consent){
    if(!out)return 2;*out=0;
    if(consent!=1)return 2;
    return default_child(parent,path,plen,identity,idlen,out,1);
}

/* Read-only project capability. Not the output base (which requests mkdir
 * permission). Only trusted host-selected canonical root and file permitted.
 * Relative components slash-separated; no dot paths, node_modules, ADS or
 * non-source extensions. Hold every ancestor until complete, bounded read.
 */
API uint64_t dotty_os_project_open(const uint16_t *path,size_t n){
    const WCHAR *s=(const WCHAR*)path;
    if(!path_ok(s,n))return 0;
    WCHAR base[MAX_BASE+1];
    for(size_t i=0;i<n;++i)base[i]=s[i];
    base[n]=0;
    HANDLE h=CreateFileW(base,FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(!clean_dir(h)||!exact_path(h,s,n)){if(valid_handle(h))CloseHandle(h);return 0;}
    return (uint64_t)(uintptr_t)h;
}
static WCHAR fold_ascii(WCHAR c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static int same_fold(const WCHAR *s,size_t n,const WCHAR *lit){
    if(n!=units(lit))return 0;
    for(size_t i=0;i<n;i++)if(fold_ascii(s[i])!=fold_ascii(lit[i]))return 0;
    return 1;
}
static int component_ok(const WCHAR *s,size_t n,int leaf){
    if(!n||n>128||s[0]==L'.'||s[n-1]==L'.'||s[n-1]==L' '||same_fold(s,n,L"node_modules"))return 0;
    size_t dot=n;
    for(size_t i=0;i<n;i++){
        WCHAR c=s[i];
        if(invalid_unit(c)||c==L'\\')return 0;
        if(c==L'.')dot=i;
        if(c>=0xd800&&c<=0xdbff){if(i+1>=n||s[i+1]<0xdc00||s[i+1]>0xdfff)return 0;i++;}
        else if(c>=0xdc00&&c<=0xdfff)return 0;
    }
    if(!leaf)return 1;
    if(dot==0||dot==n)return 0;
    const WCHAR *ext=s+dot+1;size_t len=n-dot-1;
    return same_fold(ext,len,L"js")||same_fold(ext,len,L"cjs")||same_fold(ext,len,L"mjs")||same_fold(ext,len,L"ts")||same_fold(ext,len,L"json");
}
static int utf8_source(const uint8_t *s,size_t n){
    for(size_t i=0;i<n;){
        uint8_t a=s[i++];if(!a)return 0;
        if(a<0x80)continue;
        unsigned rest;uint8_t lo=0x80,hi=0xbf;
        if(a>=0xc2&&a<=0xdf)rest=1;
        else if(a>=0xe0&&a<=0xef){rest=2;if(a==0xe0)lo=0xa0;if(a==0xed)hi=0x9f;}
        else if(a>=0xf0&&a<=0xf4){rest=3;if(a==0xf0)lo=0x90;if(a==0xf4)hi=0x8f;}
        else return 0;
        if(n-i<rest||s[i]<lo||s[i]>hi)return 0;
        for(unsigned j=0;j<rest;j++)if((s[i++]&0xc0)!=0x80)return 0;
    }
    return 1;
}
static void serialize_id(const FILE_ID_INFO *i,uint8_t *out){
    for(unsigned n=0;n<8;n++)out[n]=(uint8_t)(i->VolumeSerialNumber>>(8*n));
    for(unsigned n=0;n<16;n++)out[8+n]=i->FileId.Identifier[n];
}
API uint32_t dotty_os_project_read(uint64_t base,const uint16_t *root_path,size_t rlen,
    const uint8_t *root_id,size_t ilen,const uint16_t *relative,size_t n,
    uint8_t *out,size_t cap,uint32_t *length,uint8_t *file_id,size_t fidlen){
    if(!length)return 2;*length=0;
    if(!file_id||fidlen!=24)return 2;for(unsigned i=0;i<24;i++)file_id[i]=0;
    if(!out||cap>MAX_READ||!relative||!n||rlen>MAX_BASE||n>MAX_BASE||rlen+1+n>MAX_BASE)return 2;
    HANDLE root=(HANDLE)(uintptr_t)base;
    uint8_t actual[24];
    if(!path_ok((const WCHAR*)root_path,rlen)||!exact_path(root,(const WCHAR*)root_path,rlen)||!root_id||ilen!=24||
       dotty_os_base_identity(base,actual,24))return 3;
    for(unsigned i=0;i<24;i++)if(actual[i]!=root_id[i])return 3;
    const WCHAR *rel=(const WCHAR*)relative;
    // Validate the entire lexical request before the first relative open.
    size_t begin=0,count=0;
    for(size_t i=0;i<=n;i++)if(i==n||rel[i]==L'/'){
        if(!component_ok(rel+begin,i-begin,i==n)||++count>32)return 2;
        begin=i+1;
    }
    HANDLE parents[32];size_t held=0;HANDLE dir=root,file=INVALID_HANDLE_VALUE;
    WCHAR full[MAX_BASE+1];
    for(size_t i=0;i<rlen;i++)full[i]=root_path[i];
    size_t fulln=rlen;uint32_t status=4;
    begin=0;
    for(size_t i=0;i<=n;i++)if(i==n||rel[i]==L'/'){
        size_t k=i-begin;
        full[fulln++]=L'\\';
        for(size_t j=0;j<k;j++)full[fulln++]=rel[begin+j];
        full[fulln]=0;
        if(i==n){
            file=rel_open(dir,rel+begin,k,FILE_READ_DATA|FILE_READ_ATTRIBUTES|SYNCHRONIZE,
                FILE_SHARE_READ,FILE_OPEN,FILE_NON_DIRECTORY_FILE);
            if(!valid_handle(file)||!exact_path(file,full,fulln))goto finish;
        }else{
            HANDLE h=rel_open(dir,rel+begin,k,FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,FILE_OPEN,FILE_DIRECTORY_FILE);
            if(!clean_dir(h)||!exact_path(h,full,fulln)){if(valid_handle(h))CloseHandle(h);goto finish;}
            parents[held++]=h;dir=h;
        }
        begin=i+1;
    }
    FILE_STANDARD_INFO before,after;FILE_ID_INFO first,last;
    status=6;
    if(file_meta(file,&before,&first)&&before.EndOfFile.QuadPart>=0&&before.EndOfFile.QuadPart<=(LONGLONG)cap){
        DWORD total=(DWORD)before.EndOfFile.QuadPart,at=0;
        while(at<total){DWORD got=0;if(!ReadFile(file,out+at,total-at,&got,NULL)||!got)break;at+=got;}
        if(at==total&&file_meta(file,&after,&last)&&same_id(&first,&last)&&before.EndOfFile.QuadPart==after.EndOfFile.QuadPart&&
            exact_path(file,full,fulln)&&exact_path(root,(const WCHAR*)root_path,rlen)&&clean_dir(root)){
            for(size_t j=0;j<held;j++)if(!clean_dir(parents[j]))goto finish;
            if(!utf8_source(out,total)){status=7;goto finish;}
            *length=total;serialize_id(&last,file_id);status=0;
        }
    }
finish:
    if(valid_handle(file))CloseHandle(file);
    while(held)CloseHandle(parents[--held]);
    if(status){for(size_t i=0;i<cap;i++)out[i]=0;}
    return status;
}

/* Bound output/workflow ticket. The exact existing child is pinned at
 * preview; if absent, exclusively create after approval. No OPEN_IF fallback.
 * Root and child ID/path checked at start and immediate rename boundary.
 * Only private trusted host may call this; raw handles not an IPC.
 */
static int dir_bound(uint64_t handle,const WCHAR *path,size_t n,const uint8_t *id,size_t len){
    uint8_t actual[24];
    if(!id||len!=24||!path_ok(path,n)||!exact_path((HANDLE)(uintptr_t)handle,path,n)||
       dotty_os_base_identity(handle,actual,24))return 0;
    for(unsigned i=0;i<24;i++)if(actual[i]!=id[i])return 0;
    return 1;
}
static size_t output_child_path(const WCHAR *root,size_t rlen,uint32_t kind,WCHAR *full){
    if(kind>1||!path_ok(root,rlen))return 0;
    const WCHAR *name=kind?L"workflows":L"outputs";
    size_t len=units(name);
    if(rlen+1+len>MAX_BASE)return 0;
    for(size_t i=0;i<rlen;i++)full[i]=root[i];
    full[rlen]=L'\\';
    for(size_t i=0;i<len;i++)full[rlen+1+i]=name[i];
    full[rlen+1+len]=0;
    return rlen+1+len;
}
static uint32_t output_child(uint64_t base,const uint16_t *path,size_t plen,const uint8_t *id,size_t idlen,
    uint32_t kind,uint64_t *out,int create){
    if(!out)return 2;*out=0;
    WCHAR full[MAX_BASE+1];size_t fn=output_child_path((const WCHAR*)path,plen,kind,full);
    if(!fn)return 2;
    if(!dir_bound(base,(const WCHAR*)path,plen,id,idlen))return 3;
    HANDLE root=(HANDLE)(uintptr_t)base;
    const WCHAR *leaf=kind?L"workflows":L"outputs";
    UNICODE_STRING us;
    us.Buffer=(PWSTR)leaf;us.Length=(USHORT)(2*units(leaf));us.MaximumLength=us.Length;
    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa,&us,OBJ_CASE_INSENSITIVE|OBJ_DONT_REPARSE,root,NULL);
    IO_STATUS_BLOCK iosb;
    HANDLE h=NULL;
    NTSTATUS st=NtCreateFile(&h,FILE_LIST_DIRECTORY|FILE_ADD_FILE|FILE_READ_ATTRIBUTES|SYNCHRONIZE,&oa,&iosb,
        NULL,FILE_ATTRIBUTE_NORMAL,FILE_SHARE_READ|FILE_SHARE_WRITE,create?FILE_CREATE:FILE_OPEN,
        FILE_DIRECTORY_FILE|FILE_SYNCHRONOUS_IO_NONALERT|FILE_OPEN_REPARSE_POINT,NULL,0);
    if(st<0||!valid_handle(h))return !create&&(uint32_t)st==0xc0000034u?1:4;
    if(!clean_dir(h)||!exact_path(h,full,fn)||!dir_bound(base,(const WCHAR*)path,plen,id,idlen)){
        CloseHandle(h);return 4;
    }
    *out=(uint64_t)(uintptr_t)h;return 0;
}
API uint32_t dotty_os_output_probe(uint64_t base,const uint16_t *path,size_t plen,
    const uint8_t *id,size_t idlen,uint32_t kind,uint64_t *out){
    return output_child(base,path,plen,id,idlen,kind,out,0);
}
API uint32_t dotty_os_output_create(uint64_t base,const uint16_t *path,size_t plen,
    const uint8_t *id,size_t idlen,uint32_t kind,uint64_t *out,uint32_t consent){
    if(!out)return 2;*out=0;
    if(consent!=1)return 2;
    return output_child(base,path,plen,id,idlen,kind,out,1);
}
typedef struct {
    uint64_t base,child;
    const WCHAR *base_path,*child_path;
    size_t base_len,child_len;
    const uint8_t *base_id,*child_id;
} BoundOutput;
static int check_bound_output(void *raw){
    BoundOutput *c=(BoundOutput*)raw;
    return dir_bound(c->base,c->base_path,c->base_len,c->base_id,24)&&
           dir_bound(c->child,c->child_path,c->child_len,c->child_id,24);
}
API uint32_t dotty_os_publish_bound(uint64_t base,const uint16_t *path,size_t plen,const uint8_t *id,size_t idlen,
    uint64_t child,const uint8_t *child_id,size_t childlen,uint32_t kind,
    const uint16_t *filename,size_t n,const uint8_t *bytes,size_t size,uint32_t consent){
    if(consent!=1)return 1;
    const WCHAR *name=(const WCHAR*)filename;
    if(idlen!=24||childlen!=24||!output_name_ok(name,n,kind)||!bytes||!size||size>MAX_FILE)return 2;
    WCHAR full[MAX_BASE+1];size_t fn=output_child_path((const WCHAR*)path,plen,kind,full);
    if(!fn)return 2;
    BoundOutput context={base,child,(const WCHAR*)path,full,plen,fn,id,child_id};
    if(!check_bound_output(&context))return 3;
    return publish_pinned((HANDLE)(uintptr_t)base,(HANDLE)(uintptr_t)child,name,n,bytes,size,check_bound_output,&context);
}
