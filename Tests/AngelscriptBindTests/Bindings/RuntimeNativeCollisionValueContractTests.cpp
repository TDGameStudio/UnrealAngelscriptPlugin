#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "CollisionShape.h"
#include "Components/BoxComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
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

    class FNativeCollisionResultInvoker
    {
        FAutomationTestBase& Test;
        FAngelscriptEngine* Owner=nullptr;
        asIScriptContext* Context=nullptr;
        asUINT NextArg=0;
        bool Valid=false;
    public:
        FNativeCollisionResultInvoker(FAutomationTestBase& InTest,asIScriptModule& Module,const TCHAR* Declaration):Test(InTest)
        {
            auto& SDK=*Module.GetEngine();Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);
            if(!Test.TestNotNull(TEXT("Owning native collision-result Runtime SDK"),Owner))return;
            asIScriptFunction* Function=nullptr;
            for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
            {
                auto* Candidate=Module.GetFunctionByIndex(Index);
                if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"PopulateCollisionResults")==0)
                {if(!Test.TestNull(TEXT("Unique collision-result function"),Function))return;Function=Candidate;}
            }
            if(!Test.TestNotNull(Declaration,Function) || !Test.TestEqual(TEXT("Four original collision-result parameters"),Function->GetParamCount(),asUINT(4)) || !Test.TestEqual(TEXT("Original int32 mismatch mask return"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)))return;
            const ANSICHAR* Types[]={"FHitResult","FOverlapResult","AActor","UPrimitiveComponent"};
            for(asUINT Index=0;Index<4;++Index)
            {
                int32 TypeId=0;asDWORD Flags=0;
                if(!Test.TestTrue(TEXT("Original collision-result parameter metadata"),Function->GetParam(Index,&TypeId,&Flags)>=0))return;
                auto* Info=SDK.GetTypeInfoById(TypeId);
                if(!Test.TestNotNull(TEXT("Native collision-result parameter type"),Info) || !Test.TestTrue(TEXT("Exact native collision-result parameter identity"),FCStringAnsi::Strcmp(Info->GetName(),Types[Index])==0) || !Test.TestTrue(TEXT("Two mutable native references then two UObject values"),Index<2?(Flags&asTM_INOUTREF)==asTM_INOUTREF:!(Flags&asTM_INOUTREF)))return;
            }
            FAngelscriptEngineScope Scope(*Owner);Context=SDK.CreateContext();
            if(Test.TestNotNull(TEXT("Create native collision-result context"),Context))Valid=Test.TestEqual(TEXT("Prepare original collision-result function"),Context->Prepare(Function),int32(asSUCCESS));
        }
        ~FNativeCollisionResultInvoker(){if(Context){FAngelscriptEngineScope Scope(*Owner);Context->Release();}}
        FNativeCollisionResultInvoker(const FNativeCollisionResultInvoker&)=delete;
        FNativeCollisionResultInvoker& operator=(const FNativeCollisionResultInvoker&)=delete;
        bool IsValid()const{return Valid;}
        template<typename T> void AddArgRef(T& Value)
        {
            if(!Valid)return;FAngelscriptEngineScope Scope(*Owner);
            Valid=Test.TestTrue(TEXT("Only first two parameters accept native references"),NextArg<2) && Test.TestEqual(TEXT("Borrow original native collision result"),Context->SetArgAddress(NextArg++,&Value),int32(asSUCCESS));
        }
        void AddArgObject(UObject* Value)
        {
            if(!Valid)return;FAngelscriptEngineScope Scope(*Owner);
            Valid=Test.TestTrue(TEXT("Only final two parameters accept original UObject inputs"),NextArg>=2 && NextArg<4) && Test.TestEqual(TEXT("Set original collision-result object"),Context->SetArgObject(NextArg++,Value),int32(asSUCCESS));
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);if(!Valid || !Test.TestEqual(TEXT("Supply all four original collision-result arguments"),NextArg,asUINT(4)))return Fallback;
            FAngelscriptEngineScope Scope(*Owner);
            if(!Test.TestEqual(TEXT("Execute original collision-result script"),Context->Execute(),int32(asEXECUTION_FINISHED)))return Fallback;
            return static_cast<T>(Context->GetReturnDWord());
        }
    };

    struct FObjectFixture
    {
        TStrongObjectPtr<AActor> Actor;
        TStrongObjectPtr<UBoxComponent> Component;
        bool Create(FAutomationTestBase& Test)
        {
            Actor.Reset(NewObject<AActor>(GetTransientPackage()));
            if(!Test.TestNotNull(TEXT("Native collision control transient actor"),Actor.Get()))return false;
            Component.Reset(NewObject<UBoxComponent>(Actor.Get()));
            return Test.TestNotNull(TEXT("Native collision control transient component"),Component.Get());
        }
    };
    static FString VectorLiteral(const FVector& V)
    {return FString::Printf(TEXT("FVector(%.17g,%.17g,%.17g)"),V.X,V.Y,V.Z);}
    void ExpectRun(const FString& Source)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeCollisionShapeContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native collision shape contract"),1)));
    }
    void Invoke(const FString& Source,FHitResult& Hit,FOverlapResult& Overlap,FObjectFixture& Objects)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeCollisionResultContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;
        FNativeCollisionResultInvoker Call(*TestRunner,Module.GetModule(),TEXT("int PopulateCollisionResults(FHitResult&,FOverlapResult&,AActor,UPrimitiveComponent)"));
        ASSERT_THAT(IsTrue(Call.IsValid()));if(!Call.IsValid())return;
        Call.AddArgRef(Hit);Call.AddArgRef(Overlap);Call.AddArgObject(Objects.Actor.Get());Call.AddArgObject(Objects.Component.Get());
        ASSERT_THAT(AreEqual(1,Call.CallAndReturn<int32>(INDEX_NONE)));
    }
public:
    void ShapeKindsFactoriesAndQueriesMatchNativeExtentsAndMinima()
    {
        const FCollisionShape Native[]={FCollisionShape(),FCollisionShape::MakeBox(FVector(10.25,20.5,30.75)),FCollisionShape::MakeSphere(15.25f),FCollisionShape::MakeCapsule(7.5f,12.25f),FCollisionShape::MakeCapsule(14.0f,7.0f)};
        const TCHAR* Expressions[]={TEXT("FCollisionShape()"),TEXT("FCollisionShape::MakeBox(FVector(10.25,20.5,30.75))"),TEXT("FCollisionShape::MakeSphere(15.25f)"),TEXT("FCollisionShape::MakeCapsule(7.5f,12.25f)"),TEXT("FCollisionShape::MakeCapsule(14.0f,7.0f)")};
        FString Source=TEXT("int Run(){");
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Native);++Index)
        {
            const auto& Value=Native[Index];
            Source+=FString::Printf(TEXT("{FCollisionShape S=%s;if(int(S.ShapeType)!=%d || !S.GetExtent().Equals(%s,0.000001) || S.IsNearlyZero()!=%s) return -1;"),Expressions[Index],int32(Value.ShapeType),*VectorLiteral(Value.GetExtent()),Value.IsNearlyZero()?TEXT("true"):TEXT("false"));
            if(Value.IsBox())Source+=FString::Printf(TEXT("if(!S.IsBox() || !S.GetBox().Equals(%s,0.000001)) return -2;"),*VectorLiteral(Value.GetBox()));
            if(Value.IsSphere())Source+=FString::Printf(TEXT("if(!S.IsSphere() || S.GetSphereRadius()!=float32(%.17g)) return -3;"),double(Value.GetSphereRadius()));
            if(Value.IsCapsule())Source+=FString::Printf(TEXT("if(!S.IsCapsule() || S.GetCapsuleRadius()!=float32(%.17g) || S.GetCapsuleHalfHeight()!=float32(%.17g) || S.GetCapsuleAxisHalfLength()!=float32(%.17g)) return -4;"),double(Value.GetCapsuleRadius()),double(Value.GetCapsuleHalfHeight()),double(Value.GetCapsuleAxisHalfLength()));
            Source+=TEXT("}");
        }
        Source+=FString::Printf(TEXT("return FCollisionShape::MinBoxExtent()==float32(%.17g) && FCollisionShape::MinSphereRadius()==float32(%.17g) && FCollisionShape::MinCapsuleRadius()==float32(%.17g) && FCollisionShape::MinCapsuleAxisHalfHeight()==float32(%.17g)?1:0;}"),double(FCollisionShape::MinBoxExtent()),double(FCollisionShape::MinSphereRadius()),double(FCollisionShape::MinCapsuleRadius()),double(FCollisionShape::MinCapsuleAxisHalfHeight()));
        ExpectRun(Source);
    }
    void ShapeCopiesAndArrayElementsKeepIndependentKindsAndValues()
    {
        FCollisionShape NativeCapsule;NativeCapsule.SetCapsule(FVector3f(7.0f,8.0f,9.0f));
        FString Source=TEXT(R"AS(
            FCollisionShape Make(){return FCollisionShape::MakeBox(FVector3f(2.0f,3.0f,4.0f));}
            int Run(){FCollisionShape Original=Make();FCollisionShape Copy=Original;TArray<FCollisionShape> Values;Values.Add(Original);Copy.SetSphere(5.0f);Values[0].SetCapsule(FVector3f(7.0f,8.0f,9.0f));
                return Original.IsBox() && Original.GetBox()==FVector(2,3,4) && Copy.IsSphere() && Copy.GetSphereRadius()==5.0f && Values.Num()==1 && Values[0].IsCapsule() && Values[0].GetCapsuleRadius()==float32(__NATIVE_CAPSULE_RADIUS__) && Values[0].GetCapsuleHalfHeight()==9.0f?1:0;}
        )AS");
        Source.ReplaceInline(TEXT("__NATIVE_CAPSULE_RADIUS__"),*FString::Printf(TEXT("%.17g"),double(NativeCapsule.GetCapsuleRadius())),ESearchCase::CaseSensitive);
        ExpectRun(Source);
    }
    void TraceAndContactConstructorsMatchNativeValuesAndObjectIdentity()
    {
        FObjectFixture Objects;ASSERT_THAT(IsTrue(Objects.Create(*TestRunner)));
        const FVector Start(-2,1,0),End(3,4,5),Location(6,7,8),Normal(0,0,1);
        const FHitResult NativeTrace(Start,End),Expected(Objects.Actor.Get(),Objects.Component.Get(),Location,Normal);
        FHitResult Hit;FOverlapResult Overlap;
        const FString Source=FString::Printf(TEXT("int PopulateCollisionResults(FHitResult& H,FOverlapResult& O,AActor A,UPrimitiveComponent C){FHitResult Trace(%s,%s);if(Trace.Time!=float32(%.17g) || Trace.Distance!=float32(%.17g) || Trace.TraceStart!=%s || Trace.TraceEnd!=%s) return -1;H=FHitResult(A,C,%s,%s);return H.GetActor()==A && H.GetComponent()==C && H.Location==%s && H.ImpactPoint==%s && H.Normal==%s && H.ImpactNormal==%s?1:0;}"),*VectorLiteral(Start),*VectorLiteral(End),double(NativeTrace.Time),double(NativeTrace.Distance),*VectorLiteral(NativeTrace.TraceStart),*VectorLiteral(NativeTrace.TraceEnd),*VectorLiteral(Location),*VectorLiteral(Normal),*VectorLiteral(Expected.Location),*VectorLiteral(Expected.ImpactPoint),*VectorLiteral(Expected.Normal),*VectorLiteral(Expected.ImpactNormal));
        Invoke(Source,Hit,Overlap,Objects);
        ASSERT_THAT(IsTrue(Hit.GetActor()==Expected.GetActor()));ASSERT_THAT(IsTrue(Hit.GetComponent()==Expected.GetComponent()));
        ASSERT_THAT(IsTrue(Hit.Location==Expected.Location));ASSERT_THAT(IsTrue(Hit.ImpactPoint==Expected.ImpactPoint));ASSERT_THAT(IsTrue(Hit.Normal==Expected.Normal));ASSERT_THAT(IsTrue(Hit.ImpactNormal==Expected.ImpactNormal));
        ASSERT_THAT(IsTrue(Expected.Time==Hit.Time));ASSERT_THAT(IsTrue(Expected.Distance==Hit.Distance));
    }
    void ScalarVectorNameWritesAndBothBitFlagsReachNativeStorage()
    {
        FObjectFixture Objects;ASSERT_THAT(IsTrue(Objects.Create(*TestRunner)));FHitResult Hit;FOverlapResult Overlap;
        Invoke(TEXT(R"AS(
            int PopulateCollisionResults(FHitResult& H,FOverlapResult& O,AActor A,UPrimitiveComponent C){
                H.FaceIndex=2147483647;H.ElementIndex=uint8(255);H.Item=17;H.MyItem=-31;H.PenetrationDepth=0.25f;H.Distance=12.5f;H.Time=0.75f;
                H.TraceStart=FVector(1,2,3);H.TraceEnd=FVector(4,5,6);H.ImpactPoint=FVector(7,8,9);H.ImpactNormal=FVector(0,0,1);H.Location=FVector(10,11,12);H.Normal=FVector(1,0,0);H.BoneName=FName("Bone_7");H.MyBoneName=FName("Mine_9");
                H.SetBlockingHit(true);H.SetbStartPenetrating(true);if(!H.GetbBlockingHit() || !H.GetbStartPenetrating())return -1;
                H.SetbBlockingHit(false);if(H.GetbBlockingHit() || !H.GetbStartPenetrating())return -2;
                H.SetbStartPenetrating(false);return !H.GetbBlockingHit() && !H.GetbStartPenetrating()?1:0;}
        )AS"),Hit,Overlap,Objects);
        ASSERT_THAT(AreEqual(MAX_int32,Hit.FaceIndex));ASSERT_THAT(AreEqual(uint8(255),Hit.ElementIndex));ASSERT_THAT(AreEqual(17,Hit.Item));ASSERT_THAT(AreEqual(-31,Hit.MyItem));
        ASSERT_THAT(IsTrue(0.25f==Hit.PenetrationDepth));ASSERT_THAT(IsTrue(12.5f==Hit.Distance));ASSERT_THAT(IsTrue(0.75f==Hit.Time));
        ASSERT_THAT(IsTrue(Hit.TraceStart==FVector(1,2,3)));ASSERT_THAT(IsTrue(Hit.TraceEnd==FVector(4,5,6)));ASSERT_THAT(IsTrue(Hit.ImpactPoint==FVector(7,8,9)));ASSERT_THAT(IsTrue(Hit.ImpactNormal==FVector(0,0,1)));ASSERT_THAT(IsTrue(Hit.Location==FVector(10,11,12)));ASSERT_THAT(IsTrue(Hit.Normal==FVector(1,0,0)));
        ASSERT_THAT(AreEqual(FName(TEXT("Bone_7")),Hit.BoneName));ASSERT_THAT(AreEqual(FName(TEXT("Mine_9")),Hit.MyBoneName));ASSERT_THAT(IsFalse(Hit.bBlockingHit));ASSERT_THAT(IsFalse(Hit.bStartPenetrating));
    }
    void ResetMatchesNativeDefaultsAndPreservesTraceAndIndependentCopy()
    {
        FObjectFixture Objects;ASSERT_THAT(IsTrue(Objects.Create(*TestRunner)));
        FHitResult Hit(Objects.Actor.Get(),Objects.Component.Get(),FVector(6,7,8),FVector(0,0,1));Hit.TraceStart=FVector(-2,1,0);Hit.TraceEnd=FVector(3,4,5);Hit.FaceIndex=37;Hit.Item=17;Hit.MyItem=31;Hit.Distance=12.5f;Hit.Time=0.75f;Hit.PenetrationDepth=0.25f;Hit.BoneName=TEXT("Before");Hit.bBlockingHit=true;Hit.bStartPenetrating=true;
        FHitResult Expected=Hit;Expected.Reset();FOverlapResult Overlap;
        const FString Source=FString::Printf(TEXT("int PopulateCollisionResults(FHitResult& H,FOverlapResult& O,AActor A,UPrimitiveComponent C){FHitResult Copy=H;H.Reset();return Copy.GetActor()==A && Copy.GetComponent()==C && Copy.FaceIndex==37 && Copy.Distance==12.5f && Copy.GetbBlockingHit() && Copy.GetbStartPenetrating() && H.Time==float32(%.17g) && H.Distance==float32(%.17g) && H.TraceStart==%s && H.TraceEnd==%s && H.GetActor()==nullptr && H.GetComponent()==nullptr?1:0;}"),double(Expected.Time),double(Expected.Distance),*VectorLiteral(Expected.TraceStart),*VectorLiteral(Expected.TraceEnd));
        Invoke(Source,Hit,Overlap,Objects);
        ASSERT_THAT(IsTrue(Expected.Time==Hit.Time));ASSERT_THAT(IsTrue(Expected.Distance==Hit.Distance));ASSERT_THAT(IsTrue(Expected.PenetrationDepth==Hit.PenetrationDepth));ASSERT_THAT(AreEqual(Expected.FaceIndex,Hit.FaceIndex));ASSERT_THAT(AreEqual(Expected.Item,Hit.Item));ASSERT_THAT(AreEqual(Expected.MyItem,Hit.MyItem));
        ASSERT_THAT(IsTrue(Hit.TraceStart==Expected.TraceStart));ASSERT_THAT(IsTrue(Hit.TraceEnd==Expected.TraceEnd));ASSERT_THAT(AreEqual(Expected.BoneName,Hit.BoneName));ASSERT_THAT(IsNull(Hit.GetActor()));ASSERT_THAT(IsNull(Hit.GetComponent()));ASSERT_THAT(IsFalse(Hit.bBlockingHit));ASSERT_THAT(IsFalse(Hit.bStartPenetrating));
    }
    void OverlapNullResetAndCopiesKeepActorComponentAndFlagsIndependent()
    {
        FObjectFixture Objects;ASSERT_THAT(IsTrue(Objects.Create(*TestRunner)));FHitResult Hit;FOverlapResult Overlap;
        Invoke(TEXT(R"AS(
            int PopulateCollisionResults(FHitResult& H,FOverlapResult& O,AActor A,UPrimitiveComponent C){
                O.ItemIndex=-23;O.SetActor(A);O.SetComponent(C);O.SetBlockingHit(true);FOverlapResult Copy=O;TArray<FOverlapResult> Values;Values.Add(Copy);
                O.SetActor(nullptr);O.SetComponent(nullptr);O.SetBlockingHit(false);O.ItemIndex=91;Values[0].ItemIndex=52;
                return O.GetActor()==nullptr && O.GetComponent()==nullptr && !O.GetbBlockingHit() && Copy.GetActor()==A && Copy.GetComponent()==C && Copy.GetbBlockingHit() && Copy.ItemIndex==-23 && Values.Num()==1 && Values[0].GetActor()==A && Values[0].GetComponent()==C && Values[0].GetbBlockingHit() && Values[0].ItemIndex==52?1:0;}
        )AS"),Hit,Overlap,Objects);
        ASSERT_THAT(AreEqual(91,Overlap.ItemIndex));ASSERT_THAT(IsNull(Overlap.GetActor()));ASSERT_THAT(IsNull(Overlap.GetComponent()));ASSERT_THAT(IsFalse(Overlap.bBlockingHit));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeCollisionValueContracts.ShapeKindsFactoriesAndQueriesMatchNativeExtentsAndMinima", "[Bindings][NativeCollisionValueContracts]")
{
	FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 FixtureInstance;
	FixtureInstance.ShapeKindsFactoriesAndQueriesMatchNativeExtentsAndMinima();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionValueContracts.ShapeCopiesAndArrayElementsKeepIndependentKindsAndValues", "[Bindings][NativeCollisionValueContracts]")
{
	FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 FixtureInstance;
	FixtureInstance.ShapeCopiesAndArrayElementsKeepIndependentKindsAndValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionValueContracts.TraceAndContactConstructorsMatchNativeValuesAndObjectIdentity", "[Bindings][NativeCollisionValueContracts]")
{
	FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 FixtureInstance;
	FixtureInstance.TraceAndContactConstructorsMatchNativeValuesAndObjectIdentity();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionValueContracts.ScalarVectorNameWritesAndBothBitFlagsReachNativeStorage", "[Bindings][NativeCollisionValueContracts]")
{
	FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 FixtureInstance;
	FixtureInstance.ScalarVectorNameWritesAndBothBitFlagsReachNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionValueContracts.ResetMatchesNativeDefaultsAndPreservesTraceAndIndependentCopy", "[Bindings][NativeCollisionValueContracts]")
{
	FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 FixtureInstance;
	FixtureInstance.ResetMatchesNativeDefaultsAndPreservesTraceAndIndependentCopy();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCollisionValueContracts.OverlapNullResetAndCopiesKeepActorComponentAndFlagsIndependent", "[Bindings][NativeCollisionValueContracts]")
{
	FBindFixture_RuntimeNativeCollisionValueContractTests_NativeCollisionValueContracts_0 FixtureInstance;
	FixtureInstance.OverlapNullResetAndCopiesKeepActorComponentAndFlagsIndependent();
}

#endif
