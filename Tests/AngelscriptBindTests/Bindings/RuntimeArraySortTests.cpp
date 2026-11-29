#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include <limits>
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeArraySortTests_ArraySort_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ScalarSortUsesNumericOrderAndPreservesBoundaryValues()
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/array-sort") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
class URuntimeScalarArraySort
{
    UFUNCTION() void I8(TArray<int8>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void I16(TArray<int16>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void I32(TArray<int>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void I64(TArray<int64>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void U8(TArray<uint8>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void U16(TArray<uint16>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void U32(TArray<uint>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void U64(TArray<uint64>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void F32(TArray<float32>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void F64(TArray<float64>& Values, bool Descending) { Values.Sort(Descending); }
    UFUNCTION() void Bools(TArray<bool>& Values, bool Descending) { Values.Sort(Descending); }
}
)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("ScalarSort.as")))));
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASScalarSort_") + Id;
        FAngelscriptRuntime Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeScalarArraySort")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        const auto Check = [&]<typename T>(const TCHAR* Name, const TArray<T>& Input, const TArray<T>& Expected)
        {
            UFunction* Function = Class->FindFunctionByName(Name); ASSERT_THAT(IsNotNull(Function));
            struct FParameters { TArray<T> Values; bool Descending; } Parameters{Input, false};
            for (const bool Descending : {false, true})
            {
                Parameters.Values = Input; Parameters.Descending = Descending;
                Object->ProcessEvent(Function, &Parameters);
                ASSERT_THAT(AreEqual(Expected.Num(), Parameters.Values.Num()));
                for (int32 Index = 0; Index < Expected.Num(); ++Index)
                {
                    const T Actual = Parameters.Values[Index];
                    const T Wanted = Expected[Descending ? Expected.Num() - 1 - Index : Index];
                    if constexpr (std::is_floating_point_v<T>)
                    { ASSERT_THAT(IsTrue(FMath::IsNaN(Wanted) ? FMath::IsNaN(Actual) : Wanted == Actual)); }
                    else { ASSERT_THAT(AreEqual(Wanted, Actual)); }
                }
            }
        };
        Check(TEXT("I8"), TArray<int8>{0, 127, -128, -1, 127}, TArray<int8>{-128, -1, 0, 127, 127});
        Check(TEXT("I16"), TArray<int16>{32767, -32768, 0, -9}, TArray<int16>{-32768, -9, 0, 32767});
        Check(TEXT("I32"), TArray<int32>{MAX_int32, 0, MIN_int32, -1}, TArray<int32>{MIN_int32, -1, 0, MAX_int32});
        Check(TEXT("I64"), TArray<int64>{MAX_int64, 0, MIN_int64, -1}, TArray<int64>{MIN_int64, -1, 0, MAX_int64});
        Check(TEXT("U8"), TArray<uint8>{255, 0, 128, 1}, TArray<uint8>{0, 1, 128, 255});
        Check(TEXT("U16"), TArray<uint16>{65535, 1, 32768, 0}, TArray<uint16>{0, 1, 32768, 65535});
        Check(TEXT("U32"), TArray<uint32>{MAX_uint32, 1, 0x80000000u, 0}, TArray<uint32>{0, 1, 0x80000000u, MAX_uint32});
        Check(TEXT("U64"), TArray<uint64>{MAX_uint64, 1, uint64(1) << 63, 0}, TArray<uint64>{0, 1, uint64(1) << 63, MAX_uint64});
        const float NaN32 = std::numeric_limits<float>::quiet_NaN(), Inf32 = std::numeric_limits<float>::infinity();
        const double NaN64 = std::numeric_limits<double>::quiet_NaN(), Inf64 = std::numeric_limits<double>::infinity();
        Check(TEXT("F32"), TArray<float>{NaN32, 0.0f, -2.5f, Inf32, -0.0f, -Inf32, NaN32}, TArray<float>{-Inf32, -2.5f, 0.0f, -0.0f, Inf32, NaN32, NaN32});
        Check(TEXT("F64"), TArray<double>{NaN64, 0.0, -2.5, Inf64, -0.0, -Inf64, NaN64}, TArray<double>{-Inf64, -2.5, 0.0, -0.0, Inf64, NaN64, NaN64});
        Check(TEXT("Bools"), TArray<bool>{true, false, true, false}, TArray<bool>{false, false, true, true});
        Check(TEXT("I32"), TArray<int32>{}, TArray<int32>{});
        Check(TEXT("I32"), TArray<int32>{17}, TArray<int32>{17});
        TArray<int32> Scrambled, Expected;
        for (int32 Index = 0; Index < 257; ++Index) { Scrambled.Add((Index * 97) % 257); Expected.Add(Index); }
        Check(TEXT("I32"), Scrambled, Expected);
    }
};

TEST_CASE("AngelscriptBind.Bindings.ArraySort.ScalarSortUsesNumericOrderAndPreservesBoundaryValues", "[Bindings][ArraySort]")
{
	FBindFixture_RuntimeArraySortTests_ArraySort_0 FixtureInstance;
	FixtureInstance.ScalarSortUsesNumericOrderAndPreservesBoundaryValues();
}

#endif
