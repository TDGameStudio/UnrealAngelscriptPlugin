// Editor-only scene, asset sandbox, and cleanup fixture builders for CodeMode test harnesses.
import Angelscript.Memory.CodeModeLib.FixtureBuilders.JsonUtil;
import Angelscript.Memory.CodeModeLib.FixtureBuilders.WorldFixtures;

#if EDITOR
namespace CodeMode
{
	namespace Fixtures
	{
		FString SetupEditorSceneEnvironment()
		{
			UWorld World = CodeMode::Editor::NewTransientLevel();
			CodeMode::Editor::ResetTransactions();

			FString WorldJson = CodeMode::Fixtures::ProvisionStandardSceneActors(World);

			TArray<AActor> TaggedTargets;
			GetAllActorsOfClassWithTag(n"CodeModeTarget", TaggedTargets);

			TArray<AActor> SelectionSubset;
			int32 MaxToSelect = TaggedTargets.Num() < 3 ? TaggedTargets.Num() : 3;
			for (int32 Index = 0; Index < MaxToSelect; ++Index)
			{
				if (TaggedTargets[Index] != nullptr)
				{
					SelectionSubset.Add(TaggedTargets[Index]);
				}
			}

			int32 SelectedCount = CodeMode::Editor::SetSelectedActors(SelectionSubset);
			FString LevelName = CodeMode::Editor::GetCurrentLevelName();
			int32 UndoLen = CodeMode::Editor::GetUndoQueueLength();

			FString Json = "{";
			Json += CodeMode::Json::FieldStr("profile", "EditorSceneLevel") + ",";
			Json += CodeMode::Json::FieldStr("levelName", LevelName) + ",";
			Json += CodeMode::Json::FieldInt("selectedCount", SelectedCount) + ",";
			Json += CodeMode::Json::FieldInt("undoQueueLength", UndoLen) + ",";
			Json += CodeMode::Json::FieldRaw("world", WorldJson);
			Json += "}";
			return Json;
		}

		FString SetupEditorAssetSandboxEnvironment()
		{
			UDataTable DataTable = CodeMode::Editor::CreateFixtureDataTable("DT_CodeModeFixture");
			UMaterialInstanceConstant ParentMic = CodeMode::Editor::CreateFixtureMaterialInstance("MI_CodeModeParent");
			UMaterialInstanceConstant ChildMic = CodeMode::Editor::CreateFixtureMaterialInstance("MI_CodeModeChild", ParentMic);
			UBlueprint ActorBp = CodeMode::Editor::CreateFixtureBlueprint("BP_CodeModeActor", AActor::StaticClass());
			UObjectRedirector Redirector = CodeMode::Editor::CreateFixtureRedirector("RED_CodeModeMaterial", ParentMic);

			int32 CreatedCount = 0;
			if (DataTable != nullptr) CreatedCount += 1;
			if (ParentMic != nullptr) CreatedCount += 1;
			if (ChildMic != nullptr) CreatedCount += 1;
			if (ActorBp != nullptr) CreatedCount += 1;
			if (Redirector != nullptr) CreatedCount += 1;

			TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();

			FString Json = "{";
			Json += CodeMode::Json::FieldStr("profile", "EditorAssetSandbox") + ",";
			Json += CodeMode::Json::FieldStr("fixtureRoot", "/Game/__CodeModeFixtures") + ",";
			Json += CodeMode::Json::FieldInt("createdCount", CreatedCount) + ",";
			Json += CodeMode::Json::FieldBool("hasDataTable", DataTable != nullptr) + ",";
			Json += CodeMode::Json::FieldBool("hasParentMaterialInstance", ParentMic != nullptr) + ",";
			Json += CodeMode::Json::FieldBool("hasChildMaterialInstance", ChildMic != nullptr) + ",";
			Json += CodeMode::Json::FieldBool("hasActorBlueprint", ActorBp != nullptr) + ",";
			Json += CodeMode::Json::FieldBool("hasRedirector", Redirector != nullptr) + ",";
			Json += CodeMode::Json::FieldInt("dirtyPackageCount", DirtyPackages.Num());
			Json += "}";
			return Json;
		}

		FString SetupEditorSceneLevel()
		{
			return SetupEditorSceneEnvironment();
		}

		FString SetupEditorAssetSandbox()
		{
			return SetupEditorAssetSandboxEnvironment();
		}

		FString SetupEditorHybrid()
		{
			FString SceneJson = SetupEditorSceneEnvironment();
			FString AssetJson = SetupEditorAssetSandboxEnvironment();
			return "{\"profile\":\"EditorHybrid\",\"scene\":" + SceneJson + ",\"assets\":" + AssetJson + "}";
		}

		FString CleanupEditorEnvironment()
		{
			CodeMode::Editor::ClearSelection();
			int32 CleanedPackages = CodeMode::Editor::CleanupFixturePackages();
			CodeMode::Editor::ResetTransactions();
			CodeMode::CollectGarbage();

			TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();
			int32 RemainingDirtyFixturePackages = 0;
			for (int32 Index = 0; Index < DirtyPackages.Num(); ++Index)
			{
				if (DirtyPackages[Index].StartsWith("/Game/__CodeModeFixtures"))
				{
					RemainingDirtyFixturePackages += 1;
				}
			}

			CodeMode::Assert(
				RemainingDirtyFixturePackages == 0,
				f"Expected zero dirty /Game/__CodeModeFixtures packages after cleanup, found {RemainingDirtyFixturePackages}.");

			int32 UndoLen = CodeMode::Editor::GetUndoQueueLength();

			FString Json = "{";
			Json += CodeMode::Json::FieldInt("cleanedPackages", CleanedPackages) + ",";
			Json += CodeMode::Json::FieldInt("remainingDirtyFixturePackages", RemainingDirtyFixturePackages) + ",";
			Json += CodeMode::Json::FieldInt("totalDirtyPackages", DirtyPackages.Num()) + ",";
			Json += CodeMode::Json::FieldInt("undoQueueLength", UndoLen) + ",";
			Json += CodeMode::Json::FieldBool("clean", RemainingDirtyFixturePackages == 0);
			Json += "}";
			return Json;
		}
	}
}
#endif
