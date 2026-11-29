#include "BindTestHarness.h"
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

#if WITH_ANGELSCRIPT_TESTS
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

struct FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ScriptArrayStoresEveryNativeInterfaceValue()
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
    void ScriptArrayCopiesRetainObjectsUntilBothArraysAreCleared()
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

    void ProcessEventArrayReturnsKeepCompleteAndIndependentValues()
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

    void ArrayIndicesReadNativeInterfaceIdentityAndDispatch()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayIndices
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    bool ReadConst(const TArray<URuntimeQueryInterface>& Values, UObject First, UObject Second)
    {
        return Values[0] == Cast<URuntimeQueryInterface>(First)
            && Values[1] == Cast<URuntimeQueryInterface>(Second) && Values[2] == nullptr;
    }
    UFUNCTION() bool Matches(UObject First, UObject Second)
    {
        return Items[0] == Cast<URuntimeQueryInterface>(First)
            && Items[1] == Cast<URuntimeQueryInterface>(Second) && Items[2] == nullptr
            && ReadConst(Items, First, Second);
    }
    UFUNCTION() int SumQueries() { return Items[0].QueryValue(2) + Items[1].QueryValue(3); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayIndices"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        UFunction* Matches = Class->FindFunctionByName(TEXT("Matches"));
        UFunction* Sum = Class->FindFunctionByName(TEXT("SumQueries"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Matches)); ASSERT_THAT(IsNotNull(Sum));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        auto& Native = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Native.Add(MakeRuntimeQueryInterface(First.Get())); Native.Add(MakeRuntimeQueryInterface(Second.Get()));
        Native.Add(MakeRuntimeQueryInterface(nullptr));
        struct FMatch { UObject* First; UObject* Second; bool ReturnValue = false; } Match{First.Get(), Second.Get()};
        Holder->ProcessEvent(Matches, &Match);
        // Prove object identity before a dispatch can dereference an incorrectly
        // transported native storage address as though it were a UObject.
        ASSERT_THAT(IsTrue(Match.ReturnValue));
        struct FSum { int32 ReturnValue = 0; } Result;
        Holder->ProcessEvent(Sum, &Result); ASSERT_THAT(AreEqual(85, Result.ReturnValue));
    }

    void ArrayIndexAssignmentsUpdateCompleteNativeInterfaceValues()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayWrites
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Rewrite(UObject Replacement)
    {
        Items[0] = Cast<URuntimeQueryInterface>(Replacement);
        Items[1] = Items[0];
        Items[2] = nullptr;
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayWrites"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        UFunction* Rewrite = Class->FindFunctionByName(TEXT("Rewrite"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Rewrite));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        auto& Native = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Native.Add(MakeRuntimeQueryInterface(First.Get())); Native.Add(MakeRuntimeQueryInterface(First.Get()));
        Native.Add(MakeRuntimeQueryInterface(First.Get()));
        ON_SCOPE_EXIT { Native.Empty(); };
        struct FInput { UObject* Replacement; } Input{Second.Get()};
        Holder->ProcessEvent(Rewrite, &Input);
        ASSERT_THAT(AreEqual(3, Native.Num()));
        for (int32 Index = 0; Index < 2; ++Index)
        {
            ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), Native[Index].GetObject()));
            ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Native[Index].GetInterface())));
        }
        ASSERT_THAT(IsNull(Native[2].GetObject())); ASSERT_THAT(IsNull(Native[2].GetInterface()));
    }

    void ArrayIndexReferenceArgumentsWriteBackCompleteValues()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayReferenceArguments
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    void ReplaceScript(URuntimeQueryInterface& Value, URuntimeQueryInterface Replacement) { Value = Replacement; }
    UFUNCTION() void Replace(UObject Receiver, UObject Replacement)
    {
        ReplaceScript(Items[0], Cast<URuntimeQueryInterface>(Replacement));
        URuntimeValueInterface Mutator = Cast<URuntimeValueInterface>(Receiver);
        Mutator.ReplaceInterface(Items[1], Cast<URuntimeQueryInterface>(Replacement));
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayReferenceArguments"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        UFunction* Replace = Class->FindFunctionByName(TEXT("Replace"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Replace));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeValueObject> Receiver(NewObject<URuntimeNativeValueObject>());
        auto& Native = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Native.Add(MakeRuntimeQueryInterface(First.Get())); Native.Add(MakeRuntimeQueryInterface(First.Get()));
        ON_SCOPE_EXIT { Native.Empty(); };
        struct FInput { UObject* Receiver; UObject* Replacement; } Input{Receiver.Get(), Second.Get()};
        Holder->ProcessEvent(Replace, &Input);
        for (int32 Index = 0; Index < 2; ++Index)
        {
            ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), Native[Index].GetObject()));
            ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Native[Index].GetInterface())));
        }
    }

    void ArrayElementConstReferenceInputsSurviveSelfGrowth()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArraySelfGrowth
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Grow() { for (int Index = 0; Index < 32; ++Index) Items.Add(Items[0]); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArraySelfGrowth"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        UFunction* Grow = Class->FindFunctionByName(TEXT("Grow"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Grow));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        auto& Native = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Native.Add(MakeRuntimeQueryInterface(First.Get()));
        Holder->ProcessEvent(Grow, nullptr);
        ASSERT_THAT(AreEqual(33, Native.Num()));
        for (int32 Index = 0; Index < Native.Num(); ++Index)
        {
            ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), Native[Index].GetObject()));
            ASSERT_THAT(AreEqual(First->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Native[Index].GetInterface())));
        }
    }

    void ArrayIndexReferenceAliasesObserveWritesWithinTheCall()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayAliases
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    bool Alias(URuntimeQueryInterface& Left, URuntimeQueryInterface& Right, URuntimeQueryInterface Replacement)
    {
        Left = Replacement;
        return Right == Replacement;
    }
    UFUNCTION() bool Probe(int LeftIndex, int RightIndex, UObject Replacement)
    {
        return Alias(Items[LeftIndex], Items[RightIndex], Cast<URuntimeQueryInterface>(Replacement));
    }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayAliases"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items"));
        UFunction* Probe = Class->FindFunctionByName(TEXT("Probe"));
        ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(IsNotNull(Probe));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        auto& Native = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        ON_SCOPE_EXIT { Native.Empty(); };
        for (int32 RightIndex = 0; RightIndex < 2; ++RightIndex)
        {
            Native.Empty();
            Native.Add(MakeRuntimeQueryInterface(First.Get())); Native.Add(MakeRuntimeQueryInterface(First.Get()));
            struct FInput { int32 LeftIndex; int32 RightIndex; UObject* Replacement; bool ReturnValue = false; } Input{0, RightIndex, Second.Get()};
            Holder->ProcessEvent(Probe, &Input);
            ASSERT_THAT(AreEqual(RightIndex == 0, Input.ReturnValue));
            ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), Native[0].GetObject()));
            ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Native[0].GetInterface())));
            ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), Native[1].GetObject()));
            ASSERT_THAT(AreEqual(First->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), static_cast<void*>(Native[1].GetInterface())));
        }
    }

    void InsertionAndRemovalPreserveCompleteInterfaceValuesAndGcOwnership()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayMutation
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Insert(UObject Source, int Index) { Items.Insert(Cast<URuntimeQueryInterface>(Source), Index); }
    UFUNCTION() void Remove(int Index) { Items.RemoveAt(Index); }
    UFUNCTION() void Clear() { Items.Empty(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayMutation")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FInterfaceProperty>(Property->Inner)));
        UFunction* Insert = Class->FindFunctionByName(TEXT("Insert"));
        UFunction* Remove = Class->FindFunctionByName(TEXT("Remove")); UFunction* Clear = Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Insert)); ASSERT_THAT(IsNotNull(Remove)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Third(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()), WeakSecond(Second.Get()), WeakThird(Third.Get());
        auto& Values = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Values = {MakeRuntimeQueryInterface(First.Get()), MakeRuntimeQueryInterface(Second.Get())};
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear, nullptr); };
        const auto Check = [&](const TArray<UObject*>& Expected)
        {
            ASSERT_THAT(AreEqual(Expected.Num(), Values.Num()));
            for (int32 Index = 0; Index < Expected.Num(); ++Index)
            {
                ASSERT_THAT(AreEqual(Expected[Index], Values[Index].GetObject()));
                ASSERT_THAT(AreEqual(Expected[Index] ? Expected[Index]->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr,
                    static_cast<void*>(Values[Index].GetInterface())));
            }
        };
        struct FInsert { UObject* Source; int32 Index; } Input{Third.Get(), 1};
        Holder->ProcessEvent(Insert, &Input); Check({First.Get(), Third.Get(), Second.Get()});
        struct FRemove { int32 Index; } Erase{0};
        Holder->ProcessEvent(Remove, &Erase); Check({Third.Get(), Second.Get()});
        Input = {nullptr, 0}; Holder->ProcessEvent(Insert, &Input); Check({nullptr, Third.Get(), Second.Get()});
        Erase.Index = 2; Holder->ProcessEvent(Remove, &Erase); Check({nullptr, Third.Get()});
        First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
        Third.Reset(); CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsTrue(WeakThird.IsValid()));
        Holder->ProcessEvent(Clear, nullptr); CollectGarbage(RF_NoFlags, true); ASSERT_THAT(IsFalse(WeakThird.IsValid()));
    }

    void ReservePreservesCompleteInterfaceValuesAndTheirGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayReserve
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Reserve(int Requested) { Items.Reserve(Requested); }
    UFUNCTION() void Clear() { Items.Empty(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayReserve")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Items")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FInterfaceProperty>(Property->Inner)));
        UFunction* Reserve = Class->FindFunctionByName(TEXT("Reserve")); UFunction* Clear = Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Reserve)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>()), Second(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()), WeakSecond(Second.Get());
        auto& Values = *Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Values = {MakeRuntimeQueryInterface(First.Get()), {}, MakeRuntimeQueryInterface(Second.Get()), MakeRuntimeQueryInterface(First.Get())};
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear, nullptr); };
        struct FReserve { int32 Requested; } Input{Values.Max() + 128}; Holder->ProcessEvent(Reserve, &Input);
        ASSERT_THAT(IsTrue(Values.Max() >= Input.Requested));
        const void* Data = Values.GetData(); const int32 Capacity = Values.Max();
        Input.Requested = -1; Holder->ProcessEvent(Reserve, &Input);
        ASSERT_THAT(IsTrue(Data == Values.GetData())); ASSERT_THAT(AreEqual(Capacity, Values.Max()));
        First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        const TArray<UObject*> Expected{WeakFirst.Get(), nullptr, WeakSecond.Get(), WeakFirst.Get()};
        ASSERT_THAT(AreEqual(Expected.Num(), Values.Num()));
        for (int32 Index = 0; Index < Expected.Num(); ++Index)
        {
            ASSERT_THAT(AreEqual(Expected[Index], Values[Index].GetObject()));
            ASSERT_THAT(AreEqual(Expected[Index] ? Expected[Index]->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr,
                static_cast<void*>(Values[Index].GetInterface())));
        }
        Holder->ProcessEvent(Clear, nullptr); CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    void ResizeDefaultsInterfacePairsAndReleasesRemovedGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayResize
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Resize(int Count) { Items.SetNum(Count); }
    UFUNCTION() void Reset() { Items.Reset(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayResize")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Items")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Resize=Class->FindFunctionByName(TEXT("Resize")); UFunction* Reset=Class->FindFunctionByName(TEXT("Reset"));
        ASSERT_THAT(IsNotNull(Resize)); ASSERT_THAT(IsNotNull(Reset));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(),Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>()), Second(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()),WeakSecond(Second.Get());
        auto& Values=*Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Values={MakeRuntimeQueryInterface(First.Get()),MakeRuntimeQueryInterface(Second.Get()),MakeRuntimeQueryInterface(First.Get())};
        ON_SCOPE_EXIT { Holder->ProcessEvent(Reset,nullptr); };
        struct FCount { int32 Value; } Input{6}; Holder->ProcessEvent(Resize,&Input);
        ASSERT_THAT(AreEqual(6,Values.Num()));
        for(int32 Index=3;Index<6;++Index) { ASSERT_THAT(IsNull(Values[Index].GetObject())); ASSERT_THAT(IsNull(Values[Index].GetInterface())); }
        First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        Input.Value=1; Holder->ProcessEvent(Resize,&Input); CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
        ASSERT_THAT(AreEqual(WeakFirst.Get(),Values[0].GetObject()));
        ASSERT_THAT(AreEqual(WeakFirst->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()),static_cast<void*>(Values[0].GetInterface())));
        const int32 Capacity=Values.Max(); Holder->ProcessEvent(Reset,nullptr); CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(AreEqual(0,Values.Num())); ASSERT_THAT(AreEqual(Capacity,Values.Max())); ASSERT_THAT(IsFalse(WeakFirst.IsValid()));
    }

    void SwapPreservesCompleteInterfacePairsAndGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArraySwap
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() void Exchange(int First,int Second) { Items.Swap(First,Second); }
    UFUNCTION() void Shrink() { Items.SetNum(1); }
    UFUNCTION() void Clear() { Items.Reset(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArraySwap")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Items")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Exchange=Class->FindFunctionByName(TEXT("Exchange")); UFunction* Shrink=Class->FindFunctionByName(TEXT("Shrink")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Exchange)); ASSERT_THAT(IsNotNull(Shrink)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(),Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>()),Second(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()),WeakSecond(Second.Get());
        auto& Values=*Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Values={MakeRuntimeQueryInterface(First.Get()),MakeRuntimeQueryInterface(Second.Get()),{},MakeRuntimeQueryInterface(First.Get())};
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear,nullptr); };
        const void* Data=Values.GetData(); const int32 Capacity=Values.Max();
        struct FIndices { int32 First,Second; } Input{0,1}; Holder->ProcessEvent(Exchange,&Input);
        Input={0,0}; Holder->ProcessEvent(Exchange,&Input);
        Input={0,2}; Holder->ProcessEvent(Exchange,&Input);
        UObject* Expected[]={nullptr,First.Get(),Second.Get(),First.Get()};
        ASSERT_THAT(AreEqual(4,Values.Num())); ASSERT_THAT(AreEqual(Capacity,Values.Max())); ASSERT_THAT(IsTrue(Data==Values.GetData()));
        for(int32 Index=0;Index<4;++Index)
        {
            ASSERT_THAT(AreEqual(Expected[Index],Values[Index].GetObject()));
            ASSERT_THAT(AreEqual(Expected[Index] ? Expected[Index]->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr,static_cast<void*>(Values[Index].GetInterface())));
        }
        First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        Holder->ProcessEvent(Shrink,nullptr); CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(AreEqual(1,Values.Num())); ASSERT_THAT(IsNull(Values[0].GetObject())); ASSERT_THAT(IsNull(Values[0].GetInterface()));
        ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    void IterationCopiesCompleteNativeInterfacePairsAndRetainsGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayIteration
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UPROPERTY() TArray<URuntimeQueryInterface> Copied;
    UFUNCTION() int CopyItems() { int Mask=0; for(URuntimeQueryInterface Item : Items) { Copied.Add(Item); Mask*=10; if(Item!=nullptr) Mask+=1; } return Mask; }
    UFUNCTION() void Clear() { Items.Reset(); Copied.Reset(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayIteration")); ASSERT_THAT(IsNotNull(Class));
        auto* Items=FindFProperty<FArrayProperty>(Class,TEXT("Items")); auto* Copied=FindFProperty<FArrayProperty>(Class,TEXT("Copied"));
        ASSERT_THAT(IsNotNull(Items)); ASSERT_THAT(IsNotNull(Copied)); UFunction* Copy=Class->FindFunctionByName(TEXT("CopyItems")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Copy)); ASSERT_THAT(IsNotNull(Clear)); TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(),Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>()),Second(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()),WeakSecond(Second.Get());
        auto& Source=*Items->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        auto& Destination=*Copied->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Source={MakeRuntimeQueryInterface(First.Get()),{},MakeRuntimeQueryInterface(Second.Get())}; ON_SCOPE_EXIT { Holder->ProcessEvent(Clear,nullptr); };
        struct FResult { int32 Value=-1; } Result; Holder->ProcessEvent(Copy,&Result); ASSERT_THAT(AreEqual(101,Result.Value)); ASSERT_THAT(AreEqual(3,Destination.Num()));
        UObject* Expected[]={First.Get(),nullptr,Second.Get()};
        for(int32 Index=0;Index<3;++Index) { ASSERT_THAT(AreEqual(Expected[Index],Destination[Index].GetObject()));
            ASSERT_THAT(AreEqual(Expected[Index] ? Expected[Index]->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr,static_cast<void*>(Destination[Index].GetInterface()))); }
        Source.Reset(); First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        Holder->ProcessEvent(Clear,nullptr); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    void AppendCopiesCompleteInterfacePairsAndRetainsGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayAppend
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UPROPERTY() TArray<URuntimeQueryInterface> Copied;
    UFUNCTION() void AppendItems() { Copied.Append(Items); }
    UFUNCTION() void AppendSelf() { Copied.Append(Copied); }
    UFUNCTION() void Clear() { Items.Reset(); Copied.Reset(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayAppend")); ASSERT_THAT(IsNotNull(Class));
        auto* Items=FindFProperty<FArrayProperty>(Class,TEXT("Items")); auto* Copied=FindFProperty<FArrayProperty>(Class,TEXT("Copied"));
        ASSERT_THAT(IsNotNull(Items)); ASSERT_THAT(IsNotNull(Copied));
        UFunction* AppendItems=Class->FindFunctionByName(TEXT("AppendItems")); UFunction* AppendSelf=Class->FindFunctionByName(TEXT("AppendSelf")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(AppendItems)); ASSERT_THAT(IsNotNull(AppendSelf)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(),Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>()),Second(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()),WeakSecond(Second.Get());
        auto& Source=*Items->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        auto& Destination=*Copied->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        Source={MakeRuntimeQueryInterface(First.Get()),{},MakeRuntimeQueryInterface(Second.Get()),MakeRuntimeQueryInterface(First.Get())};
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear,nullptr); };
        Holder->ProcessEvent(AppendItems,nullptr); ASSERT_THAT(AreEqual(4,Source.Num())); ASSERT_THAT(AreEqual(4,Destination.Num()));
        Holder->ProcessEvent(AppendSelf,nullptr); ASSERT_THAT(AreEqual(8,Destination.Num()));
        UObject* Expected[]={First.Get(),nullptr,Second.Get(),First.Get()};
        for(int32 Index=0;Index<8;++Index) { ASSERT_THAT(AreEqual(Expected[Index%4],Destination[Index].GetObject()));
            ASSERT_THAT(AreEqual(Expected[Index%4] ? Expected[Index%4]->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr,static_cast<void*>(Destination[Index].GetInterface()))); }
        Source.Reset(); First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsTrue(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        Holder->ProcessEvent(Clear,nullptr); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    void UniqueAndRemoveKeepInterfaceIdentityCompletePairsAndGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArrayUniqueRemove
{
    UPROPERTY() TArray<URuntimeQueryInterface> Items;
    UFUNCTION() int Populate(UObject First,UObject Second)
    {
        int Flags=0;
        if(Items.AddUnique(Cast<URuntimeQueryInterface>(First))) Flags+=1;
        if(Items.AddUnique(Cast<URuntimeQueryInterface>(First))) Flags+=10;
        if(Items.AddUnique(Cast<URuntimeQueryInterface>(Second))) Flags+=2;
        if(Items.AddUnique(nullptr)) Flags+=4;
        if(Items.AddUnique(nullptr)) Flags+=100;
        Items.Add(Cast<URuntimeQueryInterface>(First)); Items.Add(Cast<URuntimeQueryInterface>(First)); return Flags;
    }
    UFUNCTION() int RemoveAlias() { return Items.Remove(Items[3]); }
    UFUNCTION() int RemoveNull() { return Items.Remove(nullptr); }
    UFUNCTION() void Clear() { Items.Reset(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceArrayUniqueRemove")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Items")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Populate=Class->FindFunctionByName(TEXT("Populate")); UFunction* Remove=Class->FindFunctionByName(TEXT("RemoveAlias"));
        UFunction* RemoveNull=Class->FindFunctionByName(TEXT("RemoveNull")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Populate)); ASSERT_THAT(IsNotNull(Remove)); ASSERT_THAT(IsNotNull(RemoveNull)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(),Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>()),Second(NewObject<URuntimeNativeQueryObject>());
        TWeakObjectPtr<UObject> WeakFirst(First.Get()),WeakSecond(Second.Get());
        auto& Native=*Property->ContainerPtrToValuePtr<TArray<TScriptInterface<IRuntimeQueryInterface>>>(Holder.Get());
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear,nullptr); };
        struct FPopulate { UObject* First; UObject* Second; int32 ReturnValue=-1; } Input{First.Get(),Second.Get()};
        Holder->ProcessEvent(Populate,&Input); ASSERT_THAT(AreEqual(7,Input.ReturnValue)); ASSERT_THAT(AreEqual(5,Native.Num()));
        UObject* Expected[]={First.Get(),Second.Get(),nullptr,First.Get(),First.Get()};
        for(int32 Index=0;Index<5;++Index) { ASSERT_THAT(AreEqual(Expected[Index],Native[Index].GetObject()));
            ASSERT_THAT(AreEqual(Expected[Index] ? Expected[Index]->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()) : nullptr,static_cast<void*>(Native[Index].GetInterface()))); }
        struct FResult { int32 Value=-1; } Result;
        Holder->ProcessEvent(Remove,&Result); ASSERT_THAT(AreEqual(3,Result.Value)); ASSERT_THAT(AreEqual(2,Native.Num()));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()),Native[0].GetObject()));
        ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()),static_cast<void*>(Native[0].GetInterface())));
        ASSERT_THAT(IsNull(Native[1].GetObject())); ASSERT_THAT(IsNull(Native[1].GetInterface()));
        First.Reset(); Second.Reset(); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsFalse(WeakFirst.IsValid())); ASSERT_THAT(IsTrue(WeakSecond.IsValid()));
        Result.Value=-1; Holder->ProcessEvent(RemoveNull,&Result); ASSERT_THAT(AreEqual(1,Result.Value)); ASSERT_THAT(AreEqual(1,Native.Num()));
        ASSERT_THAT(AreEqual(WeakSecond.Get(),Native[0].GetObject()));
        ASSERT_THAT(AreEqual(WeakSecond->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()),static_cast<void*>(Native[0].GetInterface())));
        Holder->ProcessEvent(Clear,nullptr); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    void ScriptMapStoresCompleteNativeInterfaceValuesAndRetainsGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceMapHolder
{
    UPROPERTY() TMap<int, URuntimeQueryInterface> Entries;
    UFUNCTION() void Populate(UObject First, UObject Second)
    {
        Entries.Add(10, Cast<URuntimeQueryInterface>(First));
        Entries.Add(20, Cast<URuntimeQueryInterface>(Second));
    }
    UFUNCTION() int ReadSum()
    {
        URuntimeQueryInterface A = nullptr;
        URuntimeQueryInterface B = nullptr;
        if (!Entries.Find(10, A) || !Entries.Find(20, B)) return -1;
        return A.QueryValue(1) + B.QueryValue(2);
    }
    UFUNCTION() int IterateCount()
    {
        int Sum = 0;
        for (auto It : Entries)
        {
            if (It.GetValue() != nullptr) Sum += It.GetValue().QueryValue(1);
        }
        return Sum;
    }
    UFUNCTION() void ReplaceFirst(UObject Replacement)
    {
        Entries.Add(10, Cast<URuntimeQueryInterface>(Replacement));
    }
    UFUNCTION() void RemoveFirst() { Entries.Remove(10); }
    UFUNCTION() void Clear() { Entries.Empty(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceMapHolder"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FMapProperty>(Class, TEXT("Entries"));
        ASSERT_THAT(IsNotNull(Property));
        auto* ValueProp = CastField<FInterfaceProperty>(Property->ValueProp);
        ASSERT_THAT(IsNotNull(ValueProp));
        ASSERT_THAT(AreEqual(int32(sizeof(FScriptInterface)), ValueProp->GetElementSize()));

        UFunction* Populate = Class->FindFunctionByName(TEXT("Populate"));
        UFunction* ReadSum = Class->FindFunctionByName(TEXT("ReadSum"));
        UFunction* IterateCount = Class->FindFunctionByName(TEXT("IterateCount"));
        UFunction* ReplaceFirst = Class->FindFunctionByName(TEXT("ReplaceFirst"));
        UFunction* RemoveFirst = Class->FindFunctionByName(TEXT("RemoveFirst"));
        UFunction* Clear = Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Populate)); ASSERT_THAT(IsNotNull(ReadSum)); ASSERT_THAT(IsNotNull(IterateCount));
        ASSERT_THAT(IsNotNull(ReplaceFirst)); ASSERT_THAT(IsNotNull(RemoveFirst)); ASSERT_THAT(IsNotNull(Clear));

        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear, nullptr); };

        struct FPairInput { UObject* First; UObject* Second; } Input{First.Get(), Second.Get()};
        Holder->ProcessEvent(Populate, &Input);

        FScriptMapHelper Helper(Property, Property->ContainerPtrToValuePtr<void>(Holder.Get()));
        ASSERT_THAT(AreEqual(2, Helper.Num()));
        int32 Key10 = 10, Key20 = 20;
        const auto* Val10 = reinterpret_cast<const FScriptInterface*>(Helper.FindValueFromHash(&Key10));
        const auto* Val20 = reinterpret_cast<const FScriptInterface*>(Helper.FindValueFromHash(&Key20));
        ASSERT_THAT(IsNotNull(Val10)); ASSERT_THAT(IsNotNull(Val20));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(First.Get()), Val10->GetObject()));
        ASSERT_THAT(AreEqual(First->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Val10->GetInterface()));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Second.Get()), Val20->GetObject()));
        ASSERT_THAT(AreEqual(Second->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Val20->GetInterface()));

        struct FIntResult { int32 Value = 0; } SumRes;
        Holder->ProcessEvent(ReadSum, &SumRes);
        ASSERT_THAT(AreEqual(83, SumRes.Value));
        SumRes.Value = 0;
        Holder->ProcessEvent(IterateCount, &SumRes);
        ASSERT_THAT(AreEqual(82, SumRes.Value));

        TWeakObjectPtr<UObject> WeakFirst(First.Get()), WeakSecond(Second.Get());
        First.Reset(); Second.Reset();
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsTrue(WeakFirst.IsValid()));
        ASSERT_THAT(IsTrue(WeakSecond.IsValid()));

        Holder->ProcessEvent(RemoveFirst, nullptr);
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid()));
        ASSERT_THAT(IsTrue(WeakSecond.IsValid()));

        Holder->ProcessEvent(Clear, nullptr);
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

    void ScriptSetStoresCompleteNativeInterfaceValuesAndRetainsGcRoots()
    {
        FRuntimeInterfaceArrayFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceSetHolder
{
    UPROPERTY() TSet<URuntimeQueryInterface> Items;
    UFUNCTION() void Populate(UObject First, UObject Second)
    {
        URuntimeQueryInterface A = Cast<URuntimeQueryInterface>(First);
        URuntimeQueryInterface B = Cast<URuntimeQueryInterface>(Second);
        Items.Add(A);
        Items.Add(A);
        Items.Add(B);
    }
    UFUNCTION() bool Has(UObject Target)
    {
        return Items.Contains(Cast<URuntimeQueryInterface>(Target));
    }
    UFUNCTION() int SumValues()
    {
        int Sum = 0;
        for (URuntimeQueryInterface Item : Items)
        {
            if (Item != nullptr) Sum += Item.QueryValue(1);
        }
        return Sum;
    }
    UFUNCTION() void RemoveTarget(UObject Target)
    {
        Items.Remove(Cast<URuntimeQueryInterface>(Target));
    }
    UFUNCTION() void Clear() { Items.Empty(); }
}
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UClass* Class = Fixture.Runtime.FindScriptClass(TEXT("URuntimeInterfaceSetHolder"));
        ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FSetProperty>(Class, TEXT("Items"));
        ASSERT_THAT(IsNotNull(Property));
        auto* ElemProp = CastField<FInterfaceProperty>(Property->ElementProp);
        ASSERT_THAT(IsNotNull(ElemProp));
        ASSERT_THAT(AreEqual(int32(sizeof(FScriptInterface)), ElemProp->GetElementSize()));

        UFunction* Populate = Class->FindFunctionByName(TEXT("Populate"));
        UFunction* Has = Class->FindFunctionByName(TEXT("Has"));
        UFunction* SumValues = Class->FindFunctionByName(TEXT("SumValues"));
        UFunction* RemoveTarget = Class->FindFunctionByName(TEXT("RemoveTarget"));
        UFunction* Clear = Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Populate)); ASSERT_THAT(IsNotNull(Has)); ASSERT_THAT(IsNotNull(SumValues));
        ASSERT_THAT(IsNotNull(RemoveTarget)); ASSERT_THAT(IsNotNull(Clear));

        TStrongObjectPtr<UObject> Holder(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        ON_SCOPE_EXIT { Holder->ProcessEvent(Clear, nullptr); };

        struct FPairInput { UObject* First; UObject* Second; } Input{First.Get(), Second.Get()};
        Holder->ProcessEvent(Populate, &Input);

        FScriptSetHelper Helper(Property, Property->ContainerPtrToValuePtr<void>(Holder.Get()));
        ASSERT_THAT(AreEqual(2, Helper.Num()));
        for (int32 Idx = 0; Idx < Helper.GetMaxIndex(); ++Idx)
        {
            if (!Helper.IsValidIndex(Idx)) continue;
            const auto* Pair = reinterpret_cast<const FScriptInterface*>(Helper.GetElementPtr(Idx));
            ASSERT_THAT(IsNotNull(Pair->GetObject()));
            ASSERT_THAT(AreEqual(Pair->GetObject()->GetInterfaceAddress(URuntimeQueryInterface::StaticClass()), Pair->GetInterface()));
        }

        struct FHasArgs { UObject* Target; bool ReturnValue = false; } HasArgs{First.Get(), false};
        Holder->ProcessEvent(Has, &HasArgs);
        ASSERT_THAT(IsTrue(HasArgs.ReturnValue));

        struct FIntResult { int32 Value = 0; } SumRes;
        Holder->ProcessEvent(SumValues, &SumRes);
        ASSERT_THAT(AreEqual(82, SumRes.Value));

        TWeakObjectPtr<UObject> WeakFirst(First.Get()), WeakSecond(Second.Get());
        struct FRemoveArgs { UObject* Target; } RemArgs{First.Get()};
        Holder->ProcessEvent(RemoveTarget, &RemArgs);
        First.Reset(); Second.Reset();
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakFirst.IsValid()));
        ASSERT_THAT(IsTrue(WeakSecond.IsValid()));

        Holder->ProcessEvent(Clear, nullptr);
        CollectGarbage(RF_NoFlags, true);
        ASSERT_THAT(IsFalse(WeakSecond.IsValid()));
    }

};

TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ScriptArrayStoresEveryNativeInterfaceValue", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ScriptArrayStoresEveryNativeInterfaceValue();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ScriptArrayCopiesRetainObjectsUntilBothArraysAreCleared", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ScriptArrayCopiesRetainObjectsUntilBothArraysAreCleared();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ProcessEventArrayReturnsKeepCompleteAndIndependentValues", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ProcessEventArrayReturnsKeepCompleteAndIndependentValues();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ArrayIndicesReadNativeInterfaceIdentityAndDispatch", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ArrayIndicesReadNativeInterfaceIdentityAndDispatch();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ArrayIndexAssignmentsUpdateCompleteNativeInterfaceValues", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ArrayIndexAssignmentsUpdateCompleteNativeInterfaceValues();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ArrayIndexReferenceArgumentsWriteBackCompleteValues", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ArrayIndexReferenceArgumentsWriteBackCompleteValues();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ArrayElementConstReferenceInputsSurviveSelfGrowth", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ArrayElementConstReferenceInputsSurviveSelfGrowth();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ArrayIndexReferenceAliasesObserveWritesWithinTheCall", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ArrayIndexReferenceAliasesObserveWritesWithinTheCall();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.InsertionAndRemovalPreserveCompleteInterfaceValuesAndGcOwnership", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.InsertionAndRemovalPreserveCompleteInterfaceValuesAndGcOwnership();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ReservePreservesCompleteInterfaceValuesAndTheirGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ReservePreservesCompleteInterfaceValuesAndTheirGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ResizeDefaultsInterfacePairsAndReleasesRemovedGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ResizeDefaultsInterfacePairsAndReleasesRemovedGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.SwapPreservesCompleteInterfacePairsAndGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.SwapPreservesCompleteInterfacePairsAndGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.IterationCopiesCompleteNativeInterfacePairsAndRetainsGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.IterationCopiesCompleteNativeInterfacePairsAndRetainsGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.AppendCopiesCompleteInterfacePairsAndRetainsGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.AppendCopiesCompleteInterfacePairsAndRetainsGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.UniqueAndRemoveKeepInterfaceIdentityCompletePairsAndGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.UniqueAndRemoveKeepInterfaceIdentityCompletePairsAndGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ScriptMapStoresCompleteNativeInterfaceValuesAndRetainsGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ScriptMapStoresCompleteNativeInterfaceValuesAndRetainsGcRoots();
}
TEST_CASE("AngelscriptBind.Bindings.InterfaceContainers.ScriptSetStoresCompleteNativeInterfaceValuesAndRetainsGcRoots", "[Bindings][InterfaceContainers]")
{
	FBindFixture_RuntimeInterfaceContainerTests_InterfaceContainers_0 FixtureInstance;
	FixtureInstance.ScriptSetStoresCompleteNativeInterfaceValuesAndRetainsGcRoots();
}

#endif
