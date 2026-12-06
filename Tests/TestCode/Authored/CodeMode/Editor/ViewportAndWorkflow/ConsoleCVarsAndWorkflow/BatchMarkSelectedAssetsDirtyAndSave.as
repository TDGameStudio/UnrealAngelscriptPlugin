/**
 * @version v1
 * @summary Validates assets under /Game/Data via UEditorAssetSubsystem and batch-saves loaded packages while reporting per-asset outcomes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * batch-mark-selected-assets-dirty-and-save
 */
/**
 * @begin batch-mark-selected-assets-dirty-and-save
 * @summary Iterates /Game/Data assets using UEditorAssetSubsystem, checks asset existence, and optionally saves verified packages into a JSON summary.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
if (AssetSub == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable in the current context.");
}

bool bExecuteSave = false;
TArray<FAssetData> DataAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Data", DataAssets, true);

int32 VerifiedExists = 0;
int32 SavedCount = 0;
int32 FailedCount = 0;
FJsonArray FailedPaths;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FString AssetPath = DataAssets[Index].PackageName.ToString();
	if (!AssetSub.DoesAssetExist(AssetPath))
	{
		FailedCount += 1;
		FailedPaths.AddString(AssetPath);
		continue;
	}

	VerifiedExists += 1;
	if (bExecuteSave)
	{
		bool bSaved = AssetSub.SaveAsset(AssetPath, true);
		if (bSaved)
		{
			SavedCount += 1;
		}
		else
		{
			FailedCount += 1;
			FailedPaths.AddString(AssetPath);
			Warning(f"Failed to save data asset: {AssetPath}");
		}
	}
}

FJsonObject Report;
Report.SetBoolField("dryRun", !bExecuteSave);
Report.SetNumberField("discoveredCount", DataAssets.Num());
Report.SetNumberField("verifiedExistsCount", VerifiedExists);
Report.SetNumberField("savedCount", SavedCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetArrayField("failedPaths", FailedPaths);

Log(f"Data asset save pass (dryRun={!bExecuteSave}): verified={VerifiedExists}, saved={SavedCount}, failed={FailedCount}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
