#include "TestHarness.h"

#include "Core/AngelscriptBinds.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace
{
	struct FBindSmokeFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/bind-tests-migration/smoke") / Id);

		~FBindSmokeFixture()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}

		bool Write(const FString& FileName, const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / FileName));
		}

		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result;
			Result.bHostModulesReady = true;
			Result.bEngineInitialized = true;
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptBindSmoke_") + Id;
			return Result;
		}
	};
}

TEST_CASE("AngelscriptBind.Smoke.ProcessHostCollectionFreezesWithAllRuntimeBinds", "[Smoke][Bootstrap]")
{
	const TArray<FAngelscriptBindMetadata> Metadata = FAngelscriptBind::GetRegisteredBindMetadata();
	CHECK(Metadata.Num() >= 250);
	REQUIRE(FAngelscriptBind::GetProcessHostCollection() != nullptr);
}

TEST_CASE("AngelscriptBind.Smoke.UObjectAndTArrayRoundTripThroughProcessEvent", "[Smoke][CoreUObject][TArray]")
{
	FBindSmokeFixture Fixture;
	REQUIRE(Fixture.Write(
		TEXT("SmokeArray.as"),
		TEXT(
			"class USmokeArrayRunner\n"
			"{\n"
			"    UFUNCTION()\n"
			"    TArray<int> AppendDouble(const TArray<int>& Input)\n"
			"    {\n"
			"        TArray<int> Output = TArray<int>(Input);\n"
			"        int Sum = 0;\n"
			"        for (int i = 0; i < Output.Num(); ++i)\n"
			"        {\n"
			"            Sum += Output[i];\n"
			"        }\n"
			"        Output.Add(Sum * 2);\n"
			"        return Output;\n"
			"    }\n"
			"}\n")));

	FAngelscriptRuntime Runtime;
	Runtime.Start(Fixture.Request());
	INFO("Diagnostic: " << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
	REQUIRE(Runtime.IsReady());

	UClass* ScriptClass = Runtime.FindScriptClass(TEXT("USmokeArrayRunner"));
	REQUIRE(ScriptClass != nullptr);

	TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), ScriptClass));
	REQUIRE(Instance.IsValid());

	UFunction* AppendDouble = ScriptClass->FindFunctionByName(TEXT("AppendDouble"));
	REQUIRE(AppendDouble != nullptr);

	struct FParams
	{
		TArray<int32> Input;
		TArray<int32> ReturnValue;
	} Params{ { 3, 7 }, {} };

	Instance->ProcessEvent(AppendDouble, &Params);
	REQUIRE(Params.ReturnValue.Num() == 3);
	CHECK(Params.ReturnValue[0] == 3);
	CHECK(Params.ReturnValue[1] == 7);
	CHECK(Params.ReturnValue[2] == 20);

	Instance.Reset();
	CollectGarbage(RF_NoFlags, true);
	Runtime.Stop();
}
