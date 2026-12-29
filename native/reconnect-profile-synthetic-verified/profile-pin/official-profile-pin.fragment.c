/* Include after preview-app-root.c in same native static adapter TU.
 * Trusted owner host calls only for actual official named non-private controller.
 * No directory listing, file read/creation, credentials, cookies or profile data.
 * Hold exact directory chain with no share-delete until controller drained. */
#define PROFILE_PIN_MAX 6
#define PROFILE_PIN_MAGIC 0x44505231u
struct profile_pin {uint32_t magic,count;DWORD thread;HANDLE hs[PROFILE_PIN_MAX];size_t lens[PROFILE_PIN_MAX];uint8_t ids[PROFILE_PIN_MAX][24];WCHAR path[MAX_BASE+1];};
static SRWLOCK profile_pin_lock=SRWLOCK_INIT;
static struct profile_pin *profile_pin_active=NULL;
static uint64_t profile_pin_generation=0;
static void profile_pin_free(struct profile_pin *p){if(!p)return;for(uint32_t i=p->count;i>0;--i)if(valid_handle(p->hs[i-1]))CloseHandle(p->hs[i-1]);SecureZeroMemory(p,sizeof *p);HeapFree(GetProcessHeap(),0,p);}
static int profile_pin_validate(struct profile_pin *p){if(!p||p->magic!=PROFILE_PIN_MAGIC||p->thread!=GetCurrentThreadId()||p->count<2||p->count>PROFILE_PIN_MAX)return 0;for(uint32_t i=0;i<p->count;++i)if(!dir_bound((uint64_t)(uintptr_t)p->hs[i],p->path,p->lens[i],p->ids[i],24))return 0;return 1;}
API uint64_t dotty_official_profile_pin(const uint16_t *root,size_t rn,const uint16_t *profile,size_t pn,uint32_t trusted_named_nonprivate,uint8_t *root_id,size_t rid_len,uint8_t *profile_id,size_t pid_len){
 const WCHAR *r=(const WCHAR*)root,*s=(const WCHAR*)profile;
 static const WCHAR suffix[]=L"\\DottyNativePreview\\OfficialWebView2NamedV2";
 size_t sl=units(suffix);
 if(trusted_named_nonprivate!=1||!root_id||!profile_id||rid_len!=24||pid_len!=24||!path_ok(r,rn)||!path_ok(s,pn)||rn<=sl||pn<=rn+1||!equal_units(r+rn-sl,suffix,sl)||!equal_units(s,r,rn)||s[rn]!=L'\\')return 0;
 struct profile_pin *p=(struct profile_pin*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof *p);if(!p)return 0;
 p->magic=PROFILE_PIN_MAGIC;p->thread=GetCurrentThreadId();for(size_t i=0;i<pn;++i)p->path[i]=s[i];p->path[pn]=0;
 // DIRECTORY READ/LIST access bit only so Windows enforces sharing (metadata-only handles do not deny DELETE). No directory enumeration or file read performed.
 WCHAR path[MAX_BASE+1];for(size_t i=0;i<rn;++i)path[i]=r[i];path[rn]=0;
 HANDLE h=CreateFileW(path,FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
 if(!valid_handle(h)){profile_pin_free(p);return 0;}p->hs[0]=h;p->lens[0]=rn;p->count=1;
 if(!clean_dir(h)||!exact_path(h,r,rn)||dotty_os_base_identity((uint64_t)(uintptr_t)h,p->ids[0],24)){profile_pin_free(p);return 0;}
 size_t from=rn+1;
 while(from<pn){size_t to=from;while(to<pn&&s[to]!=L'\\')++to;size_t len=to-from;
  if(p->count>=PROFILE_PIN_MAX||!len||len>128){profile_pin_free(p);return 0;}
  h=rel_open(p->hs[p->count-1],s+from,len,FILE_LIST_DIRECTORY|FILE_READ_ATTRIBUTES|SYNCHRONIZE,FILE_SHARE_READ|FILE_SHARE_WRITE,FILE_OPEN,FILE_DIRECTORY_FILE);
  if(!valid_handle(h)){profile_pin_free(p);return 0;}uint32_t i=p->count++;p->hs[i]=h;p->lens[i]=to;
  if(!clean_dir(h)||!exact_path(h,s,to)||dotty_os_base_identity((uint64_t)(uintptr_t)h,p->ids[i],24)){profile_pin_free(p);return 0;}from=to+1;
 }
 if(!profile_pin_validate(p)){profile_pin_free(p);return 0;}
 AcquireSRWLockExclusive(&profile_pin_lock);
 if(profile_pin_active||profile_pin_generation==UINT64_MAX){ReleaseSRWLockExclusive(&profile_pin_lock);profile_pin_free(p);return 0;}
 uint64_t token=++profile_pin_generation;profile_pin_active=p;
 for(size_t i=0;i<24;++i){root_id[i]=p->ids[0][i];profile_id[i]=p->ids[p->count-1][i];}
 ReleaseSRWLockExclusive(&profile_pin_lock);
 return token;
}
API uint32_t dotty_official_profile_validate(uint64_t handle,const uint8_t *root_id,size_t rn,const uint8_t *profile_id,size_t pn){
 if(!root_id||!profile_id||rn!=24||pn!=24||!handle)return 3;AcquireSRWLockShared(&profile_pin_lock);
 struct profile_pin *p=profile_pin_active;uint32_t result=3;
 if(handle==profile_pin_generation&&profile_pin_validate(p)){result=0;for(size_t i=0;i<24;++i)if(p->ids[0][i]!=root_id[i]||p->ids[p->count-1][i]!=profile_id[i]){result=3;break;}}
 ReleaseSRWLockShared(&profile_pin_lock);return result;
}
API uint32_t dotty_official_profile_close(uint64_t handle){if(!handle)return 3;AcquireSRWLockExclusive(&profile_pin_lock);struct profile_pin *p=profile_pin_active;
 if(handle!=profile_pin_generation||!p||p->magic!=PROFILE_PIN_MAGIC||p->thread!=GetCurrentThreadId()){ReleaseSRWLockExclusive(&profile_pin_lock);return 3;}
 profile_pin_active=NULL;ReleaseSRWLockExclusive(&profile_pin_lock);profile_pin_free(p);return 0;
}