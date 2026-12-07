#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "GameFramework/Actor.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeWorldCollisionContracts = FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0;

    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }

	static UBoxComponent* AddCollisionBox(
		AActor& Owner,
		const FName ComponentName,
		const FVector& BoxExtent,
		const FVector& WorldLocation)
	{
		UBoxComponent* BoxComponent = NewObject<UBoxComponent>(&Owner, ComponentName);
		check(BoxComponent != nullptr);

		Owner.AddInstanceComponent(BoxComponent);
		Owner.SetRootComponent(BoxComponent);
		BoxComponent->RegisterComponent();
		BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BoxComponent->SetCollisionObjectType(ECC_WorldDynamic);
		BoxComponent->SetCollisionResponseToAllChannels(ECR_Block);
		BoxComponent->SetGenerateOverlapEvents(true);
		BoxComponent->SetBoxExtent(BoxExtent);
		BoxComponent->SetWorldLocation(WorldLocation);
		return BoxComponent;
	}


    struct FWorldFixture
    {
        FActorTestSpawner Spawner;AActor* Target=nullptr;AActor* Query=nullptr;UBoxComponent* TargetBox=nullptr;UBoxComponent* QueryBox=nullptr;
        void Create(const FVector& Offset=FVector::ZeroVector)
        {
            Spawner.InitializeGameSubsystems();Target=&Spawner.SpawnActor<AActor>();Query=&Spawner.SpawnActor<AActor>();
            TargetBox=AddCollisionBox(*Target,TEXT("NativeWorldCollisionTarget"),FVector(50,50,50),Offset);
            QueryBox=AddCollisionBox(*Query,TEXT("NativeWorldCollisionQuery"),FVector(30,30,30),Offset+FVector(300,0,0));
        }
        UWorld& World(){return *Target->GetWorld();}
    };
    int32 Invoke(asIScriptModule& Module,AActor& ContextActor,UPrimitiveComponent* Query,FHitResult& Single,TArray<FHitResult>& Hits,TArray<FOverlapResult>& Overlaps)
    {
        auto& SDK=*Module.GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);if(!TestRunner->TestNotNull(TEXT("Owning query Runtime"),Owner))return INDEX_NONE;
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetFunctionCount();++Index){auto* Candidate=Module.GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"Run")==0){if(!TestRunner->TestNull(TEXT("Unique query control function"),Function))return INDEX_NONE;Function=Candidate;}}
        if(!TestRunner->TestNotNull(TEXT("Query control function"),Function)||!TestRunner->TestEqual(TEXT("Five typed query parameters"),Function->GetParamCount(),asUINT(5))||!TestRunner->TestEqual(TEXT("Native bool-as-int result"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)))return INDEX_NONE;
        const ANSICHAR* Names[]={"UPrimitiveComponent","FHitResult","TArray","TArray","UWorld"};
        for(asUINT Index=0;Index<5;++Index){int32 Id=0;asDWORD Flags=0;if(!TestRunner->TestTrue(TEXT("Query parameter metadata"),Function->GetParam(Index,&Id,&Flags)>=0))return INDEX_NONE;auto* Info=SDK.GetTypeInfoById(Id);if(!TestRunner->TestNotNull(TEXT("Query parameter type"),Info)||!TestRunner->TestTrue(TEXT("Exact query parameter identity"),FCStringAnsi::Strcmp(Info->GetName(),Names[Index])==0)||!TestRunner->TestTrue(TEXT("Component/world values then native output references"),(Index==0||Index==4)?!(Flags&asTM_INOUTREF):(Flags&asTM_INOUTREF)==asTM_INOUTREF))return INDEX_NONE;if(Index==2||Index==3){if(!TestRunner->TestEqual(TEXT("One native array subtype"),Info->GetSubTypeCount(),asUINT(1)))return INDEX_NONE;auto* Element=SDK.GetTypeInfoById(Info->GetSubTypeId());if(!TestRunner->TestNotNull(TEXT("Native output array element"),Element)||!TestRunner->TestTrue(TEXT("Exact native hit/overlap element identity"),FCStringAnsi::Strcmp(Element->GetName(),Index==2?"FHitResult":"FOverlapResult")==0))return INDEX_NONE;}}
        FAngelscriptEngineScope Scope(*Owner,&ContextActor);asIScriptContext* Context=SDK.CreateContext();if(!TestRunner->TestNotNull(TEXT("Actual query execution context"),Context))return INDEX_NONE;ON_SCOPE_EXIT{Context->Release();};
        if(!TestRunner->TestEqual(TEXT("Prepare query control"),Context->Prepare(Function),int32(asSUCCESS))||!TestRunner->TestEqual(TEXT("Set query component"),Context->SetArgObject(0,Query),int32(asSUCCESS))||!TestRunner->TestEqual(TEXT("Borrow native single hit"),Context->SetArgAddress(1,&Single),int32(asSUCCESS))||!TestRunner->TestEqual(TEXT("Borrow native hit array"),Context->SetArgAddress(2,&Hits),int32(asSUCCESS))||!TestRunner->TestEqual(TEXT("Borrow native overlap array"),Context->SetArgAddress(3,&Overlaps),int32(asSUCCESS))||!TestRunner->TestEqual(TEXT("Set query world"),Context->SetArgObject(4,ContextActor.GetWorld()),int32(asSUCCESS))||!TestRunner->TestEqual(TEXT("Execute actual world query"),Context->Execute(),int32(asEXECUTION_FINISHED)))return INDEX_NONE;
        return int32(Context->GetReturnDWord());
    }
    void HitParity(const FHitResult& A,const FHitResult& B)
    {
        ASSERT_THAT(IsTrue(A.GetActor()==B.GetActor()));ASSERT_THAT(IsTrue(A.GetComponent()==B.GetComponent()));
        ASSERT_THAT(IsTrue(A.bBlockingHit==B.bBlockingHit));ASSERT_THAT(IsTrue(A.bStartPenetrating==B.bStartPenetrating));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(A.Time,B.Time,0.00001f)));ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(A.Distance,B.Distance,0.0001f)));ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(A.PenetrationDepth,B.PenetrationDepth,0.0001f)));
        ASSERT_THAT(IsTrue(A.Location.Equals(B.Location,0.0001)));ASSERT_THAT(IsTrue(A.ImpactPoint.Equals(B.ImpactPoint,0.0001)));ASSERT_THAT(IsTrue(A.Normal.Equals(B.Normal,0.0001)));ASSERT_THAT(IsTrue(A.ImpactNormal.Equals(B.ImpactNormal,0.0001)));ASSERT_THAT(IsTrue(A.TraceStart.Equals(B.TraceStart,0.0001)));ASSERT_THAT(IsTrue(A.TraceEnd.Equals(B.TraceEnd,0.0001)));
        ASSERT_THAT(AreEqual(A.FaceIndex,B.FaceIndex));ASSERT_THAT(AreEqual(A.Item,B.Item));ASSERT_THAT(AreEqual(A.ElementIndex,B.ElementIndex));ASSERT_THAT(AreEqual(A.BoneName,B.BoneName));
    }
    void HitsParity(const TArray<FHitResult>& A,const TArray<FHitResult>& B)
    {ASSERT_THAT(AreEqual(A.Num(),B.Num()));if(A.Num()!=B.Num())return;for(int32 Index=0;Index<A.Num();++Index)HitParity(A[Index],B[Index]);}
    void OverlapsParity(const TArray<FOverlapResult>& A,const TArray<FOverlapResult>& B)
    {ASSERT_THAT(AreEqual(A.Num(),B.Num()));if(A.Num()!=B.Num())return;for(int32 Index=0;Index<A.Num();++Index){ASSERT_THAT(IsTrue(A[Index].GetActor()==B[Index].GetActor()));ASSERT_THAT(IsTrue(A[Index].GetComponent()==B[Index].GetComponent()));ASSERT_THAT(AreEqual(A[Index].ItemIndex,B[Index].ItemIndex));ASSERT_THAT(IsTrue(A[Index].bBlockingHit==B[Index].bBlockingHit));}}
public:
    void LineSingleHitMissAndStaleOutputMatchNativeWorld()
    {
        FWorldFixture F;F.Create();FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeLineParity"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.LineTraceSingleByChannel(H,FVector(-200,Q==nullptr?2000:0,0),FVector(200,Q==nullptr?2000:0,0),ECollisionChannel::ECC_Visibility)?1:0;}"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        FHitResult Native,Actual;TArray<FHitResult> Hits;TArray<FOverlapResult> Overlaps;
        const bool Hit=F.World().LineTraceSingleByChannel(Native,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility);ASSERT_THAT(IsTrue(Hit));ASSERT_THAT(AreEqual(int32(Hit),Invoke(Module.GetModule(),*F.Target,F.QueryBox,Actual,Hits,Overlaps)));HitParity(Native,Actual);
        const bool Miss=F.World().LineTraceSingleByChannel(Native,FVector(-200,2000,0),FVector(200,2000,0),ECC_Visibility);ASSERT_THAT(IsFalse(Miss));ASSERT_THAT(AreEqual(int32(Miss),Invoke(Module.GetModule(),*F.Target,nullptr,Actual,Hits,Overlaps)));HitParity(Native,Actual);
    }
    void SweepSingleHitMissAndStaleOutputMatchNativeWorld()
    {
        FWorldFixture F;F.Create();FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeSweepParity"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.SweepSingleByChannel(H,FVector(-200,Q==nullptr?2000:0,0),FVector(200,Q==nullptr?2000:0,0),FQuat::Identity,ECollisionChannel::ECC_Visibility,FCollisionShape::MakeSphere(20.0f))?1:0;}"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        FHitResult Native,Actual;TArray<FHitResult> Hits;TArray<FOverlapResult> Overlaps;const auto Shape=FCollisionShape::MakeSphere(20.0f);
        const bool Hit=F.World().SweepSingleByChannel(Native,FVector(-200,0,0),FVector(200,0,0),FQuat::Identity,ECC_Visibility,Shape);ASSERT_THAT(IsTrue(Hit));ASSERT_THAT(AreEqual(int32(Hit),Invoke(Module.GetModule(),*F.Target,F.QueryBox,Actual,Hits,Overlaps)));HitParity(Native,Actual);
        const bool Miss=F.World().SweepSingleByChannel(Native,FVector(-200,2000,0),FVector(200,2000,0),FQuat::Identity,ECC_Visibility,Shape);ASSERT_THAT(IsFalse(Miss));ASSERT_THAT(AreEqual(int32(Miss),Invoke(Module.GetModule(),*F.Target,nullptr,Actual,Hits,Overlaps)));HitParity(Native,Actual);
    }
    void MultiTraceArraysAndMissClearingMatchNativeWorld()
    {
        FWorldFixture F;F.Create();FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeMultiParity"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.LineTraceMultiByChannel(HS,FVector(-200,Q==nullptr?2000:0,0),FVector(200,Q==nullptr?2000:0,0),ECollisionChannel::ECC_Visibility)?1:0;}"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        TArray<FHitResult> Native,Actual;FHitResult Single;TArray<FOverlapResult> Overlaps;const bool Hit=F.World().LineTraceMultiByChannel(Native,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility);ASSERT_THAT(IsTrue(Hit));ASSERT_THAT(AreEqual(int32(Hit),Invoke(Module.GetModule(),*F.Target,F.QueryBox,Single,Actual,Overlaps)));HitsParity(Native,Actual);
        const bool Miss=F.World().LineTraceMultiByChannel(Native,FVector(-200,2000,0),FVector(200,2000,0),ECC_Visibility);ASSERT_THAT(IsFalse(Miss));ASSERT_THAT(AreEqual(int32(Miss),Invoke(Module.GetModule(),*F.Target,nullptr,Single,Actual,Overlaps)));HitsParity(Native,Actual);
    }
    void ComponentOverlapArraysAndMissClearingMatchNativeWorld()
    {
        FWorldFixture F;F.Create();FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeOverlapParity"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.ComponentOverlapMultiByChannel(OS,Q,Q==nullptr?FVector(0,2000,0):FVector::ZeroVector,FQuat::Identity,ECollisionChannel::ECC_Visibility)?1:0;}"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        // Keep the component valid for both poses; a second function selects the miss.
        FScopedAngelscriptModule MissModule(*TestRunner,TEXT("ASNativeOverlapMiss"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.ComponentOverlapMultiByChannel(OS,Q,FVector(0,2000,0),FQuat::Identity,ECollisionChannel::ECC_Visibility)?1:0;}"));ASSERT_THAT(IsTrue(MissModule.IsValid()));if(!MissModule.IsValid())return;
        TArray<FOverlapResult> Native,Actual;FHitResult Single;TArray<FHitResult> Hits;const bool Hit=F.World().ComponentOverlapMultiByChannel(Native,F.QueryBox,FVector::ZeroVector,FQuat::Identity,ECC_Visibility);ASSERT_THAT(IsTrue(Hit));ASSERT_THAT(AreEqual(int32(Hit),Invoke(Module.GetModule(),*F.Target,F.QueryBox,Single,Hits,Actual)));OverlapsParity(Native,Actual);
        const bool Miss=F.World().ComponentOverlapMultiByChannel(Native,F.QueryBox,FVector(0,2000,0),FQuat::Identity,ECC_Visibility);ASSERT_THAT(IsFalse(Miss));ASSERT_THAT(AreEqual(int32(Miss),Invoke(MissModule.GetModule(),*F.Target,F.QueryBox,Single,Hits,Actual)));OverlapsParity(Native,Actual);
    }
    void IgnoredActorResponseFilterAndNullComponentResetMatchNativeContracts()
    {
        FWorldFixture F;F.Create();FScopedAngelscriptModule Ignore(*TestRunner,TEXT("ASNativeIgnoreParity"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){FCollisionQueryParams P;P.AddIgnoredActor(Q.GetOwner());return W.LineTraceSingleByChannel(H,FVector(-200,0,0),FVector(200,0,0),ECollisionChannel::ECC_Visibility,P)?1:0;}"));ASSERT_THAT(IsTrue(Ignore.IsValid()));if(!Ignore.IsValid())return;
        FHitResult Native,Actual;TArray<FHitResult> Hits;TArray<FOverlapResult> Overlaps;FCollisionQueryParams Params;Params.AddIgnoredActor(F.Target);const bool Filtered=F.World().LineTraceSingleByChannel(Native,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility,Params);ASSERT_THAT(IsFalse(Filtered));ASSERT_THAT(AreEqual(int32(Filtered),Invoke(Ignore.GetModule(),*F.Target,F.TargetBox,Actual,Hits,Overlaps)));HitParity(Native,Actual);
        FScopedAngelscriptModule Response(*TestRunner,TEXT("ASNativeResponseParity"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){FCollisionResponseParams R(ECollisionResponse::ECR_Ignore);return W.LineTraceSingleByChannel(H,FVector(-200,0,0),FVector(200,0,0),ECollisionChannel::ECC_Visibility,FCollisionQueryParams::DefaultQueryParam,R)?1:0;}"));ASSERT_THAT(IsTrue(Response.IsValid()));if(!Response.IsValid())return;const bool Ignored=F.World().LineTraceSingleByChannel(Native,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility,FCollisionQueryParams::DefaultQueryParam,FCollisionResponseParams(ECR_Ignore));ASSERT_THAT(IsFalse(Ignored));ASSERT_THAT(AreEqual(int32(Ignored),Invoke(Response.GetModule(),*F.Target,F.QueryBox,Actual,Hits,Overlaps)));HitParity(Native,Actual);
        FScopedAngelscriptModule NullComponent(*TestRunner,TEXT("ASNativeNullComponentQuery"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.ComponentSweepMulti(HS,Q,FVector(-200,0,0),FVector(200,0,0),FQuat::Identity,FComponentQueryParams::DefaultComponentQueryParams)?1:0;}"));ASSERT_THAT(IsTrue(NullComponent.IsValid()));if(!NullComponent.IsValid())return;Hits.Add(FHitResult());ASSERT_THAT(AreEqual(0,Invoke(NullComponent.GetModule(),*F.Target,nullptr,Actual,Hits,Overlaps)));ASSERT_THAT(AreEqual(0,Hits.Num()));
    }
    void TwoWorldQueriesUseTheCurrentScopeAndRestoreAmbientContext()
    {
        FWorldFixture A,B;A.Create();B.Create(FVector(1000,0,0));FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeTwoWorldQueries"),TEXT("int Run(UPrimitiveComponent Q,FHitResult& H,TArray<FHitResult>& HS,TArray<FOverlapResult>& OS,UWorld W){return W.LineTraceSingleByChannel(H,FVector(-200,0,0),FVector(200,0,0),ECollisionChannel::ECC_Visibility)?1:0;}"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        UObject* Before=FAngelscriptEngine::TryGetCurrentWorldContextObject();FHitResult HitA,HitB,ExpectedA,ExpectedB;TArray<FHitResult> Hits;TArray<FOverlapResult> Overlaps;
        const bool First=A.World().LineTraceSingleByChannel(ExpectedA,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility),Second=B.World().LineTraceSingleByChannel(ExpectedB,FVector(-200,0,0),FVector(200,0,0),ECC_Visibility);ASSERT_THAT(IsTrue(First));ASSERT_THAT(IsFalse(Second));
        ASSERT_THAT(AreEqual(int32(First),Invoke(Module.GetModule(),*A.Target,A.QueryBox,HitA,Hits,Overlaps)));HitParity(ExpectedA,HitA);ASSERT_THAT(IsTrue(FAngelscriptEngine::TryGetCurrentWorldContextObject()==Before));
        ASSERT_THAT(AreEqual(int32(Second),Invoke(Module.GetModule(),*B.Target,B.QueryBox,HitB,Hits,Overlaps)));HitParity(ExpectedB,HitB);ASSERT_THAT(IsTrue(FAngelscriptEngine::TryGetCurrentWorldContextObject()==Before));
        ASSERT_THAT(AreEqual(int32(First),Invoke(Module.GetModule(),*A.Target,A.QueryBox,HitA,Hits,Overlaps)));HitParity(ExpectedA,HitA);ASSERT_THAT(IsTrue(FAngelscriptEngine::TryGetCurrentWorldContextObject()==Before));
    }
};

TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionContracts.LineSingleHitMissAndStaleOutputMatchNativeWorld", "[Game][NativeWorldCollisionContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 FixtureInstance;
	FixtureInstance.LineSingleHitMissAndStaleOutputMatchNativeWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionContracts.SweepSingleHitMissAndStaleOutputMatchNativeWorld", "[Game][NativeWorldCollisionContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 FixtureInstance;
	FixtureInstance.SweepSingleHitMissAndStaleOutputMatchNativeWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionContracts.MultiTraceArraysAndMissClearingMatchNativeWorld", "[Game][NativeWorldCollisionContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 FixtureInstance;
	FixtureInstance.MultiTraceArraysAndMissClearingMatchNativeWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionContracts.ComponentOverlapArraysAndMissClearingMatchNativeWorld", "[Game][NativeWorldCollisionContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 FixtureInstance;
	FixtureInstance.ComponentOverlapArraysAndMissClearingMatchNativeWorld();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionContracts.IgnoredActorResponseFilterAndNullComponentResetMatchNativeContracts", "[Game][NativeWorldCollisionContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 FixtureInstance;
	FixtureInstance.IgnoredActorResponseFilterAndNullComponentResetMatchNativeContracts();
}
TEST_CASE("AngelscriptBind.Game.NativeWorldCollisionContracts.TwoWorldQueriesUseTheCurrentScopeAndRestoreAmbientContext", "[Game][NativeWorldCollisionContracts]")
{
	FBindFixture_RuntimeNativeWorldCollisionContractTests_NativeWorldCollisionContracts_0 FixtureInstance;
	FixtureInstance.TwoWorldQueriesUseTheCurrentScopeAndRestoreAmbientContext();
}

#endif
