#include "principal-scope.hpp"
#include <cassert>
#include <iostream>
using namespace dotty_principal;
static std::wstring k(std::wstring name,wchar_t digit){return name+std::wstring(64,digit);}
struct FakeStore:Store{unsigned reads{},writes{},deletes{};std::optional<Consent> record;ReadConsent load(const ConsentKey& x)override{++reads;return {true,record&&record->key==x?record:std::nullopt};}bool save(const Consent& c)override{++writes;record=c;return true;}bool erase(const ConsentKey& x)override{++deletes;if(record&&record->key==x)record.reset();return true;}};
int main(){Identity i{11,12,13,k(L"p1.",L'a'),L"fixture-dot",L"https://chatgpt.com/dots/fixture-dot"};Evidence e{i,100,true,true,true,true,false,{}};uint64_t t=100;auto source=[&]()->std::optional<Evidence>{return e;};auto clock=[&]{return t;};
 Lease absent;assert(!absent.bind(i,e,{},false,t));assert(!absent.bind(i,e,L"DottyOfficial",true,t));assert(!absent.bind(i,e,i.selected_id,true,t));
 Lease once;assert(once.bind(i,e,k(L"s1.",L'b'),true,t)&&once.mode()==Mode::one_time&&!once.persistent());assert(!once.constrain({1,true,true,true,0}).remember);auto b=once.binding();assert(b&&b->principal==k(L"s1.",L'b'));FakeStore durable;ScopedStore session(durable,once,source,clock);ConsentKey c{1,b->principal,b->profile,b->selected_id};assert(session.load(c).ok&&!session.load(c).value&&!durable.reads);assert(!session.save({1,c,true})&&!durable.writes);assert(session.erase(c)&&!durable.deletes);
 e.account_verified=true;e.account_key=k(L"a1.",L'c');assert(!once.check(e,t)&&!once.binding());assert(!session.load(c).ok&&session.erase(c)&&!durable.deletes);
 Lease persistent;assert(persistent.bind(i,e,{},false,t)&&persistent.persistent());auto pb=persistent.binding();assert(pb&&persistent.constrain({1,true,true,true,0}).remember);ScopedStore scoped(durable,persistent,source,clock);ConsentKey key1{1,pb->principal,pb->profile,pb->selected_id};assert(scoped.save({1,key1,true})&&durable.writes==1);assert(durable.record->key.profile==i.profile_key+L".DottyOfficial");assert(scoped.load(key1).value->key==key1);auto wrong=key1;wrong.selected_id=L"different-dot";assert(!scoped.load(wrong).ok&&!scoped.save({1,wrong,true})&&!scoped.erase(wrong));
 // Replaced profile, stale/changed account all invalidate old authorization;
 // exact old key remains erasable, no cross-scope restore.
 e.account_key=k(L"a1.",L'd');assert(!persistent.check(e,t)&&!scoped.load(key1).ok&&!scoped.save({1,key1,true}));assert(scoped.erase(key1)&&!durable.record&&durable.deletes==1);
 e.account_key=k(L"a1.",L'c');Lease stale;assert(stale.bind(i,e,{},false,t));t=5101;assert(!stale.check(e,t));
 t=100;e.identity.profile_key=k(L"p1.",L'e');Lease mismatch;assert(!mismatch.bind(i,e,{},false,t));
 e.identity=i;e.no_auth_setup=false;Lease setup;assert(!setup.bind(i,e,{},false,t));
 e.no_auth_setup=true;e.account_verified=true;e.account_key=i.selected_id;Lease fake;assert(!fake.bind(i,e,k(L"s1.",L'b'),true,t));
 std::cout<<"OK:principal exact synthetic account/profile, ephemeral no disk, stale/revoke boundaries\n";
}
