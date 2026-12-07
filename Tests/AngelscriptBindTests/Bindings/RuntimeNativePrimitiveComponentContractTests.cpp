#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
namespace NativePrimitiveControlHelpers
{
    struct FBoxFixture
    {
        TStrongObjectPtr<AActor> Actor;
        UBoxComponent* Box=nullptr;
        bool Create(FAutomationTestBase& Test)
        {
            Actor.Reset(NewObject<AActor>(GetTransientPackage()));
            if(!Test.TestNotNull(TEXT("Native primitive control actor"),Actor.Get()))return false;
            Box=NewObject<UBoxComponent>(Actor.Get());
            if(!Test.TestNotNull(TEXT("Native primitive control box"),Box))return false;
            Actor->AddInstanceComponent(Box);Actor->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(10.0,20.0,30.0));Box->SetRelativeLocation(FVector(100.0,50.0,25.0));Box->bSelectable=false;Box->SetLightmapType(ELightmapType::Default);Update();return true;
        }
        void Update(){Box->UpdateComponentToWorld();Box->UpdateBounds();}
        ~FBoxFixture(){if(Box)Box->MarkAsGarbage();if(Actor.Get())Actor->MarkAsGarbage();}
    };
}
struct FBindFixture_RuntimeNativePrimitiveComponentContractTests_NativePrimitiveComponentContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static FString VectorLiteral(const FVector& Value)
    {return FString::Printf(TEXT("FVector(%.17g,%.17g,%.17g)"),Value.X,Value.Y,Value.Z);}
    void Invoke(asIScriptModule& Module,UPrimitiveComponent* First,UPrimitiveComponent* Second)
    {
        auto& SDK=*Module.GetEngine();auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(&SDK);ASSERT_THAT(IsNotNull(Owner));
        asIScriptFunction* Function=nullptr;for(asUINT Index=0;Index<Module.GetFunctionCount();++Index){auto* Candidate=Module.GetFunctionByIndex(Index);if(Candidate && FCStringAnsi::Strcmp(Candidate->GetName(),"Run")==0)Function=Candidate;}
        ASSERT_THAT(IsNotNull(Function));ASSERT_THAT(AreEqual(asUINT(2),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),Function->GetReturnTypeId()));
        for(asUINT Index=0;Index<2;++Index){int32 Id=0;asDWORD Flags=0;ASSERT_THAT(IsTrue(Function->GetParam(Index,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF)));auto* Info=SDK.GetTypeInfoById(Id);ASSERT_THAT(IsNotNull(Info));ASSERT_THAT(IsTrue(FCStringAnsi::Strcmp(Info->GetName(),"UPrimitiveComponent")==0));}
        FAngelscriptEngineScope Scope(*Owner,First);asIScriptContext* Context=SDK.CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(0,First)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgObject(1,Second)));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));
    }
    void CheckBounds(bool Transformed)
    {
        NativePrimitiveControlHelpers::FBoxFixture Fixture;ASSERT_THAT(IsTrue(Fixture.Create(*TestRunner)));
        if(Transformed){Fixture.Box->SetRelativeLocation(FVector(-17.0,83.0,5.0));Fixture.Box->SetRelativeRotation(FRotator(13.0,37.0,21.0));Fixture.Box->SetRelativeScale3D(FVector(2.0,0.5,3.0));Fixture.Update();}
        const FVector Collision=Fixture.Box->GetCollisionShape().GetExtent(),Origin=Fixture.Box->Bounds.Origin,Extent=Fixture.Box->Bounds.BoxExtent;const double Radius=Fixture.Box->Bounds.SphereRadius;
        FString Source=TEXT("int Run(UPrimitiveComponent First,UPrimitiveComponent Second) { return First.GetBoundingBoxExtents().Equals(__COLLISION__,0.000001) && First.GetBoundsOrigin().Equals(__ORIGIN__,0.000001) && First.GetBoundsExtent().Equals(__EXTENT__,0.000001) && FMath::IsNearlyEqual(First.GetBoundsRadius(),__RADIUS__,0.000001)?1:0; }");
        Source.ReplaceInline(TEXT("__COLLISION__"),*VectorLiteral(Collision),ESearchCase::CaseSensitive);Source.ReplaceInline(TEXT("__ORIGIN__"),*VectorLiteral(Origin),ESearchCase::CaseSensitive);Source.ReplaceInline(TEXT("__EXTENT__"),*VectorLiteral(Extent),ESearchCase::CaseSensitive);Source.ReplaceInline(TEXT("__RADIUS__"),*FString::Printf(TEXT("%.17g"),Radius),ESearchCase::CaseSensitive);
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASPrimitiveNativeBounds"),Source);ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;Invoke(Module.GetModule(),Fixture.Box,nullptr);
    }
public:
    void DefaultCollisionAndBoundsMatchEveryNativeValue()
    {CheckBounds(false);}
    void TranslatedRotatedAndNonuniformBoundsMatchNativeValues()
    {CheckBounds(true);}
    void ReturnedBoundsVectorsAreIndependentValueCopies()
    {
        NativePrimitiveControlHelpers::FBoxFixture Fixture;ASSERT_THAT(IsTrue(Fixture.Create(*TestRunner)));const FVector Before=Fixture.Box->Bounds.BoxExtent;
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASPrimitiveBoundsCopies"),TEXT("int Run(UPrimitiveComponent First,UPrimitiveComponent Second) { FVector Before=First.GetBoundsExtent(); FVector Copy=First.GetBoundsExtent(); Copy.X+=123.0; FVector Origin=First.GetBoundsOrigin(); Origin.Y-=77.0; return Copy.X!=Before.X && First.GetBoundsExtent()==Before && First.GetBoundsOrigin()!=Origin?1:0; }"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;Invoke(Module.GetModule(),Fixture.Box,nullptr);ASSERT_THAT(IsTrue(Fixture.Box->Bounds.BoxExtent==Before));
    }
    void SelectableTogglesAreImmediateAndComponentLocal()
    {
        NativePrimitiveControlHelpers::FBoxFixture First,Second;ASSERT_THAT(IsTrue(First.Create(*TestRunner)));ASSERT_THAT(IsTrue(Second.Create(*TestRunner)));
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASPrimitiveSelectable"),TEXT("int Run(UPrimitiveComponent First,UPrimitiveComponent Second) { if(First.GetbSelectable() || Second.GetbSelectable()) return -1; First.SetbSelectable(true); if(!First.GetbSelectable() || Second.GetbSelectable()) return -2; First.SetbSelectable(false); Second.SetbSelectable(true); return !First.GetbSelectable() && Second.GetbSelectable()?1:0; }"));ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;Invoke(Module.GetModule(),First.Box,Second.Box);ASSERT_THAT(IsFalse(First.Box->bSelectable));ASSERT_THAT(IsTrue(Second.Box->bSelectable));
    }
    void LightmapEnumWritesPreserveNativeModesAndOtherComponents()
    {
        NativePrimitiveControlHelpers::FBoxFixture First,Second;ASSERT_THAT(IsTrue(First.Create(*TestRunner)));ASSERT_THAT(IsTrue(Second.Create(*TestRunner)));
        const ELightmapType Modes[]={ELightmapType::ForceSurface,ELightmapType::ForceVolumetric,ELightmapType::Default};const TCHAR* Names[]={TEXT("ForceSurface"),TEXT("ForceVolumetric"),TEXT("Default")};
        for(int32 Index=0;Index<3;++Index)
        {
            const FString Source=FString::Printf(TEXT("int Run(UPrimitiveComponent First,UPrimitiveComponent Second) { First.SetLightmapType(ELightmapType::%s); return 1; }"),Names[Index]);
            FScopedAngelscriptModule Module(*TestRunner,TEXT("ASPrimitiveLightmap"),Source);ASSERT_THAT(IsTrue(Module.IsValid()));if(!Module.IsValid())return;Invoke(Module.GetModule(),First.Box,Second.Box);ASSERT_THAT(AreEqual(Modes[Index],First.Box->GetLightmapType()));ASSERT_THAT(AreEqual(ELightmapType::Default,Second.Box->GetLightmapType()));
        }
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativePrimitiveComponentContracts.DefaultCollisionAndBoundsMatchEveryNativeValue", "[Bindings][NativePrimitiveComponentContracts]")
{
	FBindFixture_RuntimeNativePrimitiveComponentContractTests_NativePrimitiveComponentContracts_0 FixtureInstance;
	FixtureInstance.DefaultCollisionAndBoundsMatchEveryNativeValue();
}
TEST_CASE("AngelscriptBind.Bindings.NativePrimitiveComponentContracts.TranslatedRotatedAndNonuniformBoundsMatchNativeValues", "[Bindings][NativePrimitiveComponentContracts]")
{
	FBindFixture_RuntimeNativePrimitiveComponentContractTests_NativePrimitiveComponentContracts_0 FixtureInstance;
	FixtureInstance.TranslatedRotatedAndNonuniformBoundsMatchNativeValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativePrimitiveComponentContracts.ReturnedBoundsVectorsAreIndependentValueCopies", "[Bindings][NativePrimitiveComponentContracts]")
{
	FBindFixture_RuntimeNativePrimitiveComponentContractTests_NativePrimitiveComponentContracts_0 FixtureInstance;
	FixtureInstance.ReturnedBoundsVectorsAreIndependentValueCopies();
}
TEST_CASE("AngelscriptBind.Bindings.NativePrimitiveComponentContracts.SelectableTogglesAreImmediateAndComponentLocal", "[Bindings][NativePrimitiveComponentContracts]")
{
	FBindFixture_RuntimeNativePrimitiveComponentContractTests_NativePrimitiveComponentContracts_0 FixtureInstance;
	FixtureInstance.SelectableTogglesAreImmediateAndComponentLocal();
}
TEST_CASE("AngelscriptBind.Bindings.NativePrimitiveComponentContracts.LightmapEnumWritesPreserveNativeModesAndOtherComponents", "[Bindings][NativePrimitiveComponentContracts]")
{
	FBindFixture_RuntimeNativePrimitiveComponentContractTests_NativePrimitiveComponentContracts_0 FixtureInstance;
	FixtureInstance.LightmapEnumWritesPreserveNativeModesAndOtherComponents();
}

#endif
