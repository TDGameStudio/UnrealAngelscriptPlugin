/**
 * @version v1
 * @summary Audits pre-compile EBlueprintStatus across project Blueprints without recompiling or dirtying packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-dirty-and-error-status-blueprints
 */
/**
 * @begin check-dirty-and-error-status-blueprints
 * @summary Inspects loaded Blueprint status values across /Game/ to report assets currently in BS_Error, BS_Dirty, BS_Unknown, or BS_UpToDateWithWarnings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 UpToDateCount = 0;
int32 WarningCount = 0;
int32 DirtyCount = 0;
int32 ErrorCount = 0;
int32 UnknownCount = 0;
FJsonArray UnhealthyBlueprints;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	EBlueprintStatus Status = BlueprintAudit::GetBlueprintStatus(BP);
	if (Status == EBlueprintStatus::BS_UpToDate)
	{
		UpToDateCount += 1;
		continue;
	}

	if (Status == EBlueprintStatus::BS_UpToDateWithWarnings)
	{
		WarningCount += 1;
	}
	else if (Status == EBlueprintStatus::BS_Dirty)
	{
		DirtyCount += 1;
	}
	else if (Status == EBlueprintStatus::BS_Error)
	{
		ErrorCount += 1;
	}
	else
	{
		UnknownCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
	Entry.SetStringField("status", FString::Format("{}", Status));
	UnhealthyBlueprints.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("upToDateCount", UpToDateCount);
Report.SetNumberField("warningCount", WarningCount);
Report.SetNumberField("dirtyCount", DirtyCount);
Report.SetNumberField("errorCount", ErrorCount);
Report.SetNumberField("unknownCount", UnknownCount);
Report.SetArrayField("unhealthyBlueprints", UnhealthyBlueprints);

if (ErrorCount > 0 || DirtyCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Blueprint status audit: {} errors, {} dirty, {} warnings, {} clean.", ErrorCount, DirtyCount, WarningCount, UpToDateCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Blueprint status audit passed: {} clean, {} with warnings.", UpToDateCount, WarningCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
