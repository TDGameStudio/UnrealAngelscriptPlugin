#include "BindTestHarness.h"
#include "RuntimeInterfaceTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include <limits>

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FArraySearchResult
    {
        bool Executed = false;
        int32 Index = MIN_int32;
        bool Found = false;
        bool InputUnchanged = false;
    };

    struct FRuntimeArraySearchFixture
    {
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UObject> Object;
        FString Error;

        bool Start(const FString& Source, const TCHAR* ClassName)
        {
            const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                / TEXT("AgentTemp/ue-integration/array-search") / Id);
            if (!IFileManager::Get().MakeDirectory(*Root, true)
                || !FFileHelper::SaveStringToFile(Source, *(Root / TEXT("ArraySearch.as"))))
            { Error = TEXT("Could not write array search source."); return false; }
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root); Request.ScriptPackageName = TEXT("/Script/ASArraySearch_") + Id;
            Runtime.Start(Request); Error = Runtime.GetDiagnostic();
            if (!Runtime.IsReady()) return false;
            UClass* Class = Runtime.FindScriptClass(ClassName);
            if (!Class) { Error = TEXT("Array search class was not published."); return false; }
            Object.Reset(NewObject<UObject>(GetTransientPackage(), Class));
            return Object.IsValid();
        }

        template<typename Element, typename Query>
        FArraySearchResult Search(const TCHAR* Method, const TArray<Element>& Values, const Query& Value)
        {
            FArraySearchResult Result;
            UClass* Class = Object->GetClass();
            UFunction* Function = Class->FindFunctionByName(Method);
            const auto* Index = FindFProperty<FIntProperty>(Class, TEXT("Index"));
            const auto* Found = FindFProperty<FBoolProperty>(Class, TEXT("Found"));
            const auto* Calls = FindFProperty<FIntProperty>(Class, TEXT("Calls"));
            if (!Function || !Index || !Found || !Calls) return Result;
            struct FParameters { TArray<Element> Values; Query Value; } Parameters{Values, Value};
            const int32 BeforeCalls = Calls->GetPropertyValue_InContainer(Object.Get());
            TArray<uint8> Before;
            Before.SetNumUninitialized(Parameters.Values.Num() * int32(sizeof(Element)));
            if (Before.Num()) FMemory::Memcpy(Before.GetData(), Parameters.Values.GetData(), Before.Num());
            Object->ProcessEvent(Function, &Parameters);
            Result.Executed = Calls->GetPropertyValue_InContainer(Object.Get()) == BeforeCalls + 1;
            Result.Index = Index->GetPropertyValue_InContainer(Object.Get());
            Result.Found = Found->GetPropertyValue_InContainer(Object.Get());
            Result.InputUnchanged = Parameters.Values.Num() == Values.Num()
                && (!Before.Num() || FMemory::Memcmp(Before.GetData(), Parameters.Values.GetData(), Before.Num()) == 0);
            return Result;
        }
    };

    TScriptInterface<IRuntimeQueryInterface> SearchInterface(UObject* Object)
    {
        TScriptInterface<IRuntimeQueryInterface> Result;
        Result.SetObject(Object);
        Result.SetInterface(Object ? static_cast<IRuntimeQueryInterface*>(Object->GetInterfaceAddress(URuntimeQueryInterface::StaticClass())) : nullptr);
        return Result;
    }
}

struct FBindFixture_RuntimeArraySearchTests_ArraySearch_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void NativeVectorConstructionConvertsDynamicIntegerInputs()
    {
        FRuntimeArraySearchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeIntegerVectorConstruction
{
    UFUNCTION() FVector Make(int X, int Y, int Z) { return FVector(X, Y, Z); }
}
)AS"), TEXT("URuntimeIntegerVectorConstruction"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        UFunction* Make = Fixture.Object->GetClass()->FindFunctionByName(TEXT("Make"));
        ASSERT_THAT(IsNotNull(Make));
        struct FParameters { int32 X; int32 Y; int32 Z; FVector ReturnValue; } Parameters{100, -23, 7, FVector(-1.0)};
        ASSERT_THAT(AreEqual(int32(sizeof(FParameters)), int32(Make->ParmsSize)));
        Fixture.Object->ProcessEvent(Make, &Parameters);
        ASSERT_THAT(IsTrue(Parameters.ReturnValue == FVector(100.0, -23.0, 7.0)));
        Parameters = {-33554431, 0, 33554431, FVector(-1.0)};
        Fixture.Object->ProcessEvent(Make, &Parameters);
        ASSERT_THAT(IsTrue(Parameters.ReturnValue == FVector(-33554431.0, 0.0, 33554431.0)));
    }

    void PrimitiveQueriesFindFirstMatchAndUseNumericFloatEquality()
    {
        FRuntimeArraySearchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimePrimitiveArraySearch
{
    UPROPERTY() int Index = -7;
    UPROPERTY() bool Found;
    UPROPERTY() int Calls;
    UFUNCTION() void Ints(const TArray<int>& Values, int Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
    UFUNCTION() void Int64s(const TArray<int64>& Values, int64 Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
    UFUNCTION() void Floats(const TArray<float32>& Values, float32 Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
    UFUNCTION() void Doubles(const TArray<float64>& Values, float64 Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
}
)AS"), TEXT("URuntimePrimitiveArraySearch"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const auto Check = [&](const TCHAR* Method, const auto& Values, const auto& Query, int32 Expected)
        {
            const auto Result = Fixture.Search(Method, Values, Query);
            ASSERT_THAT(IsTrue(Result.Executed)); ASSERT_THAT(AreEqual(Expected, Result.Index));
            ASSERT_THAT(AreEqual(Expected != INDEX_NONE, Result.Found)); ASSERT_THAT(IsTrue(Result.InputUnchanged));
        };
        Check(TEXT("Ints"), TArray<int32>{}, int32(7), INDEX_NONE);
        Check(TEXT("Ints"), TArray<int32>{9, 7, 9}, int32(9), 0);
        Check(TEXT("Ints"), TArray<int32>{9, 7, 9}, int32(7), 1);
        Check(TEXT("Ints"), TArray<int32>{9, 7, 9}, int32(11), INDEX_NONE);
        const int64 Wide = int64(1) << 50;
        Check(TEXT("Int64s"), TArray<int64>{Wide, Wide + 1, Wide}, Wide + 1, 1);
        const float FloatNaN = std::numeric_limits<float>::quiet_NaN();
        const TArray<float> Floats{FloatNaN, -0.0f, 3.0f, 0.0f};
        Check(TEXT("Floats"), Floats, 0.0f, 1);
        Check(TEXT("Floats"), Floats, 3.0f, 2);
        Check(TEXT("Floats"), Floats, FloatNaN, INDEX_NONE);
        Check(TEXT("Floats"), Floats, 5.0f, INDEX_NONE);
        const double DoubleNaN = std::numeric_limits<double>::quiet_NaN();
        const TArray<double> Doubles{DoubleNaN, -0.0, 8.0, 0.0};
        Check(TEXT("Doubles"), Doubles, 0.0, 1);
        Check(TEXT("Doubles"), Doubles, 8.0, 2);
        Check(TEXT("Doubles"), Doubles, DoubleNaN, INDEX_NONE);
    }

    void NativeValueQueriesUseTheElementsEqualityOperator()
    {
        FRuntimeArraySearchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeValueArraySearch
{
    UPROPERTY() int Index = -7;
    UPROPERTY() bool Found;
    UPROPERTY() int Calls;
    UFUNCTION() void Strings(const TArray<FString>& Values, const FString& Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
    UFUNCTION() void Names(const TArray<FName>& Values, const FName& Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
    UFUNCTION() void Vectors(const TArray<FVector>& Values, const FVector& Value)
    { Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1; }
}
)AS"), TEXT("URuntimeValueArraySearch"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const auto Check = [&](const TCHAR* Method, const auto& Values, const auto& Query, int32 Expected)
        {
            const auto Result = Fixture.Search(Method, Values, Query);
            ASSERT_THAT(IsTrue(Result.Executed)); ASSERT_THAT(AreEqual(Expected, Result.Index));
            ASSERT_THAT(AreEqual(Expected != INDEX_NONE, Result.Found)); ASSERT_THAT(IsTrue(Result.InputUnchanged));
        };
        Check(TEXT("Strings"), TArray<FString>{}, FString(TEXT("same-\u5C3E")), INDEX_NONE);
        const TArray<FString> Strings{TEXT("first"), TEXT("same-\u5C3E"), TEXT("same-\u5C3E")};
        Check(TEXT("Strings"), Strings, FString(TEXT("same-\u5C3E")), 1);
        Check(TEXT("Strings"), Strings, FString(TEXT("missing")), INDEX_NONE);
        const TArray<FName> Names{FName(TEXT("ArraySearchAlpha")), FName(TEXT("ArraySearchBeta"))};
        Check(TEXT("Names"), Names, FName(TEXT("ARRAYSEARCHALPHA")), 0);
        Check(TEXT("Names"), Names, FName(TEXT("ArraySearchBeta")), 1);
        Check(TEXT("Names"), Names, FName(TEXT("ArraySearchMissing")), INDEX_NONE);
        const TArray<FVector> Vectors{FVector(0.0, 2.0, 3.0), FVector(4.0, 5.0, 6.0)};
        Check(TEXT("Vectors"), Vectors, FVector(-0.0, 2.0, 3.0), 0);
        Check(TEXT("Vectors"), Vectors, FVector(4.0, 5.0, 6.0), 1);
        Check(TEXT("Vectors"), Vectors, FVector(4.0, 5.0, 7.0), INDEX_NONE);
    }

    void InterfaceQueriesCompareObjectIdentityIncludingNull()
    {
        FRuntimeArraySearchFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
class URuntimeInterfaceArraySearch
{
    UPROPERTY() int Index = -7;
    UPROPERTY() bool Found;
    UPROPERTY() int Calls;
    UFUNCTION() void Interfaces(const TArray<URuntimeQueryInterface>& Values, UObject Source)
    {
        URuntimeQueryInterface Value = Cast<URuntimeQueryInterface>(Source);
        Index = Values.FindIndex(Value); Found = Values.Contains(Value); Calls += 1;
    }
}
)AS"), TEXT("URuntimeInterfaceArraySearch"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        TStrongObjectPtr<URuntimeNativeQueryObject> First(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Second(NewObject<URuntimeNativeQueryObject>());
        TStrongObjectPtr<URuntimeNativeQueryObject> Missing(NewObject<URuntimeNativeQueryObject>());
        const TArray<TScriptInterface<IRuntimeQueryInterface>> Values{
            SearchInterface(First.Get()), {}, SearchInterface(Second.Get()), SearchInterface(First.Get())};
        const auto Check = [&](UObject* Query, int32 Expected)
        {
            const auto Result = Fixture.Search(TEXT("Interfaces"), Values, Query);
            ASSERT_THAT(IsTrue(Result.Executed)); ASSERT_THAT(AreEqual(Expected, Result.Index));
            ASSERT_THAT(AreEqual(Expected != INDEX_NONE, Result.Found)); ASSERT_THAT(IsTrue(Result.InputUnchanged));
        };
        Check(First.Get(), 0); Check(Second.Get(), 2); Check(Missing.Get(), INDEX_NONE); Check(nullptr, 1);
    }
};

TEST_CASE("AngelscriptBind.Bindings.ArraySearch.NativeVectorConstructionConvertsDynamicIntegerInputs", "[Bindings][ArraySearch]")
{
	FBindFixture_RuntimeArraySearchTests_ArraySearch_0 FixtureInstance;
	FixtureInstance.NativeVectorConstructionConvertsDynamicIntegerInputs();
}
TEST_CASE("AngelscriptBind.Bindings.ArraySearch.PrimitiveQueriesFindFirstMatchAndUseNumericFloatEquality", "[Bindings][ArraySearch]")
{
	FBindFixture_RuntimeArraySearchTests_ArraySearch_0 FixtureInstance;
	FixtureInstance.PrimitiveQueriesFindFirstMatchAndUseNumericFloatEquality();
}
TEST_CASE("AngelscriptBind.Bindings.ArraySearch.NativeValueQueriesUseTheElementsEqualityOperator", "[Bindings][ArraySearch]")
{
	FBindFixture_RuntimeArraySearchTests_ArraySearch_0 FixtureInstance;
	FixtureInstance.NativeValueQueriesUseTheElementsEqualityOperator();
}
TEST_CASE("AngelscriptBind.Bindings.ArraySearch.InterfaceQueriesCompareObjectIdentityIncludingNull", "[Bindings][ArraySearch]")
{
	FBindFixture_RuntimeArraySearchTests_ArraySearch_0 FixtureInstance;
	FixtureInstance.InterfaceQueriesCompareObjectIdentityIncludingNull();
}

#endif
