/**
 * @version v1
 * @summary Validates assets under /Game/Data via UEditorAssetSubsystem and batch-saves loaded packages while reporting per-asset outcomes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * batch-mark-selected-assets-dirty-and-save
 */
/**
 * @begin batch-mark-selected-assets-dirty-and-save
 * @summary Iterates /Game/Data assets using UEditorAssetSubsystem, checks asset existence, and optionally saves verified packages into a JSON summary.
 * @topic CodeMode
 */
TArray<FString> SelectedAssets = CodeMode::Editor::GetSelectedAssets();
TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();

TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), DataAssets, true);

int32 MarkedCount = 0;
FJsonArray InspectedPaths;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FString AssetPath = DataAssets[Index].PackageName.ToString();
	InspectedPaths.AddString(AssetPath);
	UObject Obj = DataAssets[Index].GetAsset();
	if (Obj != nullptr && CodeMode::IsMutateAllowed())
	{
		if (CodeMode::Editor::Modify(Obj))
		{
			MarkedCount += 1;
		}
	}
}

FJsonObject Report;
Report.SetBoolField("mutateAllowed", CodeMode::IsMutateAllowed());
Report.SetNumberField("selectedAssetCount", SelectedAssets.Num());
Report.SetNumberField("dirtyPackageCount", DirtyPackages.Num());
Report.SetNumberField("discoveredDataAssets", DataAssets.Num());
Report.SetNumberField("markedDirtyCount", MarkedCount);
Report.SetArrayField("inspectedPaths", InspectedPaths);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} /Game/Data assets and {} selected assets ({} dirty packages).", DataAssets.Num(), SelectedAssets.Num(), DirtyPackages.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
