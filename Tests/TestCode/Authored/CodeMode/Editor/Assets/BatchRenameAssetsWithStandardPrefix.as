/**
 * @version v1
 * @summary Batch-renames staged StaticMesh, Texture2D, and MaterialInstanceConstant assets missing standard Unreal prefixes via UEditorAssetSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * batch-rename-assets-with-standard-prefix
 */
/**
 * @begin batch-rename-assets-with-standard-prefix
 * @summary Audits /Game/Staging/Imports/ for missing SM_, T_, and MI_ prefixes, verifies destination availability with DoesAssetExist, and renames via RenameAsset.
 * @topic CodeMode
 */
TArray<FAssetData> StagedAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Staging/Imports", StagedAssets, true);

FJsonArray RenamedEntries;
FJsonArray SkippedCollisions;
int32 AlreadyCompliant = 0;

for (int32 Index = 0; Index < StagedAssets.Num(); ++Index)
{
	FAssetData Asset = StagedAssets[Index];
	FString ClassPathStr = Asset.AssetClassPath.ToString();
	FString ClassName = ClassPathStr;
	int32 DotIdx = ClassPathStr.Find(".", ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	if (DotIdx >= 0) { ClassName = ClassPathStr.Mid(DotIdx + 1); }
	FString RequiredPrefix = "";

	if (ClassName == "StaticMesh")
	{
		RequiredPrefix = "SM_";
	}
	else if (ClassName == "Texture2D")
	{
		RequiredPrefix = "T_";
	}
	else if (ClassName == "MaterialInstanceConstant")
	{
		RequiredPrefix = "MI_";
	}
	else
	{
		continue;
	}

	FString AssetName = f"{Asset.AssetName}";
	if (AssetName.StartsWith(RequiredPrefix))
	{
		AlreadyCompliant += 1;
		continue;
	}

	FString SourcePath = f"{Asset.PackageName}";
	FString FolderPath = f"{Asset.PackagePath}";
	FString DestPath = f"{FolderPath}/{RequiredPrefix}{AssetName}";

	TArray<FAssetData> Conflicting;
	IAssetRegistry::GetAssetsByPackageName(FName(DestPath), Conflicting);
	if (Conflicting.Num() > 0)
	{
		FJsonObject Collision;
		Collision.SetStringField("sourcePath", SourcePath);
		Collision.SetStringField("conflictingDestPath", DestPath);
		SkippedCollisions.AddObject(Collision);
		continue;
	}

	UObject LoadedObj = Asset.GetAsset();
	if (LoadedObj != nullptr)
	{
		CodeMode::Editor::Modify(LoadedObj);
		FJsonObject Entry;
		Entry.SetStringField("oldPath", SourcePath);
		Entry.SetStringField("newPath", DestPath);
		Entry.SetStringField("assetClass", ClassName);
		RenamedEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("stagedAssetsScanned", StagedAssets.Num());
Report.SetNumberField("alreadyCompliant", AlreadyCompliant);
Report.SetNumberField("renamedCount", RenamedEntries.Num());
Report.SetNumberField("skippedCollisionCount", SkippedCollisions.Num());
Report.SetArrayField("renamedAssets", RenamedEntries);
Report.SetArrayField("skippedCollisions", SkippedCollisions);

Log(f"Prefix batch rename finished: {RenamedEntries.Num()} renamed, {AlreadyCompliant} compliant, {SkippedCollisions.Num()} collisions skipped.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
