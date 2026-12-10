#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeDeferredReferenceArgumentTests_DeferredReferenceArguments_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void CurrentScriptWrapperInputsConvertForArraysAndMaps()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("DeferredReferenceInputs"), TEXT("DeferredReferenceInputs.as"), TEXT(R"AS(
            UCLASS() class UDeferredItem : UObject {}
            UCLASS() class UDeferredProbe : UObject
            {
                UPROPERTY() TArray<TWeakObjectPtr<UDeferredItem>> WeakValues;
                UPROPERTY() TArray<TSoftObjectPtr<UDeferredItem>> SoftValues;
                UPROPERTY() TMap<FName, TWeakObjectPtr<UDeferredItem>> WeakMap;
                UPROPERTY() TMap<FName, TSoftObjectPtr<UDeferredItem>> SoftMap;
                UFUNCTION() int Probe(UDeferredItem Input)
                {
                    WeakValues.Add(Input); SoftValues.Add(Input);
                    WeakMap.Add(FName("Value"), Input); SoftMap.Add(FName("Value"), Input);
                    TWeakObjectPtr<UDeferredItem> Weak;
                    TSoftObjectPtr<UDeferredItem> Soft;
                    return WeakValues[0].Get() == Input && SoftValues[0].Get() == Input &&
                        WeakMap.Find(FName("Value"), Weak) && Weak.Get() == Input &&
                        SoftMap.Find(FName("Value"), Soft) && Soft.Get() == Input ? 73 : -1;
                }
            }
        )AS"), Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Probe = Runtime.CompiledOwner->FindScriptClass(TEXT("UDeferredProbe"));
        UClass* Item = Runtime.CompiledOwner->FindScriptClass(TEXT("UDeferredItem"));
        ASSERT_THAT(IsNotNull(Probe)); ASSERT_THAT(IsNotNull(Item)); if (!Probe || !Item) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Probe));
        TStrongObjectPtr<UObject> Input(NewObject<UObject>(GetTransientPackage(), Item));
        UFunction* Function = Probe->FindFunctionByName(TEXT("Probe"));
        ASSERT_THAT(IsNotNull(Function)); if (!Function) return;
        FStructOnScope Parameters(Function);
        auto* Argument = FindFProperty<FObjectPropertyBase>(Function, TEXT("Input"));
        auto* Return = CastField<FIntProperty>(Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Argument)); ASSERT_THAT(IsNotNull(Return)); if (!Argument || !Return) return;
        ASSERT_THAT(AreEqual(Item, Argument->PropertyClass.Get()));
        Argument->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Input.Get());
        Instance->ProcessEvent(Function, Parameters.GetStructMemory());
        ASSERT_THAT(AreEqual(73, Return->GetPropertyValue_InContainer(Parameters.GetStructMemory())));
    }

    void OutputReferenceKeepsItsDeclaredWrapperStorage()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("DeferredReferenceOutput"), TEXT("DeferredReferenceOutput.as"), TEXT(R"AS(
            UCLASS() class UDeferredItem : UObject {}
            UCLASS() class UDeferredProbe : UObject
            {
                UPROPERTY() TMap<FName, TWeakObjectPtr<UDeferredItem>> Values;
                UFUNCTION() bool Probe(UDeferredItem Input) { return Values.Find(FName("Value"), Input); }
            }
        )AS"), Observation);
        ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsNotNull(Runtime.CompiledOwner)); if (!Runtime.CompiledOwner) return;
        ASSERT_THAT(IsTrue(Runtime.CompiledOwner->GetDiagnostic().Contains(TEXT("unresolved-member-call:Find"))));
        ASSERT_THAT(IsNull(Runtime.CompiledOwner->FindScriptClass(TEXT("UDeferredProbe"))));
    }

    void ExplicitOnlyOptionalValuesRemainExplicitForArrayInputs()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("DeferredExplicitInput"), TEXT("DeferredExplicitInput.as"), TEXT(R"AS(
            UCLASS() class UDeferredItem : UObject {}
            UCLASS() class UDeferredProbe : UObject
            {
                UFUNCTION() void Probe(UDeferredItem Input)
                {
                    TArray<TOptional<UDeferredItem>> Values;
                    Values.Add(Input);
                }
            }
        )AS"), Observation);
        ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsNotNull(Runtime.CompiledOwner)); if (!Runtime.CompiledOwner) return;
        ASSERT_THAT(IsTrue(Runtime.CompiledOwner->GetDiagnostic().Contains(TEXT("unresolved-member-call:Add"))));
        ASSERT_THAT(IsNull(Runtime.CompiledOwner->FindScriptClass(TEXT("UDeferredProbe"))));
    }
};

TEST_CASE("AngelscriptBind.Bindings.DeferredReferenceArguments.CurrentScriptWrapperInputsConvertForArraysAndMaps", "[Bindings][DeferredReferenceArguments]")
{
	FBindFixture_RuntimeDeferredReferenceArgumentTests_DeferredReferenceArguments_0 FixtureInstance;
	FixtureInstance.CurrentScriptWrapperInputsConvertForArraysAndMaps();
}
TEST_CASE("AngelscriptBind.Bindings.DeferredReferenceArguments.OutputReferenceKeepsItsDeclaredWrapperStorage", "[Bindings][DeferredReferenceArguments]")
{
	FBindFixture_RuntimeDeferredReferenceArgumentTests_DeferredReferenceArguments_0 FixtureInstance;
	FixtureInstance.OutputReferenceKeepsItsDeclaredWrapperStorage();
}
TEST_CASE("AngelscriptBind.Bindings.DeferredReferenceArguments.ExplicitOnlyOptionalValuesRemainExplicitForArrayInputs", "[Bindings][DeferredReferenceArguments]")
{
	FBindFixture_RuntimeDeferredReferenceArgumentTests_DeferredReferenceArguments_0 FixtureInstance;
	FixtureInstance.ExplicitOnlyOptionalValuesRemainExplicitForArrayInputs();
}

#endif
