#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeNativeGlobalsFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString ClassName = TEXT("URuntimeNativeGlobals_") + Id;
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/native-globals") / Id);
		bool Write(const FString& Source) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Source.Replace(TEXT("URuntimeNativeGlobals"), *ClassName), *(Root / TEXT("NativeGlobals.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true}; Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptNativeGlobals_") + Id; return Result;
		}
	};
}

struct FBindFixture_RuntimeNativeGlobalsTests_NativeGlobals_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	template <typename TValue>
	void VerifyReturn(const TCHAR* Source, const TValue& Expected)
	{
		FRuntimeNativeGlobalsFixture Fixture; ASSERT_THAT(IsTrue(Fixture.Write(Source)));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(Fixture.ClassName); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class)); ASSERT_THAT(IsNotNull(Object.Get()));
		UFunction* Function = Class->FindFunctionByName(TEXT("Read")); ASSERT_THAT(IsNotNull(Function));
		struct FReturn { TValue ReturnValue{}; } Parameters;
		if constexpr (std::is_same_v<TValue, FTransform>) Parameters.ReturnValue = FTransform(FVector(101.0, 102.0, 103.0));
		else if constexpr (std::is_same_v<TValue, FVector>) Parameters.ReturnValue = FVector(101.0, 102.0, 103.0);
		else if constexpr (std::is_same_v<TValue, FRotator>) Parameters.ReturnValue = FRotator(101.0, 102.0, 103.0);
		else if constexpr (std::is_same_v<TValue, FName>) Parameters.ReturnValue = FName(TEXT("NativeGlobalReturnNotWritten"));
		else Parameters.ReturnValue = -1234.0;
		ASSERT_THAT(AreEqual(int32(sizeof(FReturn)), int32(Function->ParmsSize)));
		auto Matches = [&]() {
			if constexpr (std::is_same_v<TValue, FTransform>) return Parameters.ReturnValue.Equals(Expected, 0.0);
			else return Parameters.ReturnValue == Expected;
		};
		ASSERT_THAT(IsFalse(Matches(), TEXT("The caller starts with a distinct sentinel; a missing callback cannot pass")));
		Object->ProcessEvent(Function, &Parameters);
		ASSERT_THAT(IsTrue(Matches()));
		Runtime.Stop();
		ASSERT_THAT(IsTrue(Matches(), TEXT("Retiring the runtime leaves the caller's native copy intact")));
	}
	void VectorConstantReturnsAnIndependentNativeValue()
	{
		VerifyReturn(TEXT("class URuntimeNativeGlobals { UFUNCTION() FVector Read() { return FVector::OneVector; } }"), FVector::OneVector);
	}
	void RotatorConstantReturnsAnIndependentNativeValue()
	{
		VerifyReturn(TEXT("class URuntimeNativeGlobals { UFUNCTION() FRotator Read() { return FRotator::ZeroRotator; } }"), FRotator::ZeroRotator);
	}
	void TransformConstantReturnsAnIndependentNativeValue()
	{
		VerifyReturn(TEXT("class URuntimeNativeGlobals { UFUNCTION() FTransform Read() { return FTransform::Identity; } }"), FTransform::Identity);
	}
	void NameNoneCanBeReadByAuthoredSource()
	{
		VerifyReturn(TEXT("class URuntimeNativeGlobals { UFUNCTION() FName Read() { return NAME_None; } }"), FName(NAME_None));
	}
	void SourceDefaultsReadOriginalMathConstants()
	{
		VerifyReturn(TEXT(
			"double Sum(const FVector& Location = FVector::OneVector, const FRotator& Rotation = FRotator::ZeroRotator)"
			" { return Location.X + Location.Y + Location.Z + Rotation.Yaw; }"
			"class URuntimeNativeGlobals { UFUNCTION() double Read() { return Sum(); } }"), 3.0);
	}
};

TEST_CASE("AngelscriptBind.Bindings.NativeGlobals.VectorConstantReturnsAnIndependentNativeValue", "[Bindings][NativeGlobals]")
{
	FBindFixture_RuntimeNativeGlobalsTests_NativeGlobals_0 FixtureInstance;
	FixtureInstance.VectorConstantReturnsAnIndependentNativeValue();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGlobals.RotatorConstantReturnsAnIndependentNativeValue", "[Bindings][NativeGlobals]")
{
	FBindFixture_RuntimeNativeGlobalsTests_NativeGlobals_0 FixtureInstance;
	FixtureInstance.RotatorConstantReturnsAnIndependentNativeValue();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGlobals.TransformConstantReturnsAnIndependentNativeValue", "[Bindings][NativeGlobals]")
{
	FBindFixture_RuntimeNativeGlobalsTests_NativeGlobals_0 FixtureInstance;
	FixtureInstance.TransformConstantReturnsAnIndependentNativeValue();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGlobals.NameNoneCanBeReadByAuthoredSource", "[Bindings][NativeGlobals]")
{
	FBindFixture_RuntimeNativeGlobalsTests_NativeGlobals_0 FixtureInstance;
	FixtureInstance.NameNoneCanBeReadByAuthoredSource();
}
TEST_CASE("AngelscriptBind.Bindings.NativeGlobals.SourceDefaultsReadOriginalMathConstants", "[Bindings][NativeGlobals]")
{
	FBindFixture_RuntimeNativeGlobalsTests_NativeGlobals_0 FixtureInstance;
	FixtureInstance.SourceDefaultsReadOriginalMathConstants();
}

#endif
