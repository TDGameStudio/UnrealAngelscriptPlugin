/**
 * @version v1
 * @summary Refreshes all Blueprint graph nodes and recompiles Blueprints dependent on a hot-reloaded AngelScript module.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * refresh-all-nodes-after-as-hot-reload
 */
/**
 * @begin refresh-all-nodes-after-as-hot-reload
 * @summary Calls BlueprintAudit::RefreshAllNodes and BlueprintAudit::CompileWithReport on Blueprints tied to a reloaded AS module and reports broken pins.
 * @topic CodeMode
 */
FString ReloadedModule = CodeMode::SessionHas("ReloadedASModule")
	? CodeMode::SessionGet("ReloadedASModule")
	: "Gameplay.Weapons";

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray RefreshedResults;
int32 RefreshedCount = 0;
int32 BrokenAfterRefreshCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.GeneratedClass == nullptr)
	{
		continue;
	}

	bool bMatchesModule = false;
	UClass Cursor = BP.GeneratedClass.GetSuperClass();
	while (Cursor != nullptr)
	{
		if (Cursor.GetScriptModuleName() == ReloadedModule)
		{
			bMatchesModule = true;
			break;
		}
		Cursor = Cursor.GetSuperClass();
	}

	if (!bMatchesModule)
	{
		continue;
	}

	RefreshedCount += 1;
	int32 ReconstructedNodes = BlueprintAudit::RefreshAllNodes(BP);
	FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);

	if (CompileReport.ErrorCount > 0)
	{
		BrokenAfterRefreshCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
	Entry.SetNumberField("reconstructedNodes", ReconstructedNodes);
	Entry.SetStringField("status", f"{CompileReport.Status}");
	Entry.SetNumberField("errorCount", CompileReport.ErrorCount);
	Entry.SetNumberField("warningCount", CompileReport.WarningCount);
	RefreshedResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("reloadedModule", ReloadedModule);
Report.SetNumberField("refreshedBlueprintCount", RefreshedCount);
Report.SetNumberField("brokenAfterRefreshCount", BrokenAfterRefreshCount);
Report.SetArrayField("results", RefreshedResults);

if (BrokenAfterRefreshCount > 0)
{
	Warning(f"Hot-reload refresh for {ReloadedModule}: {BrokenAfterRefreshCount} of {RefreshedCount} Blueprints have compile errors.");
}
else
{
	Log(f"Refreshed and compiled {RefreshedCount} Blueprints for module {ReloadedModule} cleanly.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
