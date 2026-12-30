#pragma once
// This header is used both by the UE module and the portable regression executable.
namespace LumingRules {
struct Run { int streak; int expected; bool unlocked; };
constexpr bool Qualified(bool victory,int points,int minimum,bool objective) {
    return victory && points>=minimum && objective;
}
inline Run Next(Run s,int stage,bool qualified){
    if(!qualified || stage<1 || stage>3 || stage!=s.expected)return {0,1,s.unlocked};
    if(stage==3 && s.streak==2)return {3,1,true};
    return {stage,stage+1,s.unlocked};
}
constexpr bool Active(int frame,int startup,int active){
    return frame>=startup && frame<startup+active;
}
constexpr bool CanConnect(bool active,bool spent,bool alive,float signedDistance,float range){
    return active && !spent && alive && signedDistance>=0.f && signedDistance<=range;
}
constexpr bool Parry(int age,int window){return age>=0 && age<=window;}
constexpr bool CanCancel(bool landed,int frame,int start,int end){
    return landed && start>=0 && frame>=start && frame<=end;
}
constexpr int PreviousHits(int hits,int last,int now,int limit){
    return hits>0 && now-last<=limit?hits:0;
}
constexpr float DamageScale(int hits,float falloff,float floor){
    return 1.f-hits*falloff<floor?floor:1.f-hits*falloff;
}
constexpr bool Blowback(int hits,int limit){return hits>=limit;}
constexpr int Remaining(int frames,int fps){return frames>0?(frames+fps-1)/fps:0;}
}