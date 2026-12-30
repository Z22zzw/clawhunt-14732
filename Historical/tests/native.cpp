#include "../LumingCampFighter/Source/LumingCampFighter/LumingRules.h"
#include <iostream>
#include <cmath>
using namespace LumingRules;
int main(){
 int count=0,failed=0;
 auto check=[&](bool b,const char* label){++count;if(!b)++failed;std::cout<<(b?"PASS ":"FAIL ")<<label<<'\n';};
 check(Parry(0,6),"frame-of-impact");
 check(Parry(6,6),"six frames");
 check(!Parry(7,6),"older guard");
 check(!Parry(-1,6),"future guard");
 int moves[][3]={{6,4,10},{16,5,24},{12,8,20},{11,4,22}};
 for(auto& m:moves){
    bool spent=false;int countActive=0,hits=0;
    for(int f=0;f<m[0]+m[1]+m[2];++f){
       bool a=Active(f,m[0],m[1]);countActive+=a;
       if(CanConnect(a,spent,true,100,100)){++hits;spent=true;}
    }
    check(countActive==m[1],"active length");
    check(hits==1,"one impact per move");
    check(!Active(m[0]-1,m[0],m[1]) && Active(m[0],m[0],m[1]) && !Active(m[0]+m[1],m[0],m[1]),"startup/recovery boundaries");
 }
 check(!CanConnect(true,false,true,-1,100),"behind");
 check(!CanConnect(true,false,true,101,100),"out of range");
 check(!CanConnect(true,false,false,1,100),"KO");
 check(!CanCancel(false,9,8,14),"no blocked cancel");
 check(!CanCancel(true,7,8,14),"cancel too early");
 check(CanCancel(true,8,8,14),"cancel open");
 check(CanCancel(true,14,8,14),"cancel close");
 check(!CanCancel(true,15,8,14),"too late");
 check(!CanCancel(true,0,-1,-1),"no cancel");
 check(PreviousHits(4,55,100,45)==4,"combo inclusive");
 check(PreviousHits(4,55,101,45)==0,"combo stale");
 check(std::abs(DamageScale(1,.15f,.4f)-.85f)<1e-5f,"second hit");
 check(DamageScale(7,.15f,.4f)==.4f,"floor");
 check(!Blowback(7,8)&&Blowback(8,8),"eight hits");
 check(Remaining(59,60)==1&&Remaining(0,60)==0&&Remaining(61,60)==2,"clock ceiling");
 check(!Qualified(false,999,600,true),"defeat");
 check(!Qualified(true,599,600,true),"below score");
 check(!Qualified(true,600,600,false),"missing objective");
 check(Qualified(true,600,600,true),"threshold");
 Run s{0,1,false};
 s=Next(s,1,true);check(s.streak==1&&s.expected==2&&!s.unlocked,"one");
 check(Next(s,1,true).streak==0,"repeat");
 check(Next(s,3,true).expected==1,"skip");
 check(Next(s,2,false).streak==0,"failed two");
 s=Next(s,2,true);check(s.streak==2&&!s.unlocked,"two");
 s=Next(s,3,true);check(s.streak==3&&s.unlocked&&s.expected==1,"three");
 check(Next(s,1,false).unlocked,"permanent");
 check(!Next({0,1,false},0,true).unlocked,"invalid id");
 std::cout<<count<<" checks, "<<failed<<" failed\n";return failed?1:0;
}