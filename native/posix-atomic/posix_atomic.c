/* Experimental POSIX atomic no-overwrite publication, not integrated.
 * Host owns opaque handles, exact root identity and one-shot native consent.
 * No arbitrary paths from renderer/model/MCP. Linux requires O_TMPFILE;
 * macOS intentionally refuses publication until an equivalent fd-bound
 * primitive is proven. Compile/test on actual OS before any deployment.
 */
#define _GNU_SOURCE 1
#define _DARWIN_C_SOURCE 1
#define _POSIX_C_SOURCE 200809L
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#if defined(__linux__)
#include <sys/vfs.h>
#include <linux/magic.h>
#endif

#define MAX_PATH 4096u
#define MAX_FILE (16u*1024u*1024u)
#define MAX_COMPONENT 255u
#define MAX_DEPTH 32u
#define ID_LEN 16u

/* 0 success, 1 consent denied, 2 invalid request, 3 root identity/path refused,
 * 4 output child refused, 5 staging/write/sync failure, 6 identity mismatch,
 * 7 nonreplacement publication refused (incl existing name), 8 committed but
 * post-publication path/identity not proven, 9 committed data but directory
 * fsync failed, 10 unsupported strong publication (no fallback unsafe writes).
 * After 8/9 caller must NOT automatically retry; report committed/uncertain.
 */
static int same_id(const struct stat *a,const struct stat *b){
    return a->st_dev==b->st_dev&&a->st_ino==b->st_ino;
}
static void encode_id(const struct stat *st,uint8_t out[ID_LEN]){
    uint64_t dev=(uint64_t)st->st_dev,ino=(uint64_t)st->st_ino;
    for(unsigned i=0;i<8;i++){out[i]=(uint8_t)(dev>>(8*i));out[8+i]=(uint8_t)(ino>>(8*i));}
}
static int id_equal(const struct stat *st,const uint8_t *id,size_t n){
    uint8_t actual[ID_LEN];
    if(!id||n!=ID_LEN)return 0;
    encode_id(st,actual);return memcmp(actual,id,ID_LEN)==0;
}
static int clean_dir(int fd,struct stat *st){
    return fd>=0&&fstat(fd,st)==0&&S_ISDIR(st->st_mode);
}
static int private_dir(int fd,struct stat *st){
    return clean_dir(fd,st)&&st->st_uid==geteuid()&&!(st->st_mode&0022);
}
static int utf8_safe(const uint8_t *s,size_t n){
    for(size_t i=0;i<n;){
        unsigned c=s[i++],v,rest;
        if(c<0x80){if(c<32||c==127||c=='\\'||c==':')return 0;continue;}
        if(c>=0xc2&&c<=0xdf){v=c&31;rest=1;}
        else if(c>=0xe0&&c<=0xef){v=c&15;rest=2;}
        else if(c>=0xf0&&c<=0xf4){v=c&7;rest=3;}
        else return 0;
        if(n-i<rest)return 0;
        unsigned r=rest;
        while(r--){unsigned b=s[i++];if((b&0xc0)!=0x80)return 0;v=(v<<6)|(b&63);}
        if((rest==1&&v<0x80)||(rest==2&&v<0x800)||(rest==3&&v<0x10000)||
           v>0x10ffff||(v>=0xd800&&v<=0xdfff)||(v>=0x202a&&v<=0x202e)||
           (v>=0x2066&&v<=0x2069))return 0;
    }
    return 1;
}
static int path_ok(const char *p,size_t n){
    if(!p||n<2||n>MAX_PATH||p[0]!='/'||!utf8_safe((const uint8_t*)p,n))return 0;
    size_t at=1,count=0;
    for(size_t i=1;i<=n;i++)if(i==n||p[i]=='/'){
        size_t k=i-at;
        if(!k||k>MAX_COMPONENT||++count>MAX_DEPTH||
           (k==1&&p[at]=='.')||(k==2&&p[at]=='.'&&p[at+1]=='.')||
           p[i-1]==' '||p[i-1]=='.')return 0;
        at=i+1;
    }
    return 1;
}
/* Require exact bytes in a fresh directory enumeration (case-folded FS
 * aliases are not canonical). No recursive or wildcard lookup. */
static int exact_entry(int dir,const char *name){
    int copy=openat(dir,".",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(copy<0)return 0;
    DIR *d=fdopendir(copy);
    if(!d){close(copy);return 0;}
    struct dirent *entry;int found=0;
    while((entry=readdir(d))!=NULL)if(strcmp(entry->d_name,name)==0){found=1;break;}
    closedir(d);return found;
}
static int exact_dir_entry(int parent,const char *name,int fd){
    struct stat expected,entry;
    return clean_dir(fd,&expected)&&exact_entry(parent,name)&&
           fstatat(parent,name,&entry,AT_SYMLINK_NOFOLLOW)==0&&S_ISDIR(entry.st_mode)&&same_id(&expected,&entry);
}
/* Walk only canonical absolute components from filesystem root. No symlink
 * following or shell. On POSIX a directory may move even with open fd; later
 * checks prove names again, while actual operations stay fd-relative. */
static int root_open(const char *path,size_t n){
    if(!path_ok(path,n))return -1;
    int dir=open("/",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(dir<0)return -1;
    size_t at=1;
    for(size_t i=1;i<=n;i++)if(i==n||path[i]=='/'){
        char name[MAX_COMPONENT+1];size_t k=i-at;
        memcpy(name,path+at,k);name[k]=0;
        int next=openat(dir,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
        if(next<0||!exact_dir_entry(dir,name,next)){if(next>=0)close(next);close(dir);return -1;}
        close(dir);dir=next;at=i+1;
    }
    struct stat st;
    if(!private_dir(dir,&st)){close(dir);return -1;}
    return dir;
}
uint64_t dotty_posix_open_base(const char *path,size_t n){
    int fd=root_open(path,n);return fd<0?0:(uint64_t)(unsigned)fd+1;
}
static int decode_fd(uint64_t handle){
    return handle==0||handle>0x7fffffffu? -1:(int)(handle-1);
}
void dotty_posix_close_base(uint64_t handle){int fd=decode_fd(handle);if(fd>=0)close(fd);}
uint32_t dotty_posix_base_identity(uint64_t handle,uint8_t *out,size_t cap){
    struct stat st;
    if(!out||cap!=ID_LEN||!private_dir(decode_fd(handle),&st))return 1;
    encode_id(&st,out);return 0;
}
static int root_matches(int root,const char *path,size_t n,const uint8_t *id,size_t idlen){
    struct stat held,actual;
    if(!private_dir(root,&held)||!id_equal(&held,id,idlen))return 0;
    int other=root_open(path,n);
    if(other<0)return 0;
    int ok=private_dir(other,&actual)&&same_id(&held,&actual);
    close(other);return ok;
}
static int hex_ascii(char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}
static int name_ok(const char *name,size_t n,uint32_t kind){
    if(!name||n<29||n>30||memcmp(name,"Dotty-",6))return 0;
    for(size_t i=6;i<16;i++){
        if(i==10||i==13){if(name[i]!='-')return 0;}
        else if(name[i]<'0'||name[i]>'9')return 0;
    }
    if(name[16]!='-'||name[25]!='.')return 0;
    for(size_t i=17;i<25;i++)if(!hex_ascii(name[i]))return 0;
    const char *ext=name+26;size_t len=n-26;
    if(kind==1)return len==4&&memcmp(ext,"json",4)==0;
    if(kind!=0)return 0;
    if(len==3)return !memcmp(ext,"pdf",3)||!memcmp(ext,"txt",3)||!memcmp(ext,"csv",3)||!memcmp(ext,"png",3)||!memcmp(ext,"jpg",3);
    return len==4&&(!memcmp(ext,"xlsx",4)||!memcmp(ext,"pptx",4));
}
#if defined(__linux__) && defined(O_TMPFILE) && defined(AT_EMPTY_PATH)
static int staged(int fd,struct stat *st){
    return fstat(fd,st)==0&&S_ISREG(st->st_mode)&&st->st_nlink==0&&
           st->st_uid==geteuid()&&!(st->st_mode&0077);
}
/* Linux linkat(AT_EMPTY_PATH) can require CAP_DAC_READ_SEARCH; only fallback is
 * Linux's fd magic link in verified procfs. Validate that magic link resolves
 * to *our exact unnamed open inode* before linking; never use a named temp.
 * No shell, external command, source pathname or replacement. */
static int publish_fd(int file,int dir,const char *name,const struct stat *expected){
    if(linkat(file,"",dir,name,AT_EMPTY_PATH)==0)return 0;
    int err=errno;
    if(err==EEXIST)return 7;
    if(err!=ENOENT&&err!=EPERM&&err!=EACCES&&err!=EINVAL&&err!=ENOSYS&&err!=EOPNOTSUPP)return 7;
    int proc=open("/proc/self/fd",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    if(proc<0)return 10;
    struct statfs fs;struct stat linked;
    char fd_name[24];int n=snprintf(fd_name,sizeof fd_name,"%d",file);
    if(n<=0||(size_t)n>=sizeof fd_name||fstatfs(proc,&fs)!=0||fs.f_type!=PROC_SUPER_MAGIC||
       fstatat(proc,fd_name,&linked,0)!=0||!same_id(expected,&linked)){
        close(proc);return 10;
    }
    int result=linkat(proc,fd_name,dir,name,AT_SYMLINK_FOLLOW);
    err=errno;close(proc);
    if(result==0)return 0;
    if(err==EEXIST)return 7;
    return err==ENOSYS||err==EOPNOTSUPP||err==EPERM||err==EACCES||err==ENOENT||err==EINVAL?10:7;
}
#endif

uint32_t dotty_posix_publish(uint64_t handle,const char *path,size_t plen,
    const uint8_t *id,size_t idlen,uint32_t kind,const char *filename,size_t n,
    const uint8_t *bytes,size_t size,uint32_t consent){
    if(consent!=1)return 1;
    if(!name_ok(filename,n,kind)||!bytes||!size||size>MAX_FILE)return 2;
    int root=decode_fd(handle);
    if(!root_matches(root,path,plen,id,idlen))return 3;
#if defined(__linux__) && defined(O_TMPFILE) && defined(AT_EMPTY_PATH)
    const char *child=kind==1?"workflows":"outputs";
    if(mkdirat(root,child,0700)!=0&&errno!=EEXIST)return 4;
    int dir=openat(root,child,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
    struct stat ds;
    if(!private_dir(dir,&ds)||!exact_dir_entry(root,child,dir)){if(dir>=0)close(dir);return 4;}
    // Synchronize child entry before attempting final publication.
    if(fsync(root)!=0){close(dir);return 5;}
    int file=openat(dir,".",O_WRONLY|O_TMPFILE|O_CLOEXEC,0600);
    if(file<0){int err=errno;close(dir);return err==EOPNOTSUPP||err==EINVAL||err==ENOSYS||err==EISDIR||err==ENOENT?10:5;}
    struct stat first,last;
    uint32_t status=6;
    if(!staged(file,&first)||first.st_size!=0)goto finish;
    status=5;
    size_t offset=0;
    while(offset<size){
        size_t chunk=size-offset>1048576u?1048576u:size-offset;
        ssize_t got=write(file,bytes+offset,chunk);
        if(got<0&&errno==EINTR)continue;
        if(got<=0)goto finish;
        offset+=(size_t)got;
    }
    if(fsync(file)!=0)goto finish;
    status=6;
    if(!staged(file,&last)||!same_id(&first,&last)||last.st_size!=(off_t)size||
       !private_dir(dir,&ds)||!exact_dir_entry(root,child,dir)||!root_matches(root,path,plen,id,idlen))goto finish;
    char name[64];memcpy(name,filename,n);name[n]=0;
    status=(uint32_t)publish_fd(file,dir,name,&last);
    if(status)goto finish;
    // Publication boundary crossed. Never remove by name or retry on error.
    struct stat visible;
    if(fstatat(dir,name,&visible,AT_SYMLINK_NOFOLLOW)!=0||!S_ISREG(visible.st_mode)||
       visible.st_nlink!=1||!same_id(&last,&visible)||
       !exact_entry(dir,name)||!exact_dir_entry(root,child,dir)||!root_matches(root,path,plen,id,idlen))status=8;
    if(fsync(dir)!=0&&status==0)status=9;
finish:
    close(file);close(dir);
    return status;
#else
    /* macOS lacks a verified unnamed-file fd-to-name link primitive in this
     * proof. renameatx_np(RENAME_EXCL) uses a named source, not a held fd.
     * Refuse before creating anything; do not lower the Windows contract. */
    return 10;
#endif
}
