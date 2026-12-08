/**
 * @version v1
 * @summary Audits plugin content mount points to detect stray assets placed directly at the plugin content root instead of organized subfolders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * verify-plugin-asset-naming-and-root-structure
 */
/**
 * @begin verify-plugin-asset-naming-and-root-structure
 * @summary Inspects package paths under every non-Engine plugin mount point and flags assets lacking at least one subfolder below /<PluginMount>/.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAllAssets(AllAssets);

int32 PluginAssetsScanned = 0;
FJsonArray RootDumpedAssets;
TMap<FString, int32> RootDumpByPlugin;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString PkgStr = FString::Format("{}", Asset.PackageName);
	if (PkgStr.StartsWith("/Game/") || PkgStr.StartsWith("/Engine/") || PkgStr.StartsWith("/Script/") || PkgStr.StartsWith("/Temp/"))
	{
		continue;
	}

	PluginAssetsScanned += 1;
	TArray<FString> Segments;
	PkgStr.ParseIntoArray(Segments, "/", true);

	// Expected layout: /<Mount>/<Subfolder>/<AssetName> (at least 3 segments).
	if (Segments.Num() < 3)
	{
		FString MountName = Segments.Num() > 0 ? Segments[0] : "Unknown";
		FJsonObject Stray;
		Stray.SetStringField("pluginMount", MountName);
		Stray.SetStringField("packageName", PkgStr);
		Stray.SetStringField("assetClass", Asset.AssetClassPath.ToString());
		RootDumpedAssets.AddObject(Stray);

		int32 Count = 0;
		if (RootDumpByPlugin.Find(MountName, Count))
		{
			RootDumpByPlugin[MountName] = Count + 1;
		}
		else
		{
			RootDumpByPlugin.Add(MountName, 1);
		}
	}
}

FJsonObject PluginSummary;
TArray<FString> RootDumpByPlugin_Keys;
RootDumpByPlugin.GetKeys(RootDumpByPlugin_Keys);
for (int32 RootDumpByPlugin_Idx = 0; RootDumpByPlugin_Idx < RootDumpByPlugin_Keys.Num(); ++RootDumpByPlugin_Idx)
{
	FString MapKey = RootDumpByPlugin_Keys[RootDumpByPlugin_Idx];
	int32 MapValue = 0;
	RootDumpByPlugin.Find(MapKey, MapValue);
	PluginSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("pluginAssetsScanned", PluginAssetsScanned);
Report.SetNumberField("rootStrayAssetCount", RootDumpedAssets.Num());
Report.SetObjectField("straysByPlugin", PluginSummary);
Report.SetArrayField("rootStrayAssets", RootDumpedAssets);

if (RootDumpedAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Plugin folder hygiene audit found {} assets dumped directly at plugin content roots.", RootDumpedAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} plugin assets are properly organized under mount subfolders.", PluginAssetsScanned);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
