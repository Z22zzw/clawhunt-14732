#include "StageProgression.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLumingLadderTest,"Luming.Progression.ThreeClear",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLumingLadderTest::RunTest(const FString& Parameters)
{
    UStageProgression* P = NewObject<UStageProgression>();
    FFighterStats S;
    TestFalse(TEXT("Objective needed"),P->RecordAttempt(1,true,900,S).bQualified);
    S.Blocks=2; S.Parries=1;
    TestTrue(TEXT("Three guards"),P->RecordAttempt(1,true,600,S).bQualified);
    S.CounterHits=2;
    TestEqual(TEXT("Below 750"),P->RecordAttempt(2,true,749,S).StreakAfter,0);
    TestTrue(TEXT("Access retained"),P->IsStageUnlocked(2));
    P->RecordAttempt(1,true,600,S);
    P->RecordAttempt(2,true,750,S);
    TestFalse(TEXT("Still locked"),P->CanPlayBonus());
    S.MaxCombo=4;
    TestTrue(TEXT("Unlock"),P->RecordAttempt(3,true,900,S).bBonusUnlocked);
    P->RecordAttempt(1,false,0,S);
    TestTrue(TEXT("Persistent"),P->CanPlayBonus());
    return true;
}
#endif