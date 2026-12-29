#pragma once
#include "heartbeat-status.hpp"
#include "read-observer-policy.hpp"
#include "connection-guidance.hpp"
#include "manual-send-policy.hpp"
#include "manual-gesture.hpp"
namespace dotty_heartbeat {
// Values originate only in current native typed state. A mismatched route or
// unverified coordinator never exports an obsolete reply count or ready flag.
inline Payload snapshot(dotty_receive::Diagnostics const& d,dotty_preview::ConnectionDiagnostic const& n,dotty_manual_send::Outcome manual,dotty_manual::Failure gate,bool exactCurrent,bool verifiedCurrent,uint32_t sequence,uint32_t unread,uint64_t now,bool currentVisibleKnownAuthPage,dotty_nav_diagnostic::Provider currentProvider=dotty_nav_diagnostic::Provider::none){
 Payload p;bool trusted=exactCurrent&&verifiedCurrent&&d.connected;
 p.reason=uint32_t(exactCurrent?d.reason:dotty_receive::Reason::unbound);p.observer=uint32_t(exactCurrent?d.observer:dotty_receive::ObserveReason::disabled);p.generation=d.generation;p.sequence=trusted?sequence:0;p.unread=trusted?unread:0;p.age=d.age(now);p.attempts=d.status_attempts;p.success=d.status_success;p.failed=d.status_failed;p.accepted=d.observer_accepted;p.rejected=d.observer_rejected;
 p.flags=(trusted?1u:0u)|(trusted&&d.ready?2u:0u)|(trusted&&d.latest_known?4u:0u)|(trusted&&d.latest_known&&d.latest?8u:0u);
 p.navigationReason=uint32_t(n.navigation);p.webError=n.webError;p.httpStatus=n.http;p.resumeFailure=uint32_t(n.resume);p.manualOutcome=uint32_t(manual);p.manualGateFailure=manual==dotty_manual_send::Outcome::nativeProof?uint32_t(gate):0;
 // A known page is current visible top-level official source only. Previous
 // authentication indications remain advisory, never authorization.
 p.knownAuthPage=!trusted&&currentVisibleKnownAuthPage;
 p.blockedDestination=uint32_t(n.blockedDestination);p.blockedOrigin=uint32_t(n.blockedOrigin);p.blockedProvider=uint32_t(n.blockedProvider);p.authProvider=p.knownAuthPage?uint32_t(currentProvider):0;
 p.signInRequired=!trusted&&(p.knownAuthPage||n.navigation==dotty_preview::NavigationFailure::authentication||n.navigation==dotty_preview::NavigationFailure::sign_in_scope||n.resume==dotty_preview::ResumeFailure::sign_in_required);return p;
}
}