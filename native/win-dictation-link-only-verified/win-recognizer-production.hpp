#pragma once
#include "guarded-recognizer-backend.hpp"
#include "win-mic-os.hpp"
#include <windows.h>
namespace dotty_win_dictation {
// Compile/link-only composition. Constructor does not initialize COM,
// recognizer or input. Caller owns an explicitly approved local recognizer
// proof and exact StartLease; actor prepare/start/cancel is the only use.
class WindowsProductionRecognizer {
 CRecognizerBackend physical_;GuardedRecognizerBackend guarded_;
public:
 WindowsProductionRecognizer(StartLease& lease,ApprovedRecognizer proof,std::function<bool(ApprovedRecognizer const&)> verify_provider):guarded_(physical_,lease,std::move(proof),[]{return fresh_worker_probe();},[]{return GetTickCount64();},std::move(verify_provider)){}
 RecognizerBackend& actor_port(){return guarded_;}
};
}
