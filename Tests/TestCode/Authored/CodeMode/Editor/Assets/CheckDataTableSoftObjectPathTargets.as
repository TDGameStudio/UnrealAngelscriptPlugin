/**
 * @version v1
 * @summary Audits DataTable assets under /Game/Data/Tables/ to verify that all referenced SoftObjectPath targets exist on disk via UEditorAssetSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-data-table-soft-object-path-targets
 */
/**
 * @begin check-data-table-soft-object-path-targets
 * @summary Iterates DataTable assets in /Game/Data/Tables/, extracts SoftObjectPaths tag entries, and validates each target package with DoesAssetExist.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for DataTable SoftObjectPath validation.");
}

TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data/Tables"), TableAssets, true);

int32 TablesAudited = 0;
int32 SoftPathsChecked = 0;
FJsonArray BrokenTargets;

for (int32 Index = 0; Index < TableAssets.Num(); ++Index)
{
	FAssetData Asset = TableAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("DataTable"))
	{
		continue;
	}

	TablesAudited += 1;
	FString SoftPathsRaw;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("SoftObjectPaths"), SoftPathsRaw) || SoftPathsRaw.IsEmpty())
	{
		continue;
	}

	TArray<FString> PathEntries;
	SoftPathsRaw.ParseIntoArray(PathEntries, ",", true);
	for (int32 PathIdx = 0; PathIdx < PathEntries.Num(); ++PathIdx)
	{
		FString Candidate = PathEntries[PathIdx].TrimStartAndEnd();
		if (!Candidate.StartsWith("/Game/"))
		{
			continue;
		}

		int32 DotIdx = Candidate.Find(".");
		FString PackagePath = DotIdx > 0 ? Candidate.Left(DotIdx) : Candidate;
		SoftPathsChecked += 1;

		if (!AssetSubsys.DoesAssetExist(PackagePath))
		{
			FJsonObject Broken;
			Broken.SetStringField("dataTable", FString::Format("{}", Asset.PackageName));
			Broken.SetStringField("softObjectPath", Candidate);
			Broken.SetStringField("missingPackage", PackagePath);
			BrokenTargets.AddObject(Broken);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("dataTablesAudited", TablesAudited);
Report.SetNumberField("softPathsChecked", SoftPathsChecked);
Report.SetNumberField("brokenTargetCount", BrokenTargets.Num());
Report.SetArrayField("brokenTargets", BrokenTargets);

if (BrokenTargets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DataTable SoftObjectPath audit found {} broken target references across {} tables.", BrokenTargets.Num(), TablesAudited);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} DataTable SoftObjectPath targets across {} tables exist cleanly.", SoftPathsChecked, TablesAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
