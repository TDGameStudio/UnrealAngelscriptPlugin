#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FRuntimeMapSetFixture
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/map-set-operations") / Id);
        bool Write(const FString& Code) const
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Code, *(Root / TEXT("MapSetOperations.as")));
        }
        FAngelscriptRuntimeStartupRequest Request() const
        {
            FAngelscriptRuntimeStartupRequest Result{true, true};
            Result.SourceRoots.Add(Root);
            Result.ScriptPackageName = TEXT("/Script/AngelscriptMapSet_") + Id;
            return Result;
        }
    };
}
struct FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void IntegerMapCopiesAndMutatesIndependentNativeStorage()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "class URuntimeIntegerMap\n{\n UFUNCTION()\n TMap<int, int> Copy(const TMap<int, int>& Source)\n"
            " { TMap<int, int> Result = Source; Result.Add(7, 31); if (Result.Contains(2)) Result.Remove(2); return Result; }\n}\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntegerMap")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TMap<int32, int32> Source; TMap<int32, int32> ReturnValue; } Parameters;
        Parameters.Source.Add(2, 17); Parameters.Source.Add(5, 29); Parameters.ReturnValue.Add(99, 99);
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(2, Parameters.Source.Num())); ASSERT_THAT(AreEqual(17, Parameters.Source.FindRef(2)));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num())); ASSERT_THAT(IsFalse(Parameters.ReturnValue.Contains(2)));
        ASSERT_THAT(AreEqual(29, Parameters.ReturnValue.FindRef(5))); ASSERT_THAT(AreEqual(31, Parameters.ReturnValue.FindRef(7)));
        Parameters.Source.FindChecked(5) = -1;
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(29, Parameters.ReturnValue.FindRef(5)));
    }
    void IntegerSetDeduplicatesAndReturnsIndependentNativeStorage()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "class URuntimeIntegerSet\n{\n UFUNCTION()\n TSet<int> Copy(const TSet<int>& Source)\n"
            " { TSet<int> Result = Source; Result.Add(17); Result.Add(31); Result.Remove(29); return Result; }\n}\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntegerSet")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TSet<int32> Source; TSet<int32> ReturnValue; } Parameters;
        Parameters.Source.Add(17); Parameters.Source.Add(29); Parameters.ReturnValue.Add(99);
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(2, Parameters.Source.Num())); ASSERT_THAT(IsTrue(Parameters.Source.Contains(29)));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(17)));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(31))); ASSERT_THAT(IsFalse(Parameters.ReturnValue.Contains(29)));
        Parameters.Source.Empty();
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num())); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(17)));
    }
    void StringMapCopiesKeysAndValuesAcrossRuntimeShutdown()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "class URuntimeStringMap\n{\n UFUNCTION()\n TMap<FString, FString> Copy(const TMap<FString, FString>& Source, const FString& Key, const FString& Value)\n"
            " { TMap<FString, FString> Result = Source; Result.Add(Key, Value); return Result; }\n}\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringMap")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TMap<FString, FString> Source; FString Key; FString Value; TMap<FString, FString> ReturnValue; } Parameters;
        Parameters.Source.Add(TEXT("original-key"), TEXT("original-value"));
        Parameters.Key = TEXT("added-key"); Parameters.Value = TEXT("added-value"); Parameters.ReturnValue.Add(TEXT("stale"), TEXT("stale"));
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.Source.Num())); ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num()));
        ASSERT_THAT(AreEqual(FString(TEXT("original-value")), Parameters.ReturnValue.FindRef(TEXT("original-key"))));
        ASSERT_THAT(AreEqual(Parameters.Value, Parameters.ReturnValue.FindRef(Parameters.Key)));
        Parameters.Source.Empty(); Parameters.Key.Empty(); Parameters.Value.Empty();
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("original-value")), Parameters.ReturnValue.FindRef(TEXT("original-key"))));
        ASSERT_THAT(AreEqual(FString(TEXT("added-value")), Parameters.ReturnValue.FindRef(TEXT("added-key"))));
    }
    void MapReplacementAndIndexWritesPreserveTheInput()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeMapReplacement
{
    UFUNCTION()
    TMap<int, int> Copy(const TMap<int, int>& Source)
    {
        TMap<int, int> Result = Source;
        Result.Add(5, 31);
        Result[9] += 4;
        Result.Remove(5);
        Result.Add(17, 31);
        return Result;
    }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeMapReplacement")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TMap<int32, int32> Source; TMap<int32, int32> ReturnValue; } Parameters;
        Parameters.Source.Add(5, 17); Parameters.Source.Add(9, 23);
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(17, Parameters.Source.FindRef(5))); ASSERT_THAT(AreEqual(23, Parameters.Source.FindRef(9)));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num())); ASSERT_THAT(IsFalse(Parameters.ReturnValue.Contains(5)));
        ASSERT_THAT(AreEqual(27, Parameters.ReturnValue.FindRef(9))); ASSERT_THAT(AreEqual(31, Parameters.ReturnValue.FindRef(17)));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
    }
    void StringSetDeduplicatesAndRetainsIndependentKeys()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeStringSet
{
    UFUNCTION()
    TSet<FString> Copy(const TSet<FString>& Source, const FString& Existing, const FString& Extra)
    {
        TSet<FString> Result = Source;
        Result.Add(Existing); Result.Add(Extra);
        return Result;
    }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringSet")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TSet<FString> Source; FString Existing; FString Extra; TSet<FString> ReturnValue; } Parameters;
        Parameters.Existing = TEXT("original-key"); Parameters.Extra = TEXT("added-key"); Parameters.Source.Add(Parameters.Existing);
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(1, Parameters.Source.Num())); ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num()));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(Parameters.Existing))); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(Parameters.Extra)));
        Parameters.Source.Empty(); Parameters.Existing.Empty(); Parameters.Extra.Empty();
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(TEXT("original-key")))); ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(TEXT("added-key"))));
    }
    void NameMapUsesNativeHashesForExistingKeyLookup()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeNameMap
{
    UFUNCTION()
    TMap<FName, int> Copy(const TMap<FName, int>& Source, const FName& Key)
    {
        TMap<FName, int> Result = Source;
        Result.Add(Key, Result[Key] + 7);
        return Result;
    }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNameMap")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TMap<FName, int32> Source; FName Key; TMap<FName, int32> ReturnValue; } Parameters;
        Parameters.Key = TEXT("MapKey"); Parameters.Source.Add(Parameters.Key, 9); Parameters.Source.Add(TEXT("OtherKey"), 13);
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(AreEqual(9, Parameters.Source.FindRef(Parameters.Key))); ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num()));
        ASSERT_THAT(AreEqual(16, Parameters.ReturnValue.FindRef(Parameters.Key))); ASSERT_THAT(AreEqual(13, Parameters.ReturnValue.FindRef(TEXT("OtherKey"))));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
    }
    void NestedArrayMapCopiesValuesAndResolvesDefaultEmpty()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeNestedArrayMap
{
    UFUNCTION()
    TMap<int, TArray<FString>> Copy(const TMap<int, TArray<FString>>& Source, const FString& Extra)
    {
        TMap<int, TArray<FString>> Result = Source;
        TArray<FString> Row = Result[1]; Row.Add(Extra);
        Result.Add(2, Row); Result[1].Empty();
        return Result;
    }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeNestedArrayMap")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { TMap<int32, TArray<FString>> Source; FString Extra; TMap<int32, TArray<FString>> ReturnValue; } Parameters;
        const TArray<FString> OriginalRow{TEXT("original-value")};
        Parameters.Source.Add(1, OriginalRow); Parameters.Extra = TEXT("added-value");
        Object->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(IsTrue(Parameters.Source.Contains(1)));
        ASSERT_THAT(AreEqual(1, Parameters.Source.FindChecked(1).Num()));
        ASSERT_THAT(AreEqual(FString(TEXT("original-value")), Parameters.Source.FindChecked(1)[0]));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num()));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue.Contains(1) && Parameters.ReturnValue.Contains(2)));
        ASSERT_THAT(AreEqual(0, Parameters.ReturnValue.FindChecked(1).Num()));
        ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.FindChecked(2).Num()));
        Parameters.Source.Empty(); Parameters.Extra.Empty();
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("original-value")), Parameters.ReturnValue.FindChecked(2)[0]));
        ASSERT_THAT(AreEqual(FString(TEXT("added-value")), Parameters.ReturnValue.FindChecked(2)[1]));
    }
    void BodyLocalContainersResolveDefaultEmptyAndReset()
    {
        FRuntimeMapSetFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeEmptyMapSet
{
    UFUNCTION()
    int Clear(const FString& Value)
    {
        TMap<int, FString> Values; Values.Add(1, Value); Values.Empty();
        TSet<int> Keys; Keys.Add(3); Keys.Reset();
        return Values.Num() + Keys.Num();
    }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeEmptyMapSet")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        UFunction* Function = Class->FindFunctionByName(TEXT("Clear")); ASSERT_THAT(IsNotNull(Function));
        struct FParameters { FString Value; int32 ReturnValue = -1; } Parameters{TEXT("original-value")};
        Object->ProcessEvent(Function, &Parameters); ASSERT_THAT(AreEqual(0, Parameters.ReturnValue));
        ASSERT_THAT(AreEqual(FString(TEXT("original-value")), Parameters.Value));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
    }
};

TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.IntegerMapCopiesAndMutatesIndependentNativeStorage", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.IntegerMapCopiesAndMutatesIndependentNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.IntegerSetDeduplicatesAndReturnsIndependentNativeStorage", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.IntegerSetDeduplicatesAndReturnsIndependentNativeStorage();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.StringMapCopiesKeysAndValuesAcrossRuntimeShutdown", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.StringMapCopiesKeysAndValuesAcrossRuntimeShutdown();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.MapReplacementAndIndexWritesPreserveTheInput", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.MapReplacementAndIndexWritesPreserveTheInput();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.StringSetDeduplicatesAndRetainsIndependentKeys", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.StringSetDeduplicatesAndRetainsIndependentKeys();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.NameMapUsesNativeHashesForExistingKeyLookup", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.NameMapUsesNativeHashesForExistingKeyLookup();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.NestedArrayMapCopiesValuesAndResolvesDefaultEmpty", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.NestedArrayMapCopiesValuesAndResolvesDefaultEmpty();
}
TEST_CASE("AngelscriptBind.Bindings.MapSetOperations.BodyLocalContainersResolveDefaultEmptyAndReset", "[Bindings][MapSetOperations]")
{
	FBindFixture_RuntimeMapSetOperationsTests_MapSetOperations_0 FixtureInstance;
	FixtureInstance.BodyLocalContainersResolveDefaultEmptyAndReset();
}

#endif
