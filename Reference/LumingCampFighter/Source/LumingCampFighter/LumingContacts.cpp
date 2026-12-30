#include "FighterActor.h"
#include "Engine/World.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLumingContactTest,"Luming.Combat.GuardAndTiming",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLumingContactTest::RunTest(const FString& Parameters)
{
    UWorld* Sandbox=UWorld::CreateWorld(EWorldType::Game,false);
    if(!TestNotNull(TEXT("Isolated game world"),Sandbox)) return false;
    AFighterActor* A=Sandbox->SpawnActor<AFighterActor>();
    AFighterActor* B=Sandbox->SpawnActor<AFighterActor>();
    if(!A||!B){AddError(TEXT("Spawn failed"));Sandbox->DestroyWorld(false);return false;}
    auto Reset=[&](){
        A->ResetForStage(200,-40,1,FLinearColor::Blue,TEXT("A"));
        B->ResetForStage(200,40,1,FLinearColor::Red,TEXT("B"));
        A->FaceOpponent(B);
        B->FaceOpponent(A);
    };
    FLumingStrikeResult Hit;
    auto WindUp=[&](int32 From){
        TestTrue(TEXT("Light starts"),A->StartMove(EMoveId::Light));
        for(int32 i=0;i<6;++i){
            TestFalse(TEXT("Startup is safe"),A->TryHit(B,From+i,Hit));
            A->StepFrame(From+i);
        }
    };
    Reset();
    B->StartBlock(0);WindUp(0);
    TestTrue(TEXT("Parry contact"),A->TryHit(B,6,Hit));
    TestTrue(TEXT("Frame six parry"),Hit.Outcome==EHitOutcome::Parried);
    TestEqual(TEXT("No guard cost"),B->GetGuard(),100.f);
    TestEqual(TEXT("No HP cost"),B->GetHp(),200.f);
    for(int32 F=6;F<32;++F){
        TestFalse(TEXT("Recovery including punishment"),A->CanAct());
        A->StepFrame(F);
    }
    TestTrue(TEXT("12 added frames"),A->CanAct());
    Reset();B->StartBlock(0);WindUp(1);
    A->TryHit(B,7,Hit);
    TestTrue(TEXT("7 frame block"),Hit.Outcome==EHitOutcome::Blocked);
    TestEqual(TEXT("Minimum chip"),B->GetHp(),199.f);
    TestEqual(TEXT("Guard cost"),B->GetGuard(),92.f);
    A->StepFrame(7);A->StepFrame(8);
    TestFalse(TEXT("Guard contact cannot cancel"),A->StartMove(EMoveId::Special));
    Reset();WindUp(0);B->StartMove(EMoveId::Heavy);
    TestTrue(TEXT("Counter connects"),A->TryHit(B,6,Hit));
    TestTrue(TEXT("Startup counter"),Hit.bCounterHit);
    TestEqual(TEXT("Counter damage"),Hit.Damage,7.5f);
    TestFalse(TEXT("Single contact"),A->TryHit(B,6,Hit));
    TestFalse(TEXT("No early cancel"),A->StartMove(EMoveId::Special));
    A->StepFrame(6);A->StepFrame(7);
    TestTrue(TEXT("Confirm into special"),A->StartMove(EMoveId::Special));
    Reset();
    for(int32 i=0;i<8;++i){
        Hit=B->ApplyHit(A,EMoveId::Light,i*20);
        TestEqual(TEXT("Combo"),Hit.ComboCount,i+1);
        if(i==7){
            TestTrue(TEXT("Forced blowback"),Hit.bBlowback);
            TestTrue(TEXT("Knocked down"),B->GetState()==EFighterState::Knockdown);
        }
    }
    TestEqual(TEXT("Max record"),A->GetStats().MaxCombo,8);
    Reset(); B->ApplyHit(A,EMoveId::Light,0);
    Hit=B->ApplyHit(A,EMoveId::Light,46);
    TestEqual(TEXT("Stale combo"),Hit.ComboCount,1);
    TestEqual(TEXT("Damage restored"),Hit.Damage,6.f);
    Sandbox->DestroyWorld(false);
    return true;
}
#endif