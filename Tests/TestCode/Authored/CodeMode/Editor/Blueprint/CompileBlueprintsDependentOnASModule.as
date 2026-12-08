/**
 * @version v1
 * @summary Recompiles all Blueprints inheriting from classes in a target AngelScript module to verify post-edit compatibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * compile-blueprints-dependent-on-as-module
 */
/**
 * @begin compile-blueprints-dependent-on-as-module
 * @summary Reads TargetASModule from CodeMode session state, locates dependent Blueprints, compiles them, and reports any regressions.
 * @topic CodeMode
 */
FString TargetModule = CodeMode::SessionHas("TargetASModule")
	? CodeMode::SessionGet("TargetASModule")
	: "Gameplay.Characters";

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray CompiledDependents;
int32 DependentCount = 0;
int32 FailedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.GeneratedClass == nullptr)
	{
		continue;
	}

	bool bDependsOnTargetModule = false;
	UClass Cursor = BP.GeneratedClass.GetSuperClass();
	while (Cursor != nullptr)
	{
		if (Cursor.GetScriptModuleName() == TargetModule)
		{
			bDependsOnTargetModule = true;
			break;
		}
		Cursor = Cursor.GetSuperClass();
	}

	if (!bDependsOnTargetModule)
	{
		continue;
	}

	DependentCount += 1;
	FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);
	bool bFailed = CompileReport.ErrorCount > 0 || CompileReport.Status == EBlueprintStatus::BS_Error;
	if (bFailed)
	{
		FailedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
	Entry.SetStringField("status", FString::Format("{}", CompileReport.Status));
	Entry.SetNumberField("errorCount", CompileReport.ErrorCount);
	Entry.SetNumberField("warningCount", CompileReport.WarningCount);
	CompiledDependents.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("targetASModule", TargetModule);
Report.SetNumberField("dependentBlueprintCount", DependentCount);
Report.SetNumberField("failedBlueprintCount", FailedCount);
Report.SetArrayField("compiledDependents", CompiledDependents);

if (FailedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Module {} verification failed: {} of {} dependent Blueprints have compile errors.", TargetModule, FailedCount, DependentCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} Blueprints dependent on AngelScript module {} with zero compile errors.", DependentCount, TargetModule);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
