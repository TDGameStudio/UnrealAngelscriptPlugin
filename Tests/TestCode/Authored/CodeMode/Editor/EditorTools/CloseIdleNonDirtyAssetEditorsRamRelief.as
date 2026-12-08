/**
 * @version v1
 * @summary Closes non-dirty Blueprint, Material, and Texture asset editors via UAssetEditorSubsystem to reclaim Editor RAM without losing unsaved edits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * close-idle-non-dirty-asset-editors-for-ram-relief
 */
/**
 * @begin close-idle-non-dirty-asset-editors-for-ram-relief
 * @summary Iterates open edited assets, skips dirty packages, and closes clean asset editor tabs via CloseAllEditorsForAsset.
 * @topic CodeMode
 */
UAssetEditorSubsystem AssetEditorSub = UAssetEditorSubsystem::Get();
if (AssetEditorSub == nullptr)
{
	Throw("UAssetEditorSubsystem is unavailable.");
}

TArray<UObject> EditedAssets = AssetEditorSub.GetAllEditedAssets();
FJsonArray ClosedAssets;
FJsonArray SkippedDirtyAssets;
int32 ClosedEditorTabs = 0;

for (int32 Idx = 0; Idx < EditedAssets.Num(); ++Idx)
{
	UObject Asset = EditedAssets[Idx];
	if (Asset == nullptr)
	{
		continue;
	}

	UPackage Pkg = Asset.GetOutermost();
	bool bIsDirty = Pkg != nullptr && Pkg.IsDirty();
	if (bIsDirty)
	{
		SkippedDirtyAssets.AddString(Asset.GetPathName());
		continue;
	}

	FString ClassName = Asset.GetClass().GetName();
	bool bTargetForCleanup = (ClassName == "Blueprint" || ClassName == "Material" || ClassName == "Texture2D" || ClassName == "StaticMesh");
	if (!bTargetForCleanup)
	{
		continue;
	}

	int32 ClosedCount = AssetEditorSub.CloseAllEditorsForAsset(Asset);
	if (ClosedCount > 0)
	{
		ClosedEditorTabs += ClosedCount;
		FJsonObject Item;
		Item.SetStringField("asset", Asset.GetPathName());
		Item.SetStringField("class", ClassName);
		Item.SetNumberField("closedInstances", ClosedCount);
		ClosedAssets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("initialOpenCount", EditedAssets.Num());
Report.SetNumberField("closedAssetCount", ClosedAssets.Num());
Report.SetNumberField("closedEditorTabs", ClosedEditorTabs);
Report.SetNumberField("preservedDirtyCount", SkippedDirtyAssets.Num());
Report.SetArrayField("closedAssets", ClosedAssets);
Report.SetArrayField("preservedDirtyAssets", SkippedDirtyAssets);

UE_LOGFMT(LogAngelscript, Log, "Closed {} clean asset editor tabs across {} assets; preserved {} dirty assets.", ClosedEditorTabs, ClosedAssets.Num(), SkippedDirtyAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
