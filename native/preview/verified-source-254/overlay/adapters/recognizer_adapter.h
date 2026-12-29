#ifndef DOTTY_RECOGNIZER_ADAPTER_H
#define DOTTY_RECOGNIZER_ADAPTER_H
#include <stddef.h>
#include <stdint.h>
/* Trusted single owner thread. Gate ARM/START proofs are local host markers,
 * never supplied by a page or remote request. Explicit OS-granted proof. */
#define DOTTY_REC_ERROR (-1)
#define DOTTY_REC_QUARANTINE (-2)
#define DOTTY_REC_SILENCE (-3)
#define DOTTY_REC_TIMEOUT (-4)
#define DOTTY_REC_PENDING 0
#define DOTTY_REC_ARMED 1
#define DOTTY_REC_LISTENING 2
#define DOTTY_REC_CLOSED 3
#define DOTTY_REC_MAX_TEXT 8000u
#ifdef __cplusplus
extern "C" {
#endif
int dotty_rec_prepare(uint64_t owner,unsigned arm_proof,unsigned vetted_local,
                     const uint16_t *token_id,size_t token_units,const uint16_t *locale,size_t locale_units);
int dotty_rec_start(uint64_t owner,unsigned start_proof,unsigned os_granted,unsigned remaining_ms);
int dotty_rec_poll(uint64_t owner,uint16_t *out,size_t cap_units); /* positive result length once */
int dotty_rec_close(uint64_t owner);
uint64_t dotty_rec_owned(void);
#ifdef __cplusplus
}
#endif
#endif
