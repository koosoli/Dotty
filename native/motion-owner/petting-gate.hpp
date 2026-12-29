#pragma once
#include <cstdint>
#include <optional>
namespace dotty_preview::motion {
// Native pointer events are delivered only by our owned mascot HWND.
// Never inspect the global pointer or manufacture a click/drag. A deferred
// handoff may forward the latest actual owned hover motion once, provided the
// same source geometry/owner epoch remains current and the pointer never left.
struct Point {int x{},y{};};
struct PetTicket {uint64_t epoch{},ownerEpoch{};Point point{};unsigned dpi{},size{};};
class PettingGate {
 uint64_t epoch_{},ownerEpoch_{};Point point_{};unsigned dpi_{},size_{};bool inside_{},preparing_{},delivered_{};
public:
 std::optional<PetTicket> enter(uint64_t ownerEpoch,Point p,unsigned dpi,unsigned size,bool animations,bool busy,bool brain,bool ownerNative){
  if(!animations||busy||brain||!ownerNative||!ownerEpoch||dpi<48||dpi>768||size<50||size>150||epoch_==UINT64_MAX)return {};
  ++epoch_;ownerEpoch_=ownerEpoch;point_=p;dpi_=dpi;size_=size;inside_=preparing_=true;delivered_=false;
  return PetTicket{epoch_,ownerEpoch_,point_,dpi_,size_};
 }
 void move(uint64_t ownerEpoch,Point p){if(inside_&&ownerEpoch==ownerEpoch_)point_=p;}
 void leave(uint64_t ownerEpoch){if(ownerEpoch==ownerEpoch_){inside_=preparing_=false;}}
 void clickOrOwnerChange(){inside_=preparing_=false;}
 // The owner retains native visual while preparing the local source hidden.
 // Commit only if a real hover remains active, no drag/click raced it,
 // source geometry/epoch matches, and the original source layout is ready.
 std::optional<PetTicket> take(uint64_t epoch,uint64_t ownerEpoch,unsigned dpi,unsigned size,bool sourceReady,bool noPress,bool nativeStillOwns){
  if(!inside_||!preparing_||delivered_||epoch!=epoch_||ownerEpoch!=ownerEpoch_||dpi!=dpi_||size!=size_||!sourceReady||!noPress||!nativeStillOwns)return {};
  preparing_=false;delivered_=true;
  return PetTicket{epoch_,ownerEpoch_,point_,dpi_,size_};
 }
 bool pending()const noexcept{return preparing_;}
 bool active()const noexcept{return inside_;}
};
}
