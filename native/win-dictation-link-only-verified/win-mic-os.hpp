#pragma once
// Windows OS permission adapter. Compile/link only until explicit actual owner
// mic interaction is separately accepted. No device activation/enumeration,
// no persisted permission edits, no registry policy guessing.
#include "mic-os-policy.hpp"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Security.Authorization.AppCapabilityAccess.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <atomic>
#include <memory>
#include <thread>
namespace dotty_win_dictation {
namespace ac=winrt::Windows::Security::Authorization::AppCapabilityAccess;
namespace de=winrt::Windows::Devices::Enumeration;
inline Capability from_capability(ac::AppCapabilityAccessStatus s){switch(s){case ac::AppCapabilityAccessStatus::DeniedBySystem:return Capability::denied_system;case ac::AppCapabilityAccessStatus::DeniedByUser:return Capability::denied_user;case ac::AppCapabilityAccessStatus::NotDeclaredByApp:return Capability::not_declared;case ac::AppCapabilityAccessStatus::UserPromptRequired:return Capability::prompt_required;case ac::AppCapabilityAccessStatus::Allowed:return Capability::allowed;}return Capability::unknown;}
inline DeviceAccess from_device(de::DeviceAccessStatus s){switch(s){case de::DeviceAccessStatus::Allowed:return DeviceAccess::allowed;case de::DeviceAccessStatus::DeniedByUser:return DeviceAccess::denied_user;case de::DeviceAccessStatus::DeniedBySystem:return DeviceAccess::denied_system;case de::DeviceAccessStatus::Unspecified:return DeviceAccess::unknown;}return DeviceAccess::unknown;}
// Dedicated actor already owns its MTA. Only query current process permission;
// CheckAccess guaranteed not to prompt. No actual audio endpoint is opened.
inline Os fresh_worker_probe(){try{auto c=ac::AppCapability::Create(L"microphone");auto d=de::DeviceAccessInformation::CreateFromDeviceClass(de::DeviceClass::AudioCapture);if(!c||!d)return Os::unknown;return combine(from_capability(c.CheckAccess()),from_device(d.CurrentStatus()));}catch(...){return Os::unknown;}}
class WinMicAccess {
 using Operation=winrt::Windows::Foundation::IAsyncOperation<ac::AppCapabilityAccessStatus>;
 struct Signals{std::atomic<bool> dirty{true};std::atomic<uint64_t> completed{},request_generation{};};
 std::thread::id owner_=std::this_thread::get_id();ac::AppCapability cap_{nullptr};de::DeviceAccessInformation dev_{nullptr};Operation request_{nullptr};std::optional<winrt::event_token> cap_event_,dev_event_;std::shared_ptr<Signals> signals_=std::make_shared<Signals>();PromptGate prompt_;std::optional<Stamp> active_,pending_;uint64_t generation_{};
 bool owner()const{return std::this_thread::get_id()==owner_;}
 void detach(){if(cap_&&cap_event_){try{cap_.AccessChanged(*cap_event_);}catch(...){}}if(dev_&&dev_event_){try{dev_.AccessChanged(*dev_event_);}catch(...){}}cap_event_.reset();dev_event_.reset();cap_=nullptr;dev_=nullptr;}
public:
 WinMicAccess()=default;WinMicAccess(WinMicAccess const&)=delete;WinMicAccess& operator=(WinMicAccess const&)=delete;
 ~WinMicAccess(){if(owner())close();} // actual owner must destroy on same STA.
 // Only after verified visible native mic action and app consent. Creating
 // these access-info objects queries privacy status, never opens a device.
 bool begin(Stamp const& stamp,Facts const& facts,bool trusted_native_click){if(!owner()||active_||!valid(stamp)||!exact(facts)||!trusted_native_click)return false;try{cap_=ac::AppCapability::Create(L"microphone");dev_=de::DeviceAccessInformation::CreateFromDeviceClass(de::DeviceClass::AudioCapture);if(!cap_||!dev_){detach();return false;}auto weak=std::weak_ptr<Signals>(signals_);cap_event_=cap_.AccessChanged([weak](auto const&,auto const&){if(auto s=weak.lock())s->dirty=true;});dev_event_=dev_.AccessChanged([weak](auto const&,auto const&){if(auto s=weak.lock())s->dirty=true;});active_=stamp;signals_->dirty=true;return true;}catch(...){detach();return false;}}
 Os query(Stamp const& stamp,Facts const& current){if(!owner()||!active_||*active_!=stamp||!exact(current)||!cap_||!dev_)return Os::unknown;try{signals_->dirty=false;return combine(from_capability(cap_.CheckAccess()),from_device(dev_.CurrentStatus()));}catch(...){return Os::unknown;}}
 bool dirty()const{return signals_->dirty.load();}
 // RequestAccessAsync strictly on the interactive UI STA and triggered by
 // separate explicit native permission confirmation. No background request or
 // automatic capture from callback. Result callback only queues completion.
 bool request_once(Stamp const& stamp,Facts current,bool explicit_native_os_click){if(!owner()||!active_||*active_!=stamp||request_||pending_||generation_==UINT64_MAX)return false;current.os=query(stamp,current);if(!prompt_.request(stamp,current,explicit_native_os_click))return false;try{const auto g=++generation_;signals_->request_generation=g;signals_->completed=0;pending_=stamp;request_=cap_.RequestAccessAsync();if(!request_){prompt_.cancel();pending_.reset();return false;}auto weak=std::weak_ptr<Signals>(signals_);request_.Completed([weak,g](auto const&,auto){if(auto s=weak.lock();s&&s->request_generation.load()==g){s->completed=g;s->dirty=true;}});return true;}catch(...){prompt_.cancel();pending_.reset();request_=nullptr;return false;}}
 std::optional<Os> poll_completion(Stamp const& exact_stamp,Facts const& current){if(!owner()||!pending_||*pending_!=exact_stamp||!active_||*active_!=exact_stamp||!exact(current))return {};if(signals_->completed.load()!=generation_)return {};if(!prompt_.complete(exact_stamp))return {};request_=nullptr;pending_.reset();signals_->completed=0;return query(exact_stamp,current);}
 // An OS prompt may remain visible despite Cancellation; never convert late
 // completion into another start. OS-level permission may remain stored, but
 // application consent and new exact user gesture remain required.
 void close(){if(!owner())return;prompt_.cancel();pending_.reset();active_.reset();signals_->request_generation=0;signals_->completed=0;if(request_){try{request_.Cancel();}catch(...){}request_=nullptr;}detach();signals_->dirty=true;}
};
}
