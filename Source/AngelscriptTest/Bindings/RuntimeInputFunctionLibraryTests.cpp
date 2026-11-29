// Migrated from Legacy/FunctionLibraries/AngelscriptInputFunctionLibraryTests.cpp (all 2 methods).
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeInputFunctionLibraryTestsPrivate
{
static bool StartModule(FAngelscriptRuntime& Runtime, const TCHAR* ModuleName, const FString& Source, FString& OutDiag)
{
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-input") / Id);
	if (!IFileManager::Get().MakeDirectory(*Root, true)
		|| !FFileHelper::SaveStringToFile(Source, *(Root / (FString(ModuleName) + TEXT(".as")))))
	{
		OutDiag = TEXT("Failed to write input test script.");
		return false;
	}
	FAngelscriptRuntimeStartupRequest Request{ true, true };
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibInput_") + Id;
	Runtime.Start(Request);
	OutDiag = Runtime.GetDiagnostic();
	return Runtime.IsReady();
}

TEST_CLASS_WITH_FLAGS(InputFunctionLibrary, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ParameterlessMappingGettersDispatchWithNativeParity)
	{
		FAngelscriptRuntime Runtime;
		FString Diag;
		const bool bOk = StartModule(Runtime, TEXT("ASInput_ParameterlessMappings"), TEXT(R"AS(
			int GetActionMappingCount(UPlayerInput PlayerInput)
			{
				return PlayerInput.GetEngineDefinedActionMappings().Num();
			}

			int GetAxisMappingCount(UPlayerInput PlayerInput)
			{
				return PlayerInput.GetEngineDefinedAxisMappings().Num();
			}
		)AS"), Diag);
		ASSERT_THAT(IsTrue(bOk, *Diag));
		if (!bOk) return;

		UPlayerInput* PlayerInput = NewObject<UPlayerInput>(GetTransientPackage());
		ASSERT_THAT(IsNotNull(PlayerInput));

		asIScriptEngine* SE = Runtime.GetScriptEngine();
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(SE);
		asIScriptModule* Mod = SE->GetModule("ASInput_ParameterlessMappings");
		ASSERT_THAT(IsNotNull(Engine));
		ASSERT_THAT(IsNotNull(Mod));
		if (!Engine || !Mod) return;

		FAngelscriptEngineScope Scope(*Engine);
		auto RunGetter = [&](const char* Name, int32& OutCount) -> bool
		{
			asIScriptFunction* Fn = Mod->GetFunctionByName(Name);
			if (!Fn) return false;
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			if (!Ctx || Ctx->Prepare(Fn) < 0 || Ctx->SetArgObject(0, PlayerInput) < 0 || Ctx->Execute() != asEXECUTION_FINISHED) return false;
			OutCount = static_cast<int32>(Ctx->GetReturnDWord());
			return true;
		};

		int32 ActionCount = INDEX_NONE;
		ASSERT_THAT(IsTrue(RunGetter("GetActionMappingCount", ActionCount)));
		ASSERT_THAT(AreEqual(UPlayerInput::GetEngineDefinedActionMappings().Num(), ActionCount));

		int32 AxisCount = INDEX_NONE;
		ASSERT_THAT(IsTrue(RunGetter("GetAxisMappingCount", AxisCount)));
		ASSERT_THAT(AreEqual(UPlayerInput::GetEngineDefinedAxisMappings().Num(), AxisCount));
	}

	TEST_METHOD(LegacyMappingGetterArgumentsDoNotCompile)
	{
		FAngelscriptRuntime Runtime;
		FString Diag;
		const bool bOk = StartModule(Runtime, TEXT("ASInput_LegacyMappingArguments"), TEXT(R"AS(
			void UseLegacyMappingArguments(UPlayerInput PlayerInput)
			{
				PlayerInput.GetEngineDefinedActionMappings(n"LegacyAction");
				PlayerInput.GetEngineDefinedAxisMappings(n"LegacyAxis");
			}
		)AS"), Diag);
		ASSERT_THAT(IsFalse(bOk, TEXT("Legacy UPlayerInput mapping getter arguments should be rejected")));
		ASSERT_THAT(IsTrue(Diag.Contains(TEXT("GetEngineDefinedActionMappings"))
			|| Diag.Contains(TEXT("GetEngineDefinedAxisMappings"))
			|| !Diag.IsEmpty()));
	}
};
}
#endif
