/**
 * @version v1
 * @summary Validates DatasmithScene asset source file paths and MD5 hashes against on-disk CAD files to detect stale reimport drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * validate-dsm-scene-reimport-source-hash-drift
 */
/**
 * @begin validate-dsm-scene-reimport-source-hash-drift
 * @summary Compares stored FAssetImportInfo MD5 hashes on UDatasmithScene assets against current source files on disk to flag missing or modified CAD scenes.
 * @topic CodeMode
 */
TArray<FAssetData> SceneAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Datasmith"), SceneAssets, true);

int32 ScenesChecked = 0;
int32 MissingSourceCount = 0;
int32 HashDriftCount = 0;
int32 UpToDateCount = 0;
FJsonArray DriftFindings;

for (int32 Index = 0; Index < SceneAssets.Num(); ++Index)
{
	FAssetData Asset = SceneAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("DatasmithScene"))
	{
		continue;
	}

	UObject SceneObj = Asset.GetAsset();
	if (SceneObj == nullptr)
	{
		continue;
	}

	ScenesChecked += 1;
	FString SourceFilePath;
	FString StoredMd5;
	DatasmithAudit::GetSceneImportSourceInfo(SceneObj, SourceFilePath, StoredMd5);

	bool bSourceExists = !SourceFilePath.IsEmpty() && FPaths::FileExists(SourceFilePath);
	if (!bSourceExists)
	{
		MissingSourceCount += 1;
		FJsonObject Miss;
		Miss.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Miss.SetStringField("sourcePath", SourceFilePath);
		Miss.SetStringField("status", "missing_source_file");
		DriftFindings.AddObject(Miss);
		continue;
	}

	FString DiskMd5 = EditorFileUtils::ComputeFileMd5(SourceFilePath);
	if (!StoredMd5.IsEmpty() && DiskMd5 != StoredMd5)
	{
		HashDriftCount += 1;
		FJsonObject Drift;
		Drift.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Drift.SetStringField("sourcePath", SourceFilePath);
		Drift.SetStringField("storedMd5", StoredMd5);
		Drift.SetStringField("diskMd5", DiskMd5);
		Drift.SetStringField("status", "reimport_required");
		DriftFindings.AddObject(Drift);
	}
	else
	{
		UpToDateCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scenesChecked", ScenesChecked);
Report.SetNumberField("upToDateCount", UpToDateCount);
Report.SetNumberField("hashDriftCount", HashDriftCount);
Report.SetNumberField("missingSourceCount", MissingSourceCount);
Report.SetArrayField("findings", DriftFindings);

if (HashDriftCount > 0 || MissingSourceCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Datasmith reimport sync audit found {} stale scenes needing reimport and {} missing source files.", HashDriftCount, MissingSourceCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} DatasmithScene assets match their upstream CAD source files.", ScenesChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
