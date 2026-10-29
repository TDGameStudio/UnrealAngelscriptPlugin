#include "CQTest.h"
#include "RuntimeInterfaceTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FRuntimeInterfaceArrayFixture
    {
        FAngelscriptRuntime Runtime;
        FString Error;
        bool Start(const FString& Source)
        {
            const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                / TEXT("AgentTemp/ue-integration/interface-arrays") / Id);
            if (!IFileManager::Get().MakeDirectory(*Root, true)
                || !FFileHelper::SaveStringToFile(Source, *(Root / TEXT("InterfaceArrays.as"))))
            { Error = TEXT("Could not write interface array source"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/AngelscriptInterfaceArrays_") + Id;
            Runtime.Start(Request);
            Error = Runtime.GetDiagnostic();
            return Runtime.IsReady();
        }
    };
}

namespace
{
    TScriptInterface<IRuntimeQueryInterface> MakeRuntimeQueryInterface(UObject* Object)
    {
        TScriptInterface<IRuntimeQueryInterface> Result;
        Result.SetObject(Object);
        Result.SetInterface(Object ? static_cast<IRuntimeQueryInterface*>(Object->GetInterfaceAddress(URuntimeQueryInterface::StaticClass())) : nullptr);
        return Result;
    }
}

TEST_CLASS_WITH_FLAGS(InterfaceContainers, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ScriptArrayStoresEveryNativeInterfaceValue)
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayHolder
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Populate(UObject First, UObject Second)
    {
        Items.Add(Cast<URuntimeQueryInterface>(First));
        Items.Add(Cast<URuntimeQueryInterface>(Second));
    }
    UFUNCTION() void Clear() { Items.Empty(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayHolder"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        ASSERT_THAT(IsNotNull(Property));
        auto* Element = CastField<FInterfaceProperty>(Property->Inner);
        ASSERT_THAT(IsNotNull(Element));
        ASSERT_THAT(AreEqual(int32(sizeof(FScriptInterface)), Element->GetElementSize()));
        UFunction* Populate = Class->FindFunctionByName(TEXT("Populate"));
        UFunction* Clear = Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Populate));
        ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        // Clear through the script's own array operations even when an assertion
        // fails, so malformed pre-fix storage never reaches UE's GC traversal.
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear, nullptr); };
        struct FInput { UObject* First; UObject* Second; } Input{First.Get(), Second.Get()};
        Holder->ProcessEvent(Populate, &Input);
        FScriptArrayHelper Values(Property, Property->ContainerPtrToValuePtr<void>(Holder.Get()));
        ASSERT_THAT(AreEqual(2, Values.Num()));
        const auto* FirstValue = reinterpret_cast<const FScriptInterface*>(Values.GetRawPtr(0));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), FirstValue->GetObject()));
        // Check the first complete value before addressing the second element:
        // two incorrectly packed pointer cells still provide these first bytes.
        ASSERT_THAT(AreEqual(First->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), FirstValue->GetInterface()));
        const auto* SecondValue = reinterpret_cast<const FScriptInterface*>(Values.GetRawPtr(1));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), SecondValue->GetObject()));
        ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), SecondValue->GetInterface()));
    }
    TEST_METHOD(ScriptArrayCopiesRetainObjectsUntilBothArraysAreCleared)
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayCopy
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UPROPERTY() TArray<URuntimeQueryInterface> Copies;
    UFUNCTION() void Populate(UObject First, UObject Second)
    {
        Items.Add(Cast<URuntimeQueryInterface>(First));
        Items.Add(Cast<URuntimeQueryInterface>(Second));
        Copies = Items;
        Items.Empty();
    }
    UFUNCTION() void Clear() { Items.Empty(); Copies.Empty(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayCopy"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Copies"));
        auto* Original = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Original));
        UFunction* Populate = Class->FindFunctionByName(TEXT("Populate"));
        UFunction* Clear = Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Populate)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear, nullptr); };
        struct FInput { UObject* First; UObject* Second; } Input{First.Get(), Second.Get()};
        Holder->ProcessEvent(Populate, &Input);
        FScriptArrayHelper Values(Property, Property->ContainerPtrToValuePtr<void>(Holder.Get()));
        FScriptArrayHelper Source(Original, Original->ContainerPtrToValuePtr<void>(Holder.Get()));
        ASSERT_THAT(AreEqual(0, Source.Num())); ASSERT_THAT(AreEqual(2, Values.Num()));
        const auto* FirstValue = reinterpret_cast<const FScriptInterface*>(Values.GetRawPtr(0));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), FirstValue->GetObject()));
        ASSERT_THAT(AreEqual(First->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), FirstValue->GetInterface()));
        const auto* SecondValue = reinterpret_cast<const FScriptInterface*>(Values.GetRawPtr(1));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), SecondValue->GetObject()));
        ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), SecondValue->GetInterface()));
        TWeakObjectPtr<UObject> WeakFirst(First.Get()), WeakSecond(Second.Get());
        First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        Holder->ProcessEvent(Clear, nullptr); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    TEST_METHOD(ProcessEventArrayReturnsKeepCompleteAndIndependentValues)
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayReturn
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() TArray<URuntimeQueryInterface> CopyAndAppend(UObject Extra)
    {
        TArray<URuntimeQueryInterface> Result = Items;
        Result.Add(Cast<URuntimeQueryInterface>(Extra));
        return Result;
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayReturn"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        UFunction* Copy = Class->FindFunctionByName(TEXT("CopyAndAppend"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Copy));
        ASSERT_THAT(IsNotNull(CastField<FArrayProperty>(Copy->GetReturnProperty())));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        auto& Native = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Native.Add(MakeRuntimeQueryInterface(First.Get())); Native.Add(MakeRuntimeQueryInterface(nullptr));
        struct FParameters
        {
            UObject* Extra;
            TArray<TScriptInterface<IRuntimeQueryInterface>> ReturnValue;
        } Parameters{Second.Get(), {}};
        Parameters.ReturnValue.Add(MakeRuntimeQueryInterface(Second.Get()));
        for (int32 Index = 0; Index < 2; ++Index)
        {
            Holder->ProcessEvent(Copy, &Parameters);
            ASSERT_THAT(AreEqual(3, Parameters.ReturnValue.Num()));
            ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), Parameters.ReturnValue[0].GetObject()));
            ASSERT_THAT(AreEqual(First->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Parameters.ReturnValue[0].GetInterface())));
            ASSERT_THAT(IsNull(Parameters.ReturnValue[1].GetObject()));
            ASSERT_THAT(IsNull(Parameters.ReturnValue[1].GetInterface()));
            ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), Parameters.ReturnValue[2].GetObject()));
            ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Parameters.ReturnValue[2].GetInterface())));
            ASSERT_THAT(IsTrue(Parameters.ReturnValue.GetData() != Native.GetData()));
            Parameters.ReturnValue[0] = MakeRuntimeQueryInterface(Second.Get());
            ASSERT_THAT(AreEqual(2, Native.Num()));
            ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), Native[0].GetObject()));
        }
    }

};
#endif
