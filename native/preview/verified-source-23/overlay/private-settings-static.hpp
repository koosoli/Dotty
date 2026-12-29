#pragma once
#include "settings-lifecycle.hpp"
#include <type_traits>
// Single statically linked C adapter translation unit. These declarations
// use the reviewed host function-pointer types so no second handwritten ABI.
extern "C" {
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::open)> dotty_os_open_base;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::close)> dotty_os_close_base;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::identity)> dotty_os_base_identity;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::probe)> dotty_preview_settings_probe;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::lock)> dotty_preview_settings_lock;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::list)> dotty_preview_settings_list;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::read)> dotty_preview_settings_read_bound;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::publish)> dotty_preview_settings_publish;
std::remove_pointer_t<decltype(dotty_preview_settings::PrivateApi::prune)> dotty_preview_settings_prune_oldest;
std::remove_pointer_t<decltype(dotty_preview_lifecycle::LegacyReadApi::open)> dotty_os_project_open;
std::remove_pointer_t<decltype(dotty_preview_lifecycle::LegacyReadApi::read)> dotty_os_project_read;
}
namespace dotty_static_settings {
inline dotty_preview_settings::PrivateApi private_api(){
 return {&dotty_os_open_base,&dotty_os_close_base,&dotty_os_base_identity,
         &dotty_preview_settings_probe,&dotty_preview_settings_lock,&dotty_preview_settings_list,&dotty_preview_settings_read_bound,
         &dotty_preview_settings_publish,&dotty_preview_settings_prune_oldest};
}
inline dotty_preview_lifecycle::LegacyReadApi legacy_api(){
 return {&dotty_os_project_open,&dotty_os_close_base,&dotty_os_base_identity,&dotty_os_project_read};
}
}
