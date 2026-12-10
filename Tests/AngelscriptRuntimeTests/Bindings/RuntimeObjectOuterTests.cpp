#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Curves/CurveFloat.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeObjectOuterTests_ObjectOuter_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void VerifyImmediateOuter(bool ThroughConstParameter)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const FString Source = TEXT(R"AS(
            UCLASS()
            class UOuterProbe : UObject
            {
                UFUNCTION()
                UObject ReadSelfOuter() const { return GetOuter(); }

                UFUNCTION()
                UObject ReadParameterOuter(const UObject Value) { return Value.GetOuter(); }
            }
        )AS");
        FCompileObservation Observation;
        const bool Compiled = Runtime.Compile(TEXT("ObjectOuterProbe"), TEXT("ObjectOuterProbe.as"), Source, Observation);
        ASSERT_THAT(IsTrue(Compiled, Runtime.CompiledOwner ? *Runtime.CompiledOwner->GetDiagnostic() : TEXT("Missing Runtime")));
        if (!Compiled) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UOuterProbe"));
        ASSERT_THAT(IsNotNull(Class));
        if (!Class) return;
        TStrongObjectPtr<UCurveFloat> Root(NewObject<UCurveFloat>());
        TStrongObjectPtr<UCurveFloat> Middle(NewObject<UCurveFloat>(Root.Get()));
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(Middle.Get(), Class));
        ASSERT_THAT(IsNotNull(Instance.Get()));
        if (!Instance) return;
        UFunction* Function = Class->FindFunctionByName(ThroughConstParameter ? TEXT("ReadParameterOuter") : TEXT("ReadSelfOuter"));
        ASSERT_THAT(IsNotNull(Function));
        if (!Function) return;
        FStructOnScope Parameters(Function);
        if (ThroughConstParameter)
        {
            auto* Input = FindFProperty<FObjectPropertyBase>(Function, TEXT("Value"));
            ASSERT_THAT(IsNotNull(Input));
            if (!Input) return;
            Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Instance.Get());
        }
        auto* Return = CastField<FObjectPropertyBase>(Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Return));
        if (!Return) return;
        Instance->ProcessEvent(Function, Parameters.GetStructMemory());
        UObject* Actual = Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Middle.Get()), Actual));
        ASSERT_THAT(IsTrue(Actual != Root.Get()));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Root.Get()), Actual->GetOuter()));
    }

    void InheritedConstGetterReturnsTheImmediateOwner()
    {
        VerifyImmediateOuter(false);
    }

    void ConstNativeParameterKeepsItsObjectOuter()
    {
        VerifyImmediateOuter(true);
    }
};

TEST_CASE("AngelscriptBind.Bindings.ObjectOuter.InheritedConstGetterReturnsTheImmediateOwner", "[Bindings][ObjectOuter]")
{
	FBindFixture_RuntimeObjectOuterTests_ObjectOuter_0 FixtureInstance;
	FixtureInstance.InheritedConstGetterReturnsTheImmediateOwner();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectOuter.ConstNativeParameterKeepsItsObjectOuter", "[Bindings][ObjectOuter]")
{
	FBindFixture_RuntimeObjectOuterTests_ObjectOuter_0 FixtureInstance;
	FixtureInstance.ConstNativeParameterKeepsItsObjectOuter();
}


#endif
