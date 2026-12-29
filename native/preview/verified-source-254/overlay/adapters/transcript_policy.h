#ifndef DOTTY_TRANSCRIPT_POLICY_H
#define DOTTY_TRANSCRIPT_POLICY_H
#include "recognizer_adapter.h"
#define DOTTY_REC_MAX_RAW 8192u
/* ECMAScript trim whitespace (reference dictation .trim). Raw scan is capped
 * before this function. Preserve UTF16 code-unit count, reject malformed
 * surrogate pairs/NUL/control bytes except tab CR LF. No text persistence. */
static inline int dotty_text_space(uint16_t c){
 return (c>=9&&c<=13)||c==32||c==160||c==5760||(c>=8192&&c<=8202)||c==8232||c==8233||c==8239||c==8287||c==12288||c==65279;
}
static inline size_t dotty_transcript_range(const uint16_t *raw,size_t n,size_t *start){
 if(start)*start=0;
 if(!raw||!start||!n||n>DOTTY_REC_MAX_RAW)return 0;
 size_t a=0,b=n;while(a<b&&dotty_text_space(raw[a]))++a;while(b>a&&dotty_text_space(raw[b-1]))--b;
 if(a==b||b-a>DOTTY_REC_MAX_TEXT)return 0;
 for(size_t i=a;i<b;i++){
  uint16_t c=raw[i];
  if(!c||c==0xfffe||c==0xffff||(c<32&&c!=9&&c!=10&&c!=13))return 0;
  if(c>=0xd800&&c<=0xdbff){if(++i>=b||raw[i]<0xdc00||raw[i]>0xdfff)return 0;}
  else if(c>=0xdc00&&c<=0xdfff)return 0;
 }
 *start=a;return b-a;
}
#endif
