#include <string.h>
#include "audio_sink.h"
/* Entire fake sink contains no platform includes or device API. Fixed queue
 * counts only; PCM is synthetic and discarded, never played or persisted. */
typedef struct Fake {
 uint64_t owner,submitted,consumed,dropped;
 unsigned pending,opened,starts,stops,resets,max_frames;
 unsigned started,draining,quarantine,fail_stop,fail_reset;
} Fake;
static Fake f;
uint64_t dotty_sink_owned(void){return f.owner;}
static int matching(uint64_t owner){return owner&&owner==f.owner;}
int dotty_sink_open(uint64_t owner,unsigned authorization,unsigned rate,unsigned channels,unsigned bits){
 if(!owner||authorization!=1||f.owner||(rate!=22050&&rate!=24000)||channels!=1||bits!=16)return DOTTY_SINK_ERROR;
 f.owner=owner;f.max_frames=rate==24000?DOTTY_NANO_MAX_FRAMES:DOTTY_MAX_FRAMES;f.submitted=f.consumed=f.dropped=f.pending=0;f.started=f.draining=f.quarantine=0;f.opened++;
 return DOTTY_SINK_OPEN;
}
int dotty_sink_write(uint64_t owner,uint64_t offset_frames,const uint8_t*pcm,size_t nbytes){
 if(!matching(owner)||f.quarantine||f.draining||!pcm||!nbytes||nbytes>(size_t)f.max_frames*2u||(nbytes&1)||offset_frames!=f.submitted||
    f.submitted>f.max_frames||nbytes/2>f.max_frames-f.submitted)return DOTTY_SINK_ERROR;
 unsigned room=16-f.pending,frames=(unsigned)(nbytes/2);if(frames>room)frames=room;
 if(!frames)return 0;
 f.pending+=frames;f.submitted+=frames;
 if(!f.started){f.started=1;f.starts++;}
 return (int)frames;
}
static int close_exact(int terminal){
 if(f.started){
   if(f.fail_stop){f.quarantine=1;return DOTTY_SINK_QUARANTINE;}
   f.started=0;f.stops++;
 }
 if(f.fail_reset){f.quarantine=1;return DOTTY_SINK_QUARANTINE;}
 f.resets++;f.dropped+=f.pending;f.pending=0;f.owner=0;f.draining=f.quarantine=0;
 return terminal;
}
int dotty_sink_end(uint64_t owner){if(!matching(owner)||f.quarantine)return DOTTY_SINK_ERROR;f.draining=1;return DOTTY_SINK_PENDING;}
int dotty_sink_poll(uint64_t owner){
 if(!matching(owner)||!f.draining)return DOTTY_SINK_ERROR;
 if(f.quarantine)return DOTTY_SINK_QUARANTINE;
 if(f.pending)return DOTTY_SINK_PENDING;
 return close_exact(DOTTY_SINK_DRAINED);
}
int dotty_sink_cancel(uint64_t owner){if(!matching(owner))return DOTTY_SINK_ERROR;return close_exact(DOTTY_SINK_CANCELLED);}
unsigned dotty_fake_tick(uint64_t owner,unsigned frames){
 if(!matching(owner)||!f.started||f.quarantine)return 0;
 if(frames>f.pending)frames=f.pending;
 f.pending-=frames;f.consumed+=frames;return frames;
}
int dotty_fake_fault(unsigned stop,unsigned reset){if(stop>1||reset>1)return -1;f.fail_stop=stop;f.fail_reset=reset;return 0;}
uint64_t dotty_fake_stat(unsigned key){
 switch(key){case 0:return f.submitted;case 1:return f.consumed;case 2:return f.dropped;case 3:return f.pending;case 4:return f.opened;case 5:return f.starts;case 6:return f.stops;case 7:return f.resets;default:return 0;}
}
int dotty_fake_clear(void){if(f.owner)return -1;memset(&f,0,sizeof(f));return 0;}
