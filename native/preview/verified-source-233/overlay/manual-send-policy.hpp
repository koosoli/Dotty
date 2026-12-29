#pragma once
#include <cstdint>
namespace dotty_manual_send {
// No operation authority: all facts originate in the current native owner,
// exact coordinator stamp and fresh official composer state, not IPC data.
struct ReadFacts{bool exact,pending,localPending,approval,review,attachment;uint32_t operation,generation,activeGeneration;};
inline bool preemptible(ReadFacts f){return f.exact&&f.pending&&!f.localPending&&!f.approval&&!f.review&&!f.attachment&&f.generation&&f.generation==f.activeGeneration&&(f.operation==1||f.operation==2);}
struct SendFacts{bool exact,connected,ready,busy,callInactive,remoteDraft,remoteAttachment,localAttachment,review,transferClear,pendingLocal,approval,active,preemptibleRead;};
inline bool ready(SendFacts f){return f.exact&&f.connected&&f.ready&&!f.busy&&f.callInactive&&!f.remoteDraft&&!f.remoteAttachment&&!f.localAttachment&&!f.review&&f.transferClear&&!f.pendingLocal&&!f.approval&&(!f.active||f.preemptibleRead);}
enum class Outcome:uint8_t{none,sourceMissing,kindMismatch,nativeProof,boundaryDenied,remoteUnready,readCancelDenied,accepted};
}