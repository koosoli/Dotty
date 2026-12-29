#pragma once
#include "win-recognizer-production.hpp"
namespace dotty_win_dictation {
struct StartContext{Stamp stamp;Facts facts;};
// Actual native owner supplies current exact source, focus, permission and
// generation, not renderer fields. Only invoked by Coordinator on host STA
// when its pure mic gate authorizes START. No hooks installed or device opened.
inline NativeStartHooks native_start_hooks(StartLease& lease,WinMicAccess& access,std::function<std::optional<StartContext>(uint64_t)> current,std::function<uint64_t()> clock){return { [&lease,&access,current=std::move(current),clock=std::move(clock)](uint64_t owner,unsigned remaining){if(!current||!clock)return false;auto c=current(owner);if(!c||!valid(c->stamp)||c->stamp.owner!=owner||!exact(c->facts))return false;c->facts.os=access.query(c->stamp,c->facts);return lease.arm(c->stamp,c->facts,clock(),remaining);},[&lease](uint64_t owner){lease.revoke(owner);} };}
}
