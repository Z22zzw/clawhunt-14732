// Original live paper-cut stage for Luming Camp. Geometry is batched into the UE Canvas.
#include <cmath>
#include "CanvasItem.h"
namespace LanternCamp {
using V=FVector2D;
using C=FLinearColor;
static C Ink(uint32 rgb, float alpha=1.f){
 C c=C::FromSRGBColor(FColor(uint8(rgb>>16),uint8(rgb>>8),uint8(rgb),255)); c.A=alpha;return c;
}
struct Sheet{
 UCanvas* cv;double ss,x0,y0,t;
 TArray<FCanvasUVTri> tris;
 Sheet(UCanvas* c,double seconds):cv(c),t(seconds){
  ss=FMath::Min(c->SizeX/1280.,c->SizeY/720.);
  x0=(c->SizeX-ss*1280)*.5;y0=(c->SizeY-ss*720)*.5; tris.Reserve(5300);
 }
 V Screen(V p)const{return V(x0,y0)+p*ss;}
 void T(V a,V b,V c,C ca,C cb,C cc){
  FCanvasUVTri& h=tris.AddDefaulted_GetRef();
  h.V0_Pos=Screen(a);h.V1_Pos=Screen(b);h.V2_Pos=Screen(c);
  h.V0_Color=ca;h.V1_Color=cb;h.V2_Color=cc;
 }
 void Tri(V a,V b,V c,C k){T(a,b,c,k,k,k);}
 void Quad(V a,V b,V c,V d,C k){Tri(a,b,c,k);Tri(a,c,d,k);}
 void Fade(double x,double y,double w,double h,C top,C low){
  V a(x,y),b(x+w,y),c(x+w,y+h),d(x,y+h);
  T(a,b,c,top,top,low);T(a,c,d,top,low,low);
 }
 void R(double x,double y,double w,double h,C k){Fade(x,y,w,h,k,k);}
 void Line(V a,V b,double width,C k){
  const V dir=(b-a).GetSafeNormal()*width*.5; V side(-dir.Y,dir.X);
  Quad(a-side,a+side,b+side,b-side,k);
 }
 void Disc(V p,double rx,double ry,C mid,C edge,int steps=24){
  V a(rx,0);
  for(int j=1;j<=steps;j++){
   const double rad=6.283185307179586*j/steps;V b(rx*std::cos(rad),ry*std::sin(rad));
   T(p,p+a,p+b,mid,edge,edge);a=b;
  }
 }
 void Dot(V p,double rx,double ry,C k,int count=20){Disc(p,rx,ry,k,k,count);}
 void Glow(V p,double r,uint32 k,float alpha){Disc(p,r,r,Ink(k,alpha),Ink(k,0));}
 void Gem(V p,double size,C k){Quad(p+V(-size,0),p+V(0,-size),p+V(size,0),p+V(0,size),k);}
 void Flush(){
  // UE Canvas supplies a white texture for a solid tile. Use a translucent draw batch
  // so the per-vertex falloff is preserved on both lights and contact sparks.
  FCanvasTileItem white(V::ZeroVector,V(1,1),C::White);
  FCanvasTriangleItem paint(V::ZeroVector,V::ZeroVector,V::ZeroVector,white.Texture);
  paint.BlendMode=SE_BLEND_Translucent;
  paint.TriangleList=MoveTemp(tris);
  cv->DrawItem(paint);
 }
 void Label(double x,double y,FString msg,double h,C col,int align=0){
  UFont* font=GEngine->GetMediumFont();float w=0,hh=0;
  cv->TextSize(font,msg,w,hh);
  double scale=h*ss/FMath::Max(1.f,hh);
  V p=Screen(V(x,y));p.X-=scale*w*(align==0?.5:align>0?1.:0.);
  cv->K2_DrawText(font,msg,p,V(scale,scale),col,0,Ink(0x020f1b,.70f),V(1,1),false,false,false);
 }
 void Pine(double x,double y,double h,C k,C light){
  R(x-.025*h,y-h*.75,h*.05,h*.75,k);
  for(int j=0;j<5;j++){
   double top=y-h+h*j*.133,rad=h*(.078+j*.024);
   Tri(V(x,top),V(x-rad,top+h*.318),V(x+rad,top+h*.318),k);
   Tri(V(x,top),V(x-rad,top+h*.318),V(x-.018*h,top+h*.256),light);
  }
 }
 void Lamp(double x,double y,double a){
  V l(x+std::sin(t*1.7+x)*4,y); Line(V(x,45),l,2,Ink(0x20192a));Glow(l,69*a,0xff752a,.46f);
  Dot(l,15*a,21*a,Ink(0xce4221));Disc(l,12*a,20*a,Ink(0xfff0ac),Ink(0xfd8126));
  for(int k=-1;k<=1;k++)Line(l+V(-11*a,9*a*k),l+V(11*a,9*a*k),1.2,Ink(0xc64220,.62f));
  for(int k:{-1,1})Line(l+V(-9*a,21*k*a),l+V(9*a,21*k*a),5*a,Ink(0x342436));
  Line(l+V(0,23*a),l+V(0,37*a),3*a,Ink(0xe6a153));
 }
 void Back(int stage,bool night){
  const C sky=Ink(night?0x492870:stage==2?0x186967:stage==3?0x754256:0x225476);
  const C horizon=Ink(night?0xc888b0:stage==2?0xf0cc86:stage==3?0xf6a455:0xe2b88b);
  R(-860,-800,3000,2350,Ink(0x071422));Fade(0,0,1280,286,Ink(0x071324),sky);Fade(0,286,1280,202,sky,horizon);
  for(int j=0;j<89;j++){
   double xx=15+(j*137)%1251,yy=80+(j*j*17)%218;
   Gem(V(xx,yy),j%11==0?2.3:1.1,Ink(0xffebbc,float(.42+.35*std::sin(t*2+j))));
  }
  V moon(640,298);
  Glow(moon,248,0xffdb91,.48f);
  Dot(moon,105,105,Ink(0xffe1a1,.14f),64);Disc(moon,94,94,Ink(0xffffdd),Ink(0xffdf9c),70);
  for(int i=0;i<7;i++){
   double cx=260+(i*185)%810+std::sin(t*.22+i)*17,y=241+i*17;
   R(cx-92,y,136+i*9,2+i%4,Ink(0xffefc1,.29f));
   R(cx-64,y-5,82,2,Ink(0xffefc1,.25f));
  }
  for(int i=0;i<18;i++){
   double x=i*92-120,y=324+std::cos(i*2.41)*48;
   Tri(V(x-177,490),V(x,y),V(x+184,490),Ink(0x203454,.61f));
   Tri(V(x-44,y+(490-y)*.25),V(x,y),V(x+22,y+(490-y)*.12),Ink(0xdcb893,.54f));
  }
  for(int j=0;j<3;j++){
   for(int i=0;i<36;i++){
    double x=-80+i*42+13*std::sin(i+j*4.0);
    double h=105+33*j+std::abs(x-640)*.19+31*std::sin(i*53+j*6.);
    Pine(x,480+j*30,h,Ink(j?0x112839:0x23415a),Ink(j?0x223d48:0x3c5a6a));
   }
   Fade(0,375+j*28,1280,110,Ink(0xd7c096,0),Ink(0xd7b58a,.23f));
  }
  for(int sign:{-1,1}){
   auto P=[&](double u,double v){return V(640+sign*u,v);};
   for(int j=0;j<2;j++){
    double x=335+145*j;
    Tri(P(x-115,512),P(x,359+j*35),P(x+91,512),Ink(0x152336));
    Tri(P(x-106,512),P(x,359+j*35),P(x-17,512),Ink(0x854338));
    Tri(P(x-64,512),P(x,384+j*35),P(x-11,512),Ink(0xf7ab52));
    Line(P(x-126,513),P(x+3,350+j*35),4,Ink(0x33212c));
    Line(P(x-6,346+j*35),P(x+102,512),6,Ink(0x201b29));
    Glow(P(x-34,469),72,0xff8a34,.28f);
   }
   for(int i=0;i<8;i++){
    double x=96+i*79,h=131+(i*29)%67;
    auto top=P(x,h);
    if(i>0) Line(P(x-79,131+((i-1)*29)%67),top,2,Ink(0x111a2b));
    if(i>0&&i<7)Tri(top+V(-13,0),top+V(13,0),top+V(std::sin(t+i)*7,31),Ink(i%2?0xac4131:0xe19648));
   }
   Pine(640+sign*535,533,411,Ink(0x081b2a),Ink(0x112938));
   Line(P(539,96),P(539,552),26,Ink(0x231725));Line(P(530,96),P(530,535),3,Ink(0x96472f));
   Line(P(370,87),P(630,107),19,Ink(0x221827));Line(P(374,81),P(631,101),4,Ink(0xac6441));
   for(int j=0;j<4;j++)Line(P(522,240+6*j),P(555,238+6*j),3,Ink(0xc39356));
   Lamp(640+sign*453,199,1.12);Lamp(640+sign*580,260,1.48);
   for(int i=0;i<22;i++){
    double x=610-(i*17)%216,y=102+(i*47)%66;
    Tri(P(x,y),P(x-30,y+12),P(x-8,y+13),Ink(0x081724));
   }
  }
  Fade(0,507,1280,182,Ink(0x27313e),Ink(0x0c1424));
  Disc(V(640,556),590,92,Ink(0xc57c44,.80f),Ink(0x331e2b,0),48);
  for(int y:{511,529,560,602,656}){
   R(0,y,1280,3,Ink(0x090f19,.67f));R(0,y+3,1280,1,Ink(0xd39662,.47f));
  }
  for(int j=-6;j<=6;j++)Line(V(640+j*105,507),V(640+j*158,657),2,Ink(0x161524,.78f));
  for(int j=0;j<54;j++)R((j*131)%1250,516+(j*j*47)%124,16+j%6*8,1,Ink(0xfac17a,.21f));
  for(int j=0;j<56;j++){
   double y=533-std::fmod(29*j+t*(16+j%21),279.);
   double x=(j*181)%1230+24+std::sin(j+t*.87)*17;
   Gem(V(x,y),1.7+j%3*.35,Ink(0xffc161,.78f));
  }
 }
 void Fighter(AFighterActor* a,bool hero,int stage){
  const auto state=a->GetState();
  const bool down=state==EFighterState::Knockdown||state==EFighterState::KO;
  const bool hurt=state==EFighterState::Hitstun||state==EFighterState::GuardBreak;
  const bool guard=a->IsBlocking()||state==EFighterState::Blockstun;
  const auto phase=a->GetMovePhase();
  const bool attack=phase==TEXT("active"), wind=phase==TEXT("startup");
  const bool sweep=attack&&a->GetCurrentMove()==EMoveId::Sweep;
  const bool rush=attack&&a->GetCurrentMove()==EMoveId::Special;
  const double x=640+a->GetActorLocation().X*1.04,sign=hero?1.:-1.;
  const V origin(x,562);
  const double bob=3*std::sin(4.3*t+(hero?0:2)),lean=hurt?-18:guard?-5:attack?17:wind?-9:3;
  auto Q=[&](double u,double v){return origin+(down?V(sign*(52-v*.63),-23-u*.3):V(sign*u,-v));};
  const C dark=Ink(0x0a1223),rim=Ink(0xffdf94),ivory=Ink(0xfff2c4);
  const C fabric=Ink(hero?0x108995:stage==1?0xbb4226:stage==2?0xbc3470:0x6b3ba6);
  const C shade=Ink(hero?0x0e384c:stage==1?0x602338:stage==2?0x632247:0x352551);
  const C trim=Ink(hero?0x73f4d1:stage==1?0xffb353:stage==2?0xffae93:0xe6adff);
  const C flash=Ink(hero?0xc1fff4:0xffd77b);
  const C sash=Ink(hero?0xff6034:0xf9b647);
  Disc(origin+V(0,4),down?102:79,14,Ink(0x060d18,.93f),Ink(0x060d18,0));
  auto bone=[&](V a0,V b0,double w,C k){Line(a0,b0,w+6,dark);Line(a0,b0,w,k);Dot(b0,w*.5,w*.5,k);};
  const double lift=guard?-9:wind?-14:hurt?-11:sweep?-40:bob;
  V hip=Q(0,73+lift*.43),neck=Q(lean,139+lift);
  if(!down){
   for(int leg:{-1,1}){
    V knee=Q(leg*26+7,45+lift*.6),ankle=Q(leg*34,11);
    if(sweep&&leg>0){knee=Q(58,32);ankle=Q(111,19);}
    bone(hip,knee,24,leg>0?shade:dark);
    bone(knee,ankle,17,dark);
    Line(knee*.65+ankle*.35,knee*.20+ankle*.8,13,fabric);
    Line(knee*.57+ankle*.43,knee*.51+ankle*.49,15,rim);
    Dot(ankle+V(sign*6,3),19,9,dark);
    Line(ankle+V(-sign*11,9),ankle+V(sign*21,9),3,trim);
   }
  }else{
   bone(Q(-3,70),Q(0,-36),22,shade);bone(Q(8,70),Q(25,-30),16,dark);
  }
  double tail=std::sin(t*6.5)*9;
  V cape=neck+V(-sign*62,12+tail);
  Tri(neck,cape,cape+V(-sign*31,40),shade);
  Tri(neck,cape+V(-sign*29,11),cape+V(-sign*4,29),sash);
  Tri(neck,cape+V(-sign*35,28),cape+V(sign*4,20),Ink(0xc54035));
  V farElbow=Q(24,102+lift),farHand=Q(42,guard?159:132+lift);
  bone(neck,farElbow,21,shade);bone(farElbow,farHand,15,dark);
  Dot(farHand,14,14,dark);Dot(farHand,11,10,fabric);
  const V waist=hip+V(0,-9);
  V left=neck+V(-sign*26,6),right=neck+V(sign*24,3);
  Quad(left,right,hip+V(sign*35,12),hip+V(-sign*38,17),dark);
  Quad(left+V(sign*3,1),right-V(sign*4,0),hip+V(sign*29,8),hip-V(sign*32,-11),fabric);
  Tri(left,right,hip+V(-sign*24,7),shade);
  Line(right,waist-V(sign*14,1),5,trim);
  Line(waist-V(sign*26,0),waist+V(sign*25,1),13,dark);Gem(waist+V(sign*9,0),9,rim);Gem(waist+V(sign*9,0),4,shade);
  const V head=neck+V(sign*3,-24);
  auto H=[&](double u,double v){return head+V(u*sign,v);};
  if(hero){
   for(int side:{-1,1}){
    V prong=H(side*22,-30);
    Line(H(side*10,-13),prong,7,rim);Line(prong,H(side*24,-47),5,rim);
    Line(prong,H(side*36,-39),5,rim);Line(H(side*17,-22),H(side*13,-38),4,ivory);
   }
   Tri(H(-15,-7),H(-43,-21),H(-25,1),trim);
  }else if(stage==2){
   Tri(H(-25,0),H(-39,-51),H(-4,-19),dark);Tri(H(-22,-8),H(-33,-40),H(-10,-17),trim);
   Tri(H(1,-22),H(18,-45),H(23,-4),ivory);
  }else if(stage==1){
   Tri(H(-22,1),H(-37,-32),H(-1,-17),fabric);Tri(H(3,-8),H(17,-31),H(23,-9),rim);
  }else{
   for(int j:{-1,1}){Dot(H(j*21,-21),14,14,dark);Dot(H(j*21,-21),10,10,trim);}
  }
  Dot(head,30,28,dark,14);Dot(H(0,-2),27,24,fabric,14);
  Quad(H(-25,-11),H(0,-27),H(23,-14),H(17,10),shade);
  Tri(H(-21,-18),H(-5,-30),H(18,-21),trim);
  Quad(H(-7,-12),H(23,-10),H(32,8),H(4,18),hero?ivory:trim);
  Tri(H(-9,-8),H(27,-9),H(1,7),dark);
  Line(H(6,-3),H(19,hurt?1:-6),3.4,flash);
  Gem(H(29,5),5,dark);Gem(H(-13,-7),6,rim);
  if(!hero&&stage==1)Tri(H(20,13),H(38,-5),H(28,16),ivory);
  Line(H(-24,18),H(19,22),13,sash);Line(H(-16,15),H(14,18),3,rim);
  double power=0;
  if(attack)power=FMath::Min(109.,double(GetMoveTable()[a->GetCurrentMove()].RangeCm)*.71);
  V fist=guard?Q(31,141):attack&&!sweep?Q(power,124+lift):wind?Q(-26,99+lift):hurt?Q(-42,94):Q(16,116+lift);
  V elbow=guard?Q(-2,101):attack&&!sweep?Q(power*.55,121+lift):Q(-33,96+lift);
  V shoulder=Q(lean-18,124+lift);
  bone(shoulder,elbow,23,shade);Dot(shoulder,16,16,dark,10);Dot(shoulder,13,13,fabric,10);
  Line(shoulder-V(7,7),shoulder+V(5,-8),3,trim);
  bone(elbow,fist,20,fabric);Line(elbow*.52+fist*.48,elbow*.38+fist*.62,22,rim);
  Dot(fist,17,17,dark,10);Dot(fist,14,14,shade,10);Dot(fist-V(0,4),13,8,trim,9);
  if(attack&&!down&&!sweep){
   V impact=fist+V(sign*(rush?93:9),0);
   if(rush){
    for(int j=-2;j<=2;j++)Tri(fist+V(0,17*j),impact+V(sign*(23-std::abs(j)*8),-2*j),fist+V(0,17*j+8),trim);
    Glow(impact,60,hero?0x32fffc:0xff8341,.64f);
   }
   Gem(impact,10,flash);
   for(int j=-1;j<=1;j++)Line(fist+V(-sign*78,j*18),fist+V(-sign*25,j*14),2,flash);
  }
  if(guard&&!down){
   V prev=Q(30,195);
   for(int i=1;i<=18;i++){double r=i/18.; V now=Q(30+27*std::sin(3.14159265*r),195-149*r);
    T(Q(12,116),prev,now,Ink(0xd4fffb,0),Ink(0x90ecfa,.4f),Ink(0x90ecfa,.4f));Line(prev,now,4,flash);prev=now;}
  }
  if(hurt&&!down){
   V m=neck+V(sign*24,2);Glow(m,54,0xffbc63,.86f);
   for(int i=0;i<7;i++){
    V dir(std::cos(6.28*i/7),std::sin(6.28*i/7));
    Tri(m+dir*9,m+dir*(i%2?37.:50.),m+V(-dir.Y,dir.X)*8,ivory);
   }
  }
  if(!down){Tri(origin+V(-9,23),origin+V(9,23),origin+V(0,14),trim);}
 }
 void Overlay(ALumingGameMode* gm,AFighterActor* a,AFighterActor* b){
  const C paper=Ink(0xfff5d7),gold=Ink(0xffc376),jade=Ink(0x72edce),fire=Ink(0xff805b),dim=Ink(0x9dbece);
  const bool over=gm->GetPhase()==ERoundPhase::RoundOver;
  const auto& stats=a->GetStats();
  const bool bonus=gm->IsBonusMode();
  const int stage=FMath::Clamp(gm->GetCurrentStage(),1,3);
  Fade(0,0,1280,140,Ink(0x041322),Ink(0x091625,.75f));R(0,138,1280,2,Ink(0xcf9854));
  R(0,650,1280,70,Ink(0x071625));R(0,650,1280,2,Ink(0xbb874c));
  for(int side:{-1,1}){
   AFighterActor* f=side<0?a:b;
   double left=side<0?52:742;
   const double hp=FMath::Clamp(double(f->GetHp()/f->GetMaxHp()),0.,1.),shield=f->GetGuard()/100.;
   C k=side<0?jade:fire;
   R(left-3,49,492,27,Ink(0x020c15));R(left,52,486,21,Ink(0x3f3341));
   if(hp>0){double x=left+(side<0?0:486*(1-hp));R(x,52,486*hp,21,k);R(x,52,486*hp,4,paper);}
   for(int j=1;j<10;j++)R(left+j*48.6,52,1.7,21,Ink(0x091522,.64f));
   R(left,82,486,7,Ink(0x2c4050));R(left+(side<0?0:486*(1-shield)),82,486*shield,7,Ink(0x81abef));
   Gem(V(640+side*609,62),12,k);Gem(V(640+side*609,62),6,Ink(0x12283e));
  }
  Gem(V(640,65),65,Ink(0xb37e4e));Gem(V(640,65),62,Ink(0x101d2d));
  Gem(V(640,65),57,Ink(0x243949));Gem(V(640,65),55,Ink(0x0b1b2e));
  if(over){
   R(134,165,1012,132,Ink(0x081426,.94f));
   for(int y:{165,294})R(134,y,1012,3,gold);
   for(int sx:{150,1130})Gem(V(sx,231),8,gold);
  }else{
   R(389,588,502,48,Ink(0x061320,.92f));R(389,588,502,2,Ink(0xb4894e));
   Gem(V(389,612),6,gold);Gem(V(891,612),6,gold);
   R(405,152,470,47,Ink(0x081526,.9f));Gem(V(405,175),6,gold);Gem(V(875,175),6,gold);
  }
  Flush();
  Label(52,12,TEXT("01   /   ")+a->GetDisplayName(),26,paper,-1);
  Label(1228,12,b->GetDisplayName()+TEXT("   /   CPU"),26,paper,1);
  Label(640,32,FString::FromInt(gm->GetTimeRemainingSeconds()),44,gold);
  Label(640,80,TEXT("TIME"),14,dim);
  auto state=[](AFighterActor* f)->FString{
   if(!f->IsAlive())return TEXT("倒地");
   if(f->IsBlocking())return TEXT("防御");
   if(f->GetState()==EFighterState::GuardBreak)return TEXT("破防");
   if(f->GetState()==EFighterState::Knockdown)return TEXT("倒地");
   if(f->GetState()==EFighterState::Hitstun)return TEXT("受击");
   if(f->GetState()==EFighterState::Blockstun)return TEXT("格挡");
   const FString s=f->GetMovePhase();
   return s==TEXT("startup")?TEXT("起手"):s==TEXT("active")?TEXT("出招"):s==TEXT("recovery")?TEXT("收招"):TEXT("就绪");
  };
  Label(536,14,state(a),23,jade,1);Label(745,14,state(b),23,fire,-1);
  Label(52,100,FString::Printf(TEXT("命中 %d    反击 %d    格挡 %d    完美格挡 %d    最高 %d 连"),stats.HitsLanded,stats.CounterHits,stats.Blocks,stats.Parries,stats.MaxCombo),19,dim,-1);
  if(auto* progress=gm->GetProgression()){
   Label(1228,100,FString::Printf(TEXT("连达  %d / 3     ·     %s"),progress->GetStreak(),progress->CanPlayBonus()?TEXT("夜巡无尽已解锁"):TEXT("夜巡无尽未解锁")),20,progress->CanPlayBonus()?gold:dim,1);
  }
  if(over){
   Label(640,180,gm->GetBanner(),35,gold);Label(640,239,gm->GetSubBanner(),20,paper);
   Label(640,672,TEXT("ENTER   继续或重试       1 / 2 / 3   已开放阶段       B   已解锁的夜巡无尽"),22,paper);
  }else{
   Label(640,160,gm->GetBanner(),26,paper);
   if(bonus)Label(640,600,TEXT("存活波次即成绩    ·    波次之间回复生命"),22,gold);
   else{
    int count=stage==1?stats.Blocks+stats.Parries:stage==2?stats.CounterHits:stats.MaxCombo;
    const auto& rule=GetStageTable()[stage-1];
    FString kind=stage==1?TEXT("格挡或完美格挡"):stage==2?TEXT("反击命中"):TEXT("单次最高连击");
    Label(640,600,FString::Printf(TEXT("%s  %d / %d      ·      达标线  %d 分"),*kind,count,rule.ObjectiveThreshold,rule.TargetScore),24,count>=rule.ObjectiveThreshold?jade:gold);
   }
   Label(640,672,TEXT("A / D   移动       S / L   防御       J   快拳       K   重击       U   必杀       I   扫腿       J 命中后接 U 取消"),22,paper);
  }
 }
};
} // LanternCamp
