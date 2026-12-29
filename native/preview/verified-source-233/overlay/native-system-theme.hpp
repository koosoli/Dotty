#pragma once
#include "theme-policy.hpp"
#include <winrt/Windows.UI.ViewManagement.h>
namespace dotty_theme {
// Read only the public OS current app colour, no registry traversal, account,
// browser, Dotty private preferences or profile. Host UI thread only.
inline std::optional<Colour> system_background() noexcept{
 try{
  using namespace winrt::Windows::UI::ViewManagement;
  auto c=UISettings().GetColorValue(UIColorType::Background);
  if(c.A!=255)return {};
  return Colour{c.R,c.G,c.B};
 }catch(...){return {};}
}
}
