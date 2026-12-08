/**
 * @version v1
 * @summary Audits UPrimaryDataAsset GetPrimaryAssetId values across /Game to catch invalid IDs and duplicate PrimaryAssetId collisions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetManagerInspect
 *
 * check-primary-data-asset-id-collisions
 */
/**
 * @begin check-primary-data-asset-id-collisions
 * @summary Evaluates GetPrimaryAssetId on every scanned UPrimaryDataAsset and reports invalid IDs or duplicate Type:Name keys.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TMap<FString, FString> IdToFirstAssetPath;
FJsonArray InvalidIds;
FJsonArray Collisions;
int32 ScannedPrimaryAssets = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPrimaryDataAsset PrimaryAsset = Cast<UPrimaryDataAsset>(Assets[Index].GetAsset());
	if (PrimaryAsset == nullptr)
	{
		continue;
	}

	ScannedPrimaryAssets += 1;
	FPrimaryAssetType AssetType = FPrimaryAssetType(PrimaryAsset.GetClass().GetName());
	FPrimaryAssetId AssetId = FPrimaryAssetId(AssetType, PrimaryAsset.GetName());
	FString AssetPath = PrimaryAsset.GetPathName();

	if (!AssetId.IsValid())
	{
		InvalidIds.AddString(AssetPath);
		continue;
	}

	FString IdString = FString::Format("{}:{}", AssetType.GetName(), PrimaryAsset.GetName());
	FString ExistingPath;
	if (IdToFirstAssetPath.Find(IdString, ExistingPath))
	{
		FJsonObject Collision;
		Collision.SetStringField("primaryAssetId", IdString);
		Collision.SetStringField("firstAssetPath", ExistingPath);
		Collision.SetStringField("collidingAssetPath", AssetPath);
		Collisions.AddObject(Collision);
	}
	else
	{
		IdToFirstAssetPath.Add(IdString, AssetPath);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPrimaryAssets", ScannedPrimaryAssets);
Report.SetNumberField("uniqueValidIds", IdToFirstAssetPath.Num());
Report.SetNumberField("invalidIdCount", InvalidIds.Num());
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("invalidIds", InvalidIds);
Report.SetArrayField("collisions", Collisions);

if (InvalidIds.Num() > 0 || Collisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} invalid PrimaryAssetIds and {} ID collisions across {} assets.", InvalidIds.Num(), Collisions.Num(), ScannedPrimaryAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UPrimaryDataAsset instances expose unique, valid PrimaryAssetIds.", ScannedPrimaryAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
