#include "Misc/AutomationTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/SceneComponent.h"
#include "Core/AngelscriptApiSearch.h"
#include "Core/AngelscriptEditorCodeModeHook.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptCodeMode.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Engine/World.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/OutputDevice.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

namespace EditorCodeModeTransactionTests_Private
{
	static FString LoadCaseCode(const TCHAR* FileTag, const TCHAR* VersionTag)
	{
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}
		const AngelscriptTest::FAngelscriptTestSourceResult Res = Catalog.Get(FileTag, VersionTag);
		if (!Res.IsSuccess() || Res.GetCase() == nullptr)
		{
			return FString();
		}
		const AngelscriptTest::FAngelscriptTestSource Src = Res.GetCase()->GetSource();
		const TConstArrayView<uint8> Bytes = Src.GetBytes();
		const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Conv.Length(), Conv.Get());
	}

	static FString FormatDiagnostics(const FAngelscriptCodeModeResult& Res)
	{
		FString Out = Res.ErrorMessage;
		for (const FAngelscriptCodeModeDiagnostic& D : Res.Diagnostics)
		{
			Out += FString::Printf(TEXT(" | [%d:%d] %s"), D.UserRow, D.Column, *D.Message);
		}
		return Out;
	}

	class FCaptureOutputDevice final : public FOutputDevice
	{
	public:
		TArray<FString> Lines;
		virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			Lines.Add(FString(V));
		}
	};
}

TEST_CLASS_WITH_FLAGS(
	EditorCodeModeTransactionTests,
	"Angelscript.UnitTest.Editor.CodeMode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(MutateModeCreatesUndoableTransactionAndReadOnlyCreatesNone)
	{
		using namespace EditorCodeModeTransactionTests_Private;

		const FString TempRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeEditor_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
		IFileManager::Get().MakeDirectory(*TempRoot, true);
		FFileHelper::SaveStringToFile(TEXT("void __CodeModeSeed() {}\n"), *(TempRoot / TEXT("Seed.as")));
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*TempRoot, false, true); };

		FAngelscriptEngineStartupRequest StartupReq;
		StartupReq.bHostModulesReady = true;
		StartupReq.bEngineInitialized = true;
		StartupReq.SourceRoots.Add(TempRoot);
		StartupReq.ScriptPackageName = TEXT("/Script/ASCodeModeEditor_Tx");
		StartupReq.bEnableModuleCache = false;

		FAngelscriptEngine Engine;
		Engine.Start(StartupReq);
		ON_SCOPE_EXIT { Engine.Stop(); };
		ASSERT_THAT(IsTrue(Engine.IsReady(), TEXT("Engine ready for Code Mode Editor test")));

		UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(TEXT("CodeModeEditorTxWorld")));
		ASSERT_THAT(IsNotNull(World, TEXT("Editor test world created")));
		ON_SCOPE_EXIT { World->DestroyWorld(false); };

		AActor* Actor = World->SpawnActor<AActor>();
		ASSERT_THAT(IsNotNull(Actor, TEXT("Test actor spawned")));
		USceneComponent* RootComp = NewObject<USceneComponent>(Actor, TEXT("TestRoot"));
		RootComp->SetFlags(RF_Transactional);
		Actor->SetRootComponent(RootComp);
		RootComp->RegisterComponent();
		Actor->SetFlags(RF_Transactional);
		Actor->Tags.Add(FName(TEXT("CodeModeUndoTarget")));
		const FVector OriginalScale = Actor->GetActorScale3D();

		// 1. ReadOnly snippet from EditorTransactionUndoRedo.as creates zero transactions
		const FString ReadCode = LoadCaseCode(TEXT("CodeMode/EditorTransactionUndoRedo"), TEXT("editor-readonly-actor-query"));
		ASSERT_THAT(IsFalse(ReadCode.IsEmpty(), TEXT("Loaded editor-readonly-actor-query")));
		const int32 UndoCountBeforeRead = (GEditor && GEditor->Trans) ? GEditor->Trans->GetQueueLength() : 0;
		{
			FAngelscriptCodeModeRequest ReadReq = FAngelscriptCodeModeRequest::ForCodeMode(
				ReadCode,
				EAngelscriptCodeModeSourceMode::Statements,
				EAngelscriptCodeModeAccess::ReadOnly);
			ReadReq.WorldContextObject = World;
			const FAngelscriptCodeModeResult ReadRes = FAngelscriptCodeModeRunner::Execute(Engine, ReadReq);
			ASSERT_THAT(IsTrue(ReadRes.bSucceeded, *FormatDiagnostics(ReadRes)));
			ASSERT_THAT(IsTrue(ReadRes.ResultPayload.Contains(TEXT("\"inspectedActors\":1")), TEXT("ReadOnly inspected 1 tagged actor")));
		}
		if (GEditor && GEditor->Trans)
		{
			ASSERT_THAT(AreEqual(UndoCountBeforeRead, GEditor->Trans->GetQueueLength(), TEXT("ReadOnly creates zero undo transactions")));
		}

		// 2. Mutate snippet from EditorTransactionUndoRedo.as modifies actor inside FScopedTransaction -> Undo restores scale
		const FString MutateCode = LoadCaseCode(TEXT("CodeMode/EditorTransactionUndoRedo"), TEXT("editor-mutate-actor-and-root-component"));
		ASSERT_THAT(IsFalse(MutateCode.IsEmpty(), TEXT("Loaded editor-mutate-actor-and-root-component")));
		{
			FAngelscriptCodeModeRequest MutateReq = FAngelscriptCodeModeRequest::ForCodeMode(
				MutateCode,
				EAngelscriptCodeModeSourceMode::Statements,
				EAngelscriptCodeModeAccess::Mutate);
			MutateReq.WorldContextObject = World;
			MutateReq.TransactionDescription = TEXT("CodeMode Scale Test");
			const FAngelscriptCodeModeResult MutateRes = FAngelscriptCodeModeRunner::Execute(Engine, MutateReq);
			ASSERT_THAT(IsTrue(MutateRes.bSucceeded, *FormatDiagnostics(MutateRes)));
			ASSERT_THAT(IsTrue(Actor->GetActorScale3D().Equals(FVector(3.0, 3.0, 3.0)), TEXT("Actor scale mutated to 3,3,3")));

			if (GEditor && GEditor->Trans)
			{
				GEditor->UndoTransaction(false);
				ASSERT_THAT(IsTrue(Actor->GetActorScale3D().Equals(OriginalScale), TEXT("Undo restored original actor scale")));
			}
		}

		// 3. Console commands as.CodeMode.Eval and as.CodeMode.Search are registered and functional
		{
			IConsoleObject* EvalObj = IConsoleManager::Get().FindConsoleObject(TEXT("as.CodeMode.Eval"));
			IConsoleObject* SearchObj = IConsoleManager::Get().FindConsoleObject(TEXT("as.CodeMode.Search"));
			IConsoleCommand* EvalCmd = EvalObj != nullptr ? EvalObj->AsCommand() : nullptr;
			IConsoleCommand* SearchCmd = SearchObj != nullptr ? SearchObj->AsCommand() : nullptr;
			ASSERT_THAT(IsNotNull(EvalCmd, TEXT("as.CodeMode.Eval console command registered")));
			ASSERT_THAT(IsNotNull(SearchCmd, TEXT("as.CodeMode.Search console command registered")));

			FAngelscriptEngineScope Scope(Engine, World);
			FCaptureOutputDevice EvalOut;
			EvalCmd->Execute({ TEXT("CodeMode::Emit(\"console-ok\");") }, World, EvalOut);
			ASSERT_THAT(IsTrue(
				EvalOut.Lines.ContainsByPredicate([](const FString& L) { return L.Contains(TEXT("console-ok")); }),
				TEXT("as.CodeMode.Eval executed and logged payload")));

			FCaptureOutputDevice SearchOut;
			SearchCmd->Execute({ TEXT("Emit") }, World, SearchOut);
			ASSERT_THAT(IsTrue(
				SearchOut.Lines.ContainsByPredicate([](const FString& L) { return L.Contains(TEXT("Emit")); }),
				TEXT("as.CodeMode.Search returned matching API entries")));
		}
	}

	TEST_METHOD(EditorNamespacePrimitivesFixtureSandboxAndRollbackOnFailure)
	{
		using namespace EditorCodeModeTransactionTests_Private;

		const FString TempRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeEditorPrim_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
		const FString ArtifactDir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeEditorArt_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
		const FString LibDir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeEditorLib_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)));
		IFileManager::Get().MakeDirectory(*TempRoot, true);
		IFileManager::Get().MakeDirectory(*ArtifactDir, true);
		IFileManager::Get().MakeDirectory(*LibDir, true);
		FFileHelper::SaveStringToFile(TEXT("void __CodeModeSeed() {}\n"), *(TempRoot / TEXT("Seed.as")));
		FFileHelper::SaveStringToFile(
			TEXT("namespace CodeMode\n{\n\tnamespace Editor\n\t{\n\t\tFString CustomEditorHelper()\n\t\t{\n\t\t\treturn \"EditorAsExtOk\";\n\t\t}\n\t}\n}\n"),
			*(LibDir / TEXT("EditorExtHelper.as")));
		ON_SCOPE_EXIT
		{
			FAngelscriptEditorCodeModeHook::CleanupTrackedFixturePackages();
			IFileManager::Get().DeleteDirectory(*TempRoot, false, true);
			IFileManager::Get().DeleteDirectory(*ArtifactDir, false, true);
			IFileManager::Get().DeleteDirectory(*LibDir, false, true);
		};

		FAngelscriptEngineStartupRequest StartupReq;
		StartupReq.bHostModulesReady = true;
		StartupReq.bEngineInitialized = true;
		StartupReq.SourceRoots.Add(TempRoot);
		StartupReq.ScriptPackageName = TEXT("/Script/ASCodeModeEditor_Prim");
		StartupReq.bEnableModuleCache = false;

		FAngelscriptEngine Engine;
		Engine.Start(StartupReq);
		ON_SCOPE_EXIT { Engine.Stop(); };
		ASSERT_THAT(IsTrue(Engine.IsReady(), TEXT("Engine ready for Editor primitives test")));

		FString LoadErr;
		ASSERT_THAT(IsTrue(FAngelscriptCodeModeRunner::LoadLibraryRoot(Engine, LibDir, nullptr, &LoadErr), *LoadErr));

		// 1. FAngelscriptApiSearch discovers both C++ CodeMode::Editor::* and AS-extended CodeMode::Editor::CustomEditorHelper
		{
			FAngelscriptApiSearchRequest SearchReq;
			SearchReq.Query = TEXT("CodeMode::Editor::");
			SearchReq.Kind = EAngelscriptApiSearchKind::GlobalFunction;
			SearchReq.Limit = 100;
			const FAngelscriptApiSearchResult SearchRes = FAngelscriptApiSearch::Search(Engine, SearchReq);
			ASSERT_THAT(IsTrue(SearchRes.TotalMatches >= 10, TEXT("Discovered CodeMode::Editor::* primitives")));
			const bool bFoundExt = SearchRes.Entries.ContainsByPredicate([](const FAngelscriptApiSearchEntry& E)
			{
				return E.Name == TEXT("CustomEditorHelper");
			});
			ASSERT_THAT(IsTrue(bFoundExt, TEXT("Discovered AS-extended CodeMode::Editor::CustomEditorHelper")));
		}

		// 2. Fixture asset sandbox + screenshot graceful NullRHI receipt + AS extension call + cleanup leaves zero dirty fixture packages
		{
			const FString Code = TEXT(
				"UDataTable DT = CodeMode::Editor::CreateFixtureDataTable(\"SmokeDT\");\n"
				"UMaterialInstanceConstant MIC = CodeMode::Editor::CreateFixtureMaterialInstance(\"SmokeMIC\", nullptr);\n"
				"UBlueprint BP = CodeMode::Editor::CreateFixtureBlueprint(\"SmokeBP\", nullptr);\n"
				"CodeMode::RecordCheck(\"fixtures_created\", DT != nullptr && MIC != nullptr && BP != nullptr, \"{}\");\n"
				"FString Shot = CodeMode::Editor::CaptureViewportScreenshot(\"screenshots/smoke.png\");\n"
				"CodeMode::RecordCheck(\"screenshot_receipt\", Shot.Contains(\"captured\"), Shot);\n"
				"int32 Cleaned = CodeMode::Editor::CleanupFixturePackages();\n"
				"CodeMode::RecordCheck(\"fixtures_cleaned\", Cleaned >= 3, \"{}\");\n"
				"FString Ext = CodeMode::Editor::CustomEditorHelper();\n"
				"CodeMode::SetResultJson(Ext + \"|\" + Shot);\n");

			FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(Code);
			Req.ArtifactRootDir = ArtifactDir;
			const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
			ASSERT_THAT(IsTrue(Res.bSucceeded, *FormatDiagnostics(Res)));
			ASSERT_THAT(IsTrue(Res.ResultPayload.Contains(TEXT("EditorAsExtOk")), TEXT("AS extension executed")));
			ASSERT_THAT(AreEqual(0, Res.FailedCheckCount, TEXT("All Editor primitive checks passed")));
			ASSERT_THAT(AreEqual(0, Res.LingeringExternalRefCount, TEXT("Zero lingering external refs")));
		}

		// 3. Console commands as.CodeMode.Exec and as.CodeMode.RunFile exist
		{
			ASSERT_THAT(IsNotNull(IConsoleManager::Get().FindConsoleObject(TEXT("as.CodeMode.Exec")), TEXT("as.CodeMode.Exec registered")));
			ASSERT_THAT(IsNotNull(IConsoleManager::Get().FindConsoleObject(TEXT("as.CodeMode.RunFile")), TEXT("as.CodeMode.RunFile registered")));
		}
	}
};

#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
