/**
 * @version v1
 * @summary Enforces per-class binary disk size ceilings on added and modified uasset and umap files in the active changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:AssetRegistryTags
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-binary-asset-file-size-ceiling
 */
/**
 * @begin gate-changelist-binary-asset-file-size-ceiling
 * @summary Measures disk sizes of changelist packages and rejects oversized binary commits exceeding per-asset-class MB thresholds.
 * @topic CodeMode
 */
TMap<FString, float> MaxSizeMBByClass;
MaxSizeMBByClass.Add("Texture2D", 64.0f);
MaxSizeMBByClass.Add("StaticMesh", 48.0f);
MaxSizeMBByClass.Add("SkeletalMesh", 64.0f);
MaxSizeMBByClass.Add("SoundWave", 24.0f);
MaxSizeMBByClass.Add("Blueprint", 12.0f);
MaxSizeMBByClass.Add("DataTable", 8.0f);
MaxSizeMBByClass.Add("World", 128.0f);
float DefaultCeilingMB = 32.0f;

TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int64 TotalClBytes = 0;
int32 AuditedFiles = 0;
FJsonArray OversizedItems;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString DiskPath = ChangelistFiles[FileIdx];
	if (!DiskPath.EndsWith(".uasset") && !DiskPath.EndsWith(".umap"))
	{
		continue;
	}

	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(DiskPath, PackageName))
	{
		continue;
	}

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(FName(PackageName));
	if (DiskBytes <= 0)
	{
		continue;
	}

	AuditedFiles += 1;
	TotalClBytes += DiskBytes;
	float SizeMB = float(DiskBytes) / (1024.0f * 1024.0f);

	FString PrimaryClass = "Unknown";
	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	if (Assets.Num() > 0)
	{
		PrimaryClass = FString::Format("{}", Assets[0].AssetClassPath.AssetName);
	}

	float AllowedMB = DefaultCeilingMB;
	MaxSizeMBByClass.Find(PrimaryClass, AllowedMB);

	if (SizeMB > AllowedMB)
	{
		FJsonObject Violation;
		Violation.SetStringField("packageName", PackageName);
		Violation.SetStringField("assetClass", PrimaryClass);
		Violation.SetNumberField("sizeMB", SizeMB);
		Violation.SetNumberField("allowedCeilingMB", AllowedMB);
		OversizedItems.AddObject(Violation);
	}
}

bool bGatePassed = OversizedItems.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedBinaryFiles", AuditedFiles);
Report.SetNumberField("totalChangelistMB", float(TotalClBytes) / (1024.0f * 1024.0f));
Report.SetNumberField("oversizedCount", OversizedItems.Num());
Report.SetArrayField("oversizedItems", OversizedItems);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Binary size gate blocked submit: {} changelist files exceed class disk ceilings.", OversizedItems.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Binary size gate passed across {} files ({} MB total).", AuditedFiles, float(TotalClBytes) / (1024.0f * 1024.0f));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
