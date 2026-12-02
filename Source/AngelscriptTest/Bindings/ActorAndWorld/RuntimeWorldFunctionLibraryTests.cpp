// Migrated from Legacy/FunctionLibraries/AngelscriptWorldFunctionLibraryTests.cpp (all 2 methods).
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Components/ActorTestSpawner.h"
#include "Engine/LevelStreaming.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeWorldFunctionLibraryTestsPrivate
{
static bool StartModule(FAutomationTestBase& Test, FAngelscriptRuntime& Runtime, const TCHAR* ModuleName, const FString& Source)
{
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-world") / Id);
	if (!IFileManager::Get().MakeDirectory(*Root, true)
		|| !FFileHelper::SaveStringToFile(Source, *(Root / (FString(ModuleName) + TEXT(".as")))))
	{
		Test.AddError(TEXT("Failed to write World FunctionLibrary test script."));
		return false;
	}
	FAngelscriptRuntimeStartupRequest Request{ true, true };
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibWorld_") + Id;
	Runtime.Start(Request);
	if (!Runtime.IsReady())
	{
		Test.AddError(FString::Printf(TEXT("World module '%s' failed: %s"), ModuleName, *Runtime.GetDiagnostic()));
		return false;
	}
	return true;
}

TEST_CLASS_WITH_FLAGS(WorldFunctionLibrary, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(WorldStreamingNullGuards)
	{
		FAngelscriptRuntime Runtime;
		if (!StartModule(*TestRunner, Runtime, TEXT("ASWorldStreamingNullGuards"), TEXT(R"AS(
			int GetStreamingLevelCount(UWorld World)
			{
				return World.GetStreamingLevels().Num();
			}

			bool GetLevelVisibleInEditor(ULevelStreaming Level)
			{
				return Level.GetShouldBeVisibleInEditor();
			}
		)AS")))
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& ContextActor = Spawner.SpawnActor<AActor>();
		UWorld* TestWorld = ContextActor.GetWorld();
		ASSERT_THAT(IsNotNull(TestWorld));
		if (!TestWorld) return;

		ULevelStreamingDynamic* StreamingLevel = NewObject<ULevelStreamingDynamic>(TestWorld, TEXT("FunctionLibraryStreamingLevel"));
		ASSERT_THAT(IsNotNull(StreamingLevel));
		if (!StreamingLevel) return;
		TestWorld->AddStreamingLevel(StreamingLevel);
		ON_SCOPE_EXIT { TestWorld->RemoveStreamingLevel(StreamingLevel); };

		StreamingLevel->SetShouldBeVisibleInEditor(true);
		const int32 NativeCount = TestWorld->GetStreamingLevels().Num();
		const bool bNativeVisible = StreamingLevel->GetShouldBeVisibleInEditor();

		asIScriptEngine* SE = Runtime.GetScriptEngine();
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(SE);
		asIScriptModule* Mod = SE->GetModule("ASWorldStreamingNullGuards");
		ASSERT_THAT(IsNotNull(Engine));
		ASSERT_THAT(IsNotNull(Mod));
		if (!Engine || !Mod) return;

		FAngelscriptEngineScope Scope(*Engine, &ContextActor);

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("GetStreamingLevelCount");
			ASSERT_THAT(IsNotNull(Fn));
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, TestWorld) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(NativeCount, static_cast<int32>(Ctx->GetReturnDWord())));
		}

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("GetLevelVisibleInEditor");
			ASSERT_THAT(IsNotNull(Fn));
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, StreamingLevel) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(bNativeVisible, Ctx->GetReturnByte() != 0));
		}

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("GetStreamingLevelCount");
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, nullptr) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_EXCEPTION), Ctx->Execute()));
			const FString Exc = ANSI_TO_TCHAR(Ctx->GetExceptionString() ? Ctx->GetExceptionString() : "");
			ASSERT_THAT(IsTrue(Exc.Contains(TEXT("Null pointer access"))));
		}

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("GetLevelVisibleInEditor");
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, nullptr) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_EXCEPTION), Ctx->Execute()));
			const FString Exc = ANSI_TO_TCHAR(Ctx->GetExceptionString() ? Ctx->GetExceptionString() : "");
			ASSERT_THAT(IsTrue(Exc.Contains(TEXT("Null pointer access"))));
		}
	}

	TEST_METHOD(WorldStreamingAccess)
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& ContextActor = Spawner.SpawnActor<AActor>();
		UWorld* TestWorld = ContextActor.GetWorld();
		ASSERT_THAT(IsNotNull(TestWorld));
		if (!TestWorld) return;
		ASSERT_THAT(AreEqual(0, TestWorld->GetStreamingLevels().Num()));

		ULevelStreamingDynamic* First = NewObject<ULevelStreamingDynamic>(TestWorld, TEXT("WorldStreamingAccess_First"));
		ULevelStreamingDynamic* Second = NewObject<ULevelStreamingDynamic>(TestWorld, TEXT("WorldStreamingAccess_Second"));
		ASSERT_THAT(IsNotNull(First));
		ASSERT_THAT(IsNotNull(Second));
		TestWorld->AddStreamingLevel(First);
		TestWorld->AddStreamingLevel(Second);
		ON_SCOPE_EXIT
		{
			TestWorld->RemoveStreamingLevel(Second);
			TestWorld->RemoveStreamingLevel(First);
		};

		First->SetShouldBeVisibleInEditor(true);
		Second->SetShouldBeVisibleInEditor(false);
		ASSERT_THAT(AreEqual(2, TestWorld->GetStreamingLevels().Num()));

		FString Source = TEXT(R"AS(
			int VerifyWorldStreamingAccess(UWorld World, ULevelStreaming ExpectedFirst, ULevelStreaming ExpectedSecond)
			{
				int MismatchMask = 0;
				if (World.GetStreamingLevels().Num() != 2) MismatchMask |= 1;
				if (World.GetStreamingLevels().Num() <= 0 || World.GetStreamingLevels()[0] != ExpectedFirst) MismatchMask |= 2;
				if (World.GetStreamingLevels().Num() <= 1 || World.GetStreamingLevels()[1] != ExpectedSecond) MismatchMask |= 4;
				if (ExpectedFirst.GetShouldBeVisibleInEditor() != true) MismatchMask |= 8;
				if (ExpectedSecond.GetShouldBeVisibleInEditor() != false) MismatchMask |= 16;
				return MismatchMask;
			}
		)AS");

		FAngelscriptRuntime Runtime;
		if (!StartModule(*TestRunner, Runtime, TEXT("ASWorldStreamingAccess"), Source)) return;

		asIScriptEngine* SE = Runtime.GetScriptEngine();
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(SE);
		asIScriptModule* Mod = SE->GetModule("ASWorldStreamingAccess");
		asIScriptFunction* Fn = Mod ? Mod->GetFunctionByName("VerifyWorldStreamingAccess") : nullptr;
		ASSERT_THAT(IsNotNull(Engine));
		ASSERT_THAT(IsNotNull(Fn));
		if (!Engine || !Fn) return;

		FAngelscriptEngineScope Scope(*Engine, &ContextActor);
		asIScriptContext* Ctx = SE->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
		ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, TestWorld) >= 0));
		ASSERT_THAT(IsTrue(Ctx->SetArgObject(1, First) >= 0));
		ASSERT_THAT(IsTrue(Ctx->SetArgObject(2, Second) >= 0));
		ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
		ASSERT_THAT(AreEqual(0, static_cast<int32>(Ctx->GetReturnDWord())));
		ASSERT_THAT(IsTrue(First->GetShouldBeVisibleInEditor()));
		ASSERT_THAT(IsFalse(Second->GetShouldBeVisibleInEditor()));
	}
};
}
#endif
