#ifndef DOTTY_PRODUCTION_LINK_ONLY
#error This translation unit is solely for offline link proof; never load the resulting binary
#endif
#include "win-dictation-start-hooks.hpp"
#include "win-recognizer-catalog.hpp"
// Exported anchor forces SDK and actual adapter symbols into a NON-LOADED
// link-only DLL. Not a product binary or a test entry point; never invoke.
extern "C" __declspec(dllexport) int link_only_anchor(dotty_win_dictation::Stamp const& stamp,dotty_win_dictation::Facts const& facts){using namespace dotty_win_dictation;WinMicAccess access;StartLease lease;ApprovedRecognizer proof{};WindowsProductionRecognizer backend(lease,proof,[](auto const&){return false;});auto hooks=native_start_hooks(lease,access,[&](uint64_t)->std::optional<StartContext>{return StartContext{stamp,facts};},[]{return GetTickCount64();});(void)hooks;(void)backend.actor_port();(void)access.begin(stamp,facts,false);(void)access.query(stamp,facts);(void)access.request_once(stamp,facts,false);(void)access.poll_completion(stamp,facts);access.close();auto catalog=enumerate_sapi_recognizers();return catalog?1:0;}
