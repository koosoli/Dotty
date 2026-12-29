#include "auth-popup-retirement.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_auth_popup;
int main(){unsigned checks=0;
 {Retirement r;assert(r.retired());++checks;assert(r.acquire_deferral()&&r.acquire_window()&&r.queue_creation()&&!r.retired());++checks;r.settle_deferral(true);assert(r.creation_pending()&&!r.retired());++checks;r.close_window(true);assert(!r.retired());++checks;r.creation_finished(true);assert(r.controller_pending()&&!r.retired());++checks;r.close_controller(false);assert(r.controller_pending()&&!r.retired());++checks;r.close_controller(true);assert(r.uncertain()&&!r.retired());++checks;}
 {Retirement r;assert(r.acquire_deferral()&&r.acquire_window()&&r.queue_creation());r.creation_finished(true);r.settle_deferral(true);r.close_controller(true);assert(!r.retired());r.close_window(false);assert(r.window_pending()&&!r.retired());r.close_window(true);assert(r.uncertain()&&!r.retired());checks+=3;}
 {Retirement r;assert(r.acquire_deferral()&&r.acquire_window()&&r.queue_creation());r.creation_finished(false);r.settle_deferral(true);r.close_window(true);assert(r.retired());++checks;}
 {Retirement r;assert(r.acquire_deferral()&&r.acquire_window()&&r.queue_creation());r.settle_deferral(false);r.creation_finished(true);r.close_controller(true);r.close_window(true);assert(r.uncertain()&&!r.retired()&&!r.queue_creation());++checks;}
 {Retirement r;r.creation_finished(true);assert(r.uncertain()&&!r.retired());++checks;}
 {Retirement r;r.fault();assert(!r.retired()&&!r.acquire_window());++checks;}
 // Exhaust all independent completion/close orders and explicit failed receipts;
 // success is possible only when creation, exact deferral, controller and window
 // are all settled. Cancel/close failure never substitutes for the receipt.
 for(unsigned failed=0;failed<16;++failed){Retirement r;assert(r.acquire_deferral()&&r.acquire_window()&&r.queue_creation());r.settle_deferral((failed&1)==0);r.creation_finished(true);r.close_controller((failed&2)==0);r.close_window((failed&4)==0);if(failed&8)r.fault();assert(r.retired()==(failed==0));if(failed&2)r.close_controller(true);if(failed&4)r.close_window(true);assert(r.retired()==(failed==0));checks+=2;}
 std::cout<<"OK: exact popup retirement "<<checks<<" synthetic deferral/create/close/quarantine checks, no WebView/device\n";
}