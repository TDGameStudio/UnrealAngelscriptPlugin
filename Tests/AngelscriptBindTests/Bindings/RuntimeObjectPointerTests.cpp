#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Curves/CurveFloat.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeObjectPointerTests_ObjectPointer_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    static UObject* CallObject(UObject* Target, const TCHAR* Name, UObject* Input = nullptr)
    {
        UFunction* Function = Target->FindFunction(Name);
        if (!Function) return nullptr;
        FStructOnScope Parameters(Function);
        if (auto* Field = FindFProperty<FObjectPropertyBase>(Function, TEXT("Input")))
            Field->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Input);
        Target->ProcessEvent(Function, Parameters.GetStructMemory());
        auto* Return = CastField<FObjectPropertyBase>(Function->GetReturnProperty());
        return Return ? Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory()) : nullptr;
    }

    bool Compile(FRuntimeLiteralFixture& Runtime, const FString& Source)
    {
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("ObjectPointerProbe"), TEXT("ObjectPointerProbe.as"), Source, Observation);
        return TestRunner->TestTrue(TEXT("Actual object-pointer source must publish"), Ready);
    }

    void NativePointerCopiesConvertAndResetIndependently()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, TEXT(R"AS(
            UCLASS() class UPointerProbe : UObject
            {
                UFUNCTION() UObject Resolve(UObject Input)
                {
                    TObjectPtr<UObject> First = Input;
                    TObjectPtr<UObject> Copy = First;
                    First = nullptr;
                    UObject Converted = Copy;
                    return Copy.Get() == Input && Converted == Input && First.Get() == nullptr ? Converted : nullptr;
                }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UPointerProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UCurveFloat> Input(NewObject<UCurveFloat>());
        UObject* Resolved = CallObject(Instance.Get(), TEXT("Resolve"), Input.Get());
        // Compare addresses without CQTest dereferencing a potentially corrupt
        // result while formatting the failure.
        ASSERT_THAT(AreEqual(reinterpret_cast<UPTRINT>(Input.Get()), reinterpret_cast<UPTRINT>(Resolved)));
    }

    void ScriptSubtypePropertyPreservesItsClassAndValue()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, TEXT(R"AS(
            UCLASS() class UPointerItem : UObject { UPROPERTY() int Value = 71; }
            UCLASS() class UPointerHolder : UObject
            {
                UPROPERTY() TObjectPtr<UPointerItem> Selected;
                UFUNCTION() void Store(UPointerItem Input) { Selected = Input; }
                UFUNCTION() UPointerItem Read() { return Selected.Get(); }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Holder = Runtime.CompiledOwner->FindScriptClass(TEXT("UPointerHolder"));
        UClass* Item = Runtime.CompiledOwner->FindScriptClass(TEXT("UPointerItem"));
        ASSERT_THAT(IsNotNull(Holder)); ASSERT_THAT(IsNotNull(Item)); if (!Holder || !Item) return;
        auto* Property = FindFProperty<FObjectPropertyBase>(Holder, TEXT("Selected"));
        ASSERT_THAT(IsNotNull(Property)); if (!Property) return;
        ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_TObjectPtr)));
        ASSERT_THAT(AreEqual(Item, Property->PropertyClass.Get()));
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Holder));
        TStrongObjectPtr<UObject> Value(NewObject<UObject>(GetTransientPackage(), Item));
        CallObject(Instance.Get(), TEXT("Store"), Value.Get());
        ASSERT_THAT(AreEqual(Value.Get(), Property->GetObjectPropertyValue_InContainer(Instance.Get())));
        ASSERT_THAT(AreEqual(Value.Get(), CallObject(Instance.Get(), TEXT("Read"))));
    }

    void ReflectedStrongSlotRetainsUntilCleared()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        const bool Ready = Compile(Runtime, TEXT(R"AS(
            UCLASS() class UPointerHolder : UObject
            {
                UPROPERTY() TObjectPtr<UObject> Selected;
                UFUNCTION() void Store(UObject Input) { Selected = Input; }
                UFUNCTION() UObject Read() { return Selected.Get(); }
                UFUNCTION() void Clear() { Selected = nullptr; }
            }
        )AS"));
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UPointerHolder"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UCurveFloat> Value(NewObject<UCurveFloat>());
        TWeakObjectPtr<UObject> Weak(Value.Get());
        CallObject(Instance.Get(), TEXT("Store"), Value.Get()); Value.Reset();
        CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsTrue(Weak.IsValid()));
        ASSERT_THAT(AreEqual(Weak.Get(), CallObject(Instance.Get(), TEXT("Read"))));
        CallObject(Instance.Get(), TEXT("Clear")); CollectGarbage(RF_NoFlags);
        ASSERT_THAT(IsFalse(Weak.IsValid()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.ObjectPointer.NativePointerCopiesConvertAndResetIndependently", "[Bindings][ObjectPointer]")
{
	FBindFixture_RuntimeObjectPointerTests_ObjectPointer_0 FixtureInstance;
	FixtureInstance.NativePointerCopiesConvertAndResetIndependently();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectPointer.ScriptSubtypePropertyPreservesItsClassAndValue", "[Bindings][ObjectPointer]")
{
	FBindFixture_RuntimeObjectPointerTests_ObjectPointer_0 FixtureInstance;
	FixtureInstance.ScriptSubtypePropertyPreservesItsClassAndValue();
}
TEST_CASE("AngelscriptBind.Bindings.ObjectPointer.ReflectedStrongSlotRetainsUntilCleared", "[Bindings][ObjectPointer]")
{
	FBindFixture_RuntimeObjectPointerTests_ObjectPointer_0 FixtureInstance;
	FixtureInstance.ReflectedStrongSlotRetainsUntilCleared();
}

#endif
