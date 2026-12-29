#include <string.h>
#include "recognizer_adapter.h"
#include "transcript_policy.h"
/* Entire fake event adapter has no Windows, SAPI, device or process APIs.
 * Input only fixed synthetic UTF16 supplied by test host. */
typedef struct Fake {
 uint64_t owner; unsigned prepared,started,delivered,quarantine,close_fault;
 unsigned prepare_calls,start_calls,close_calls;
 int pending;size_t rawlen;uint16_t raw[DOTTY_REC_MAX_RAW];
} Fake;
static Fake f;
uint64_t dotty_rec_owned(void){return f.owner;}
static int match(uint64_t owner){return owner&&owner==f.owner;}
static int equal_ascii(const uint16_t*p,size_t n,const char*s){if(!p||strlen(s)!=n)return 0;for(size_t i=0;i<n;i++)if(p[i]!=(unsigned char)s[i])return 0;return 1;}
int dotty_rec_prepare(uint64_t owner,unsigned proof,unsigned vetted,const uint16_t*id,size_t idn,const uint16_t*locale,size_t locn){
 if(!owner||f.owner||proof!=1||vetted!=1||
    !((equal_ascii(id,idn,"fixture-de")&&equal_ascii(locale,locn,"de-DE"))||
      (equal_ascii(id,idn,"fixture-en")&&equal_ascii(locale,locn,"en-US"))))return DOTTY_REC_ERROR;
 f.owner=owner;f.prepared=1;f.started=f.delivered=f.quarantine=0;f.prepare_calls++;return DOTTY_REC_ARMED;
}
int dotty_rec_start(uint64_t owner,unsigned proof,unsigned os,unsigned remaining){
 if(!match(owner)||!f.prepared||f.started||f.quarantine||proof!=1||os!=1||!remaining||remaining>18000)return DOTTY_REC_ERROR;
 f.started=1;f.start_calls++;return DOTTY_REC_LISTENING;
}
int dotty_fake_emit(uint64_t owner,int kind,const uint16_t*raw,size_t n){
 // kind 1 final result, negative synthetic silence/timeout/error.
 if(!match(owner)||!f.started||f.delivered||f.quarantine||f.pending||!(kind==1||kind==DOTTY_REC_SILENCE||kind==DOTTY_REC_TIMEOUT||kind==DOTTY_REC_ERROR))return -1;
 if(kind==1){if(n>DOTTY_REC_MAX_RAW||(!raw&&n))return -1;if(n)memcpy(f.raw,raw,n*2);f.rawlen=n;}
 f.pending=kind;return 0;
}
int dotty_rec_poll(uint64_t owner,uint16_t*out,size_t cap){
 if(!match(owner)||!f.started||f.quarantine||!out||cap!=DOTTY_REC_MAX_TEXT)return DOTTY_REC_ERROR;
 if(f.delivered||!f.pending)return DOTTY_REC_PENDING;
 int status=f.pending;f.pending=0;f.delivered=1;
 if(status==1){size_t begin=0,n=dotty_transcript_range(f.raw,f.rawlen,&begin);if(n){memcpy(out,f.raw+begin,n*2);status=(int)n;}else status=DOTTY_REC_SILENCE;}
 memset(f.raw,0,sizeof(f.raw));f.rawlen=0;return status;
}
int dotty_rec_close(uint64_t owner){
 if(!match(owner))return DOTTY_REC_ERROR;
 f.close_calls++;memset(f.raw,0,sizeof(f.raw));f.rawlen=0;f.pending=0;
 if(f.close_fault){f.quarantine=1;return DOTTY_REC_QUARANTINE;}
 f.owner=0;f.prepared=f.started=f.delivered=f.quarantine=0;return DOTTY_REC_CLOSED;
}
int dotty_fake_fault(unsigned fault){if(fault>1)return -1;f.close_fault=fault;return 0;}
unsigned dotty_fake_stat(unsigned key){switch(key){case 0:return f.prepare_calls;case 1:return f.start_calls;case 2:return f.close_calls;default:return 0;}}
int dotty_fake_clear(void){if(f.owner)return -1;memset(&f,0,sizeof(f));return 0;}
