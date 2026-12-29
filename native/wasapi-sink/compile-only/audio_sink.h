#ifndef DOTTY_AUDIO_SINK_H
#define DOTTY_AUDIO_SINK_H
#include <stddef.h>
#include <stdint.h>
/* Trusted native caller only: authorization==1 is the host gate's proof,
 * not a public security credential. One owner, single host thread. */
#define DOTTY_SINK_ERROR (-1)
#define DOTTY_SINK_QUARANTINE (-2)
#define DOTTY_SINK_PENDING 0
#define DOTTY_SINK_OPEN 1
#define DOTTY_SINK_DRAINED 2
#define DOTTY_SINK_CANCELLED 3
#define DOTTY_MAX_PCM 2097152u
#define DOTTY_MAX_FRAMES (DOTTY_MAX_PCM/2u)
#define DOTTY_NANO_MAX_PCM 2880000u
#define DOTTY_NANO_MAX_FRAMES (DOTTY_NANO_MAX_PCM/2u)
int dotty_sink_open(uint64_t owner,unsigned authorization,unsigned rate,unsigned channels,unsigned bits);
int dotty_sink_write(uint64_t owner,uint64_t offset_frames,const uint8_t *pcm,size_t nbytes);
int dotty_sink_end(uint64_t owner);
int dotty_sink_poll(uint64_t owner);
int dotty_sink_cancel(uint64_t owner);
uint64_t dotty_sink_owned(void);
#endif
