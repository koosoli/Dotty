from pathlib import Path
import sys
p=Path(__file__).parent
old=(Path(sys.argv[1]) if len(sys.argv)>1 else p.parents[1]/'native/sapi-bounded/prototype/sapi_render.c')
s=old.read_text(encoding='utf-8-sig');s=s.replace('// DSR1 memory-only worker. Fixed PCM 22050/mono/16 profile is explicit:', '// DSR2 paged memory-only worker, bounded pipe output after successful close. Fixed PCM 22050/mono/16 profile is explicit:').replace('#define MAX_PCM (2u*1024u*1024u)','#define MAX_PCM 52920000u\n#define PACKET 65536u\n#define MAX_OWNER 9007199254740991ULL').replace('#define MAX_TEXT 512u','#define MAX_TEXT 12000u').replace('#define HEADER 24u','#define HEADER 32u').replace('ULONG cap, used, pos;','ULONG cap, used, pos, committed, page;')
s=s.replace('if(!refs){SecureZeroMemory(b->data,b->cap);HeapFree(GetProcessHeap(),0,b->data);DeleteCriticalSection(&b->mutex);HeapFree(GetProcessHeap(),0,b);}','if(!refs){if(b->committed)SecureZeroMemory(b->data,b->committed);VirtualFree(b->data,0,MEM_RELEASE);DeleteCriticalSection(&b->mutex);HeapFree(GetProcessHeap(),0,b);}')
pos=s.index('static HRESULT STDMETHODCALLTYPE write_buf');s=s[:pos]+'''/* Must hold mutex. Reserve full bounded address span, commit only pages actually
 * written/resized. No physical output or file mapping. OS may page memory. */
static BOOL commit_to(Bounded*b,ULONG required){
 if(required>b->cap||!b->page)return FALSE;if(required<=b->committed)return TRUE;
 ULONG rounded=((required+b->page-1)/b->page)*b->page;
 if(rounded<=b->committed)return FALSE;
 if(!VirtualAlloc(b->data+b->committed,rounded-b->committed,MEM_COMMIT,PAGE_READWRITE))return FALSE;
 b->committed=rounded;return TRUE;
}
''' +s[pos:]
s=s.replace('if(b->sealed||b->failed||n>b->cap-b->pos){','if(b->sealed||b->failed||n>b->cap-b->pos||!commit_to(b,b->pos+n)){').replace('if(size>b->used)memset(b->data+b->used,0,size-b->used);','if(size>b->used&&!commit_to(b,size)){b->failed=TRUE;LeaveCriticalSection(&b->mutex);return STG_E_MEDIUMFULL;}\n    if(size>b->used)memset(b->data+b->used,0,size-b->used);')
s=s.replace('b->data=(BYTE*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,cap);\n    if(!b->data){HeapFree(GetProcessHeap(),0,b);return 0;}','SYSTEM_INFO si;GetSystemInfo(&si);b->page=si.dwPageSize;if(!b->page||b->page>65536){HeapFree(GetProcessHeap(),0,b);return 0;}\n    b->data=(BYTE*)VirtualAlloc(0,cap,MEM_RESERVE,PAGE_READWRITE);\n    if(!b->data){HeapFree(GetProcessHeap(),0,b);return 0;}')
s=s.replace('int dotty_sapi_render(const BYTE*request,size_t len,BYTE*out,size_t capacity){\n    if(!request||!out||len<HEADER||len>HEADER+2*(MAX_LABEL+MAX_LOCALE+MAX_TEXT)||capacity<46||capacity>MAX_PCM+46)return -1;\n    if(memcmp(request,"DSR1",4))return -1;','''static ULONGLONG get64(const BYTE*p){return (ULONGLONG)get32(p)|((ULONGLONG)get32(p+4)<<32);}
static void put64(BYTE*p,ULONGLONG v){put32(p,(unsigned)v);put32(p+4,(unsigned)(v>>32));}
static BOOL send_exact(HANDLE h,const BYTE*p,unsigned n){while(n){DWORD wrote=0;if(!WriteFile(h,p,n,&wrote,0)||!wrote||wrote>n)return FALSE;p+=wrote;n-=wrote;}return TRUE;}
static BOOL output_pcm(HANDLE out,ULONGLONG owner,const BYTE*data,unsigned n){
 BYTE h[32]={0};memcpy(h,"DSW2",4);put64(h+8,owner);put32(h+16,n);put32(h+20,22050);put16(h+24,1);put16(h+26,16);
 if(!send_exact(out,h,sizeof(h)))return FALSE;
 for(unsigned at=0;at<n;){unsigned count=n-at;if(count>PACKET)count=PACKET;BYTE p[20]={0};memcpy(p,"PCM2",4);put32(p+4,at);put32(p+8,count);put64(p+12,owner);
  if(!send_exact(out,p,sizeof(p))||!send_exact(out,data+at,count))return FALSE;at+=count;}
 BYTE end[20]={0};memcpy(end,"END2",4);put32(end+4,n);put64(end+12,owner);return send_exact(out,end,sizeof(end));
}
int dotty_sapi_render_stream(const BYTE*request,size_t len){
    HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);if(!out||out==INVALID_HANDLE_VALUE||GetFileType(out)!=FILE_TYPE_PIPE)return -1;
    if(!request||len<HEADER||len>HEADER+2*(MAX_LABEL+MAX_LOCALE+MAX_TEXT))return -1;
    if(memcmp(request,"DSR2",4))return -1;''')
s=s.replace('long rate=r<=32767?(long)r:(long)r-65536;','ULONGLONG owner=get64(request+24);\n    long rate=r<=32767?(long)r:(long)r-65536;').replace('get32(request+20)||max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1)||max_pcm>capacity-46','get32(request+20)||!owner||owner>MAX_OWNER||max_pcm<2||max_pcm>MAX_PCM||(max_pcm&1)')
a=s.index('        unsigned n=memory->used;');b=s.index('\n    }',a);s=s[:a]+'''        unsigned n=memory->used;
        // Synthesis and stream close completed successfully. Only now emit
        // bounded frames. Blocking pipe backpressure is owned by parent job;
        // it must cancel/reap exact worker on timeout or sink failure.
        answer=output_pcm(out,owner,memory->data,n)?0:-1;''' +s[b:]
assert 'dotty_sapi_render_stream' in s and 'max_pcm>capacity' not in s and 'HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,cap)' not in s
(p/'sapi_render_stream.c').write_text(s,encoding='utf-8',newline='\n')
