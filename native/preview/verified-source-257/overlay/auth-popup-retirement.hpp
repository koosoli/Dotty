#pragma once
// Synthetic-testable native popup retirement proof. No WebView, credential,
// URI, browser, device or platform dependency. Every receipt is host-owned.
namespace dotty_auth_popup {
class Retirement {
 bool creation_{},controller_{},deferral_{},window_{},uncertain_{};
public:
 bool retired()const noexcept{return !creation_&&!controller_&&!deferral_&&!window_&&!uncertain_;}
 bool creation_pending()const noexcept{return creation_;}
 bool controller_pending()const noexcept{return controller_;}
 bool deferral_pending()const noexcept{return deferral_;}
 bool window_pending()const noexcept{return window_;}
 bool uncertain()const noexcept{return uncertain_;}
 void fault()noexcept{uncertain_=true;}
 bool acquire_deferral()noexcept{if(deferral_||uncertain_){fault();return false;}deferral_=true;return true;}
 void settle_deferral(bool exact_success)noexcept{if(!deferral_){fault();return;}deferral_=false;if(!exact_success)fault();}
 bool acquire_window()noexcept{if(window_||uncertain_){fault();return false;}window_=true;return true;}
 void close_window(bool exact_success)noexcept{if(!window_){fault();return;}if(exact_success)window_=false;else fault();}
 bool queue_creation()noexcept{if(creation_||controller_||uncertain_||!window_||!deferral_){fault();return false;}creation_=true;return true;}
 void creation_finished(bool owns_controller)noexcept{if(!creation_){fault();return;}creation_=false;if(owns_controller){if(controller_)fault();controller_=true;}}
 void close_controller(bool exact_success)noexcept{if(!controller_){fault();return;}if(exact_success)controller_=false;else fault();}
};
}