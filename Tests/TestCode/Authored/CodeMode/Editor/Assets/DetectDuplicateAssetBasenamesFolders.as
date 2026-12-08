/**
 * @version v1
 * @summary Detect colliding asset basenames (case-insensitive) across different /Game folders that cause ambiguous search and soft-path confusion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-duplicate-asset-basenames-folders
 */
/**
 * @begin detect-duplicate-asset-basenames-folders
 * @summary Group /Game assets by lowercase AssetName and report every basename occurring in more than one package path.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true, true);

TMap<FString, FString> FirstSeenPathByName;
TMap<FString, int32> CountByName;
FJsonArray Collisions;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackagePath);
	if (PkgPath.StartsWith("/Game/Developers"))
	{
		continue;
	}

	FString LowerName = FString::Format("{}", Asset.AssetName).ToLower();
	int32 ExistingCount = 0;
	if (!CountByName.Find(LowerName, ExistingCount))
	{
		CountByName.Add(LowerName, 1);
		FirstSeenPathByName.Add(LowerName, Asset.GetObjectPathString());
	}
	else
	{
		CountByName.Add(LowerName, ExistingCount + 1);
		FString FirstPath = "";
		FirstSeenPathByName.Find(LowerName, FirstPath);

		FJsonObject Collision;
		Collision.SetStringField("basename", FString::Format("{}", Asset.AssetName));
		Collision.SetStringField("firstPath", FirstPath);
		Collision.SetStringField("duplicatePath", Asset.GetObjectPathString());
		Collisions.AddObject(Collision);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", AllAssets.Num());
Report.SetNumberField("uniqueBasenames", CountByName.Num());
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

if (Collisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} duplicate asset basename collisions across /Game.", Collisions.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Basename uniqueness audit checked {} assets ({} unique names).", AllAssets.Num(), CountByName.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
