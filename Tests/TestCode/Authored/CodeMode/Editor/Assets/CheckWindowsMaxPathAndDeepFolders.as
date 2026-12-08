/**
 * @version v1
 * @summary Audit on-disk .uasset path lengths against Windows MAX_PATH limits (260 chars) and detect overly deep folder hierarchies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-windows-max-path-and-deep-folders
 */
/**
 * @begin check-windows-max-path-and-deep-folders
 * @summary Combine ProjectContentDir with each /Game package path to flag files exceeding safe Windows path lengths or folder depth limits.
 * @topic CodeMode
 */
FString ContentDir = FPaths::ProjectContentDir();
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true, true);

const int32 WarningPathLength = 220;
const int32 MaxPathLength = 255;
const int32 MaxFolderDepth = 8;

FJsonArray OverLimitPaths;
FJsonArray DeepFolders;
int32 MaxObservedLength = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString PkgName = FString::Format("{}", Asset.PackageName);
	FString RelativePath = PkgName.Replace("/Game/", "");
	FString EstimatedDiskPath = FString::Format("{}{}.uasset", ContentDir, RelativePath);
	int32 PathLen = EstimatedDiskPath.Len();

	if (PathLen > MaxObservedLength)
	{
		MaxObservedLength = PathLen;
	}

	if (PathLen >= WarningPathLength)
	{
		FJsonObject Item;
		Item.SetStringField("package", PkgName);
		Item.SetNumberField("estimatedChars", PathLen);
		Item.SetBoolField("exceedsHardLimit", PathLen >= MaxPathLength);
		OverLimitPaths.AddObject(Item);
	}

	TArray<FString> Segments;
	FString PkgPath = FString::Format("{}", Asset.PackagePath);
	PkgPath.ParseIntoArray(Segments, "/", true);
	if (Segments.Num() > MaxFolderDepth)
	{
		DeepFolders.AddString(PkgName);
	}
}

FJsonObject Report;
Report.SetStringField("projectContentDir", ContentDir);
Report.SetNumberField("scannedAssets", AllAssets.Num());
Report.SetNumberField("maxObservedPathLength", MaxObservedLength);
Report.SetNumberField("overPathWarningCount", OverLimitPaths.Num());
Report.SetNumberField("overDepthLimitCount", DeepFolders.Num());
Report.SetArrayField("overLimitPaths", OverLimitPaths);
Report.SetArrayField("deepFolders", DeepFolders);

if (OverLimitPaths.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} assets at or above {} characters (max observed: {}).", OverLimitPaths.Num(), WarningPathLength, MaxObservedLength);
}
UE_LOGFMT(LogAngelscript, Log, "MAX_PATH audit finished: max estimated disk path length is {} characters.", MaxObservedLength);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
