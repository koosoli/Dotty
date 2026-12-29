#pragma once
namespace dotty_setup_browser {
enum class Result {denied,opened,failed};
inline constexpr bool primary(bool verifiedExisting,bool explicitEmbeddedExact)noexcept{return !verifiedExisting&&!explicitEmbeddedExact;}
// Closed official login destination, no user value/selected ID/redirect/token.
inline constexpr wchar_t loginUrl[]=L"https://chatgpt.com/dots";
template<class Browser> Result open(bool explicitCurrentOwner,Browser&& launch)noexcept{if(!explicitCurrentOwner)return Result::denied;try{return launch(loginUrl)?Result::opened:Result::failed;}catch(...){return Result::failed;}}
}