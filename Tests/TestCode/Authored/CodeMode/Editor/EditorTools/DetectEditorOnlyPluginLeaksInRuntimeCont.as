/**
 * @version v1
 * @summary Detects /Game runtime assets that hold hard or soft AssetRegistry dependencies on content mounted from Editor-only or Developer plugins.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistry
 *
 * detect-editor-only-plugin-leaks-in-runtime-content
 */
/**
 * @begin detect-editor-only-plugin-leaks-in-runtime-content
 * @summary Maps Editor-only plugin content roots via IPluginManager and scans /Game asset dependencies to catch shipping cook leaks.
 * @topic CodeMode
 */
TArray<FPluginSummaryInfo> EnabledPlugins;
PluginManager::GetEnabledPlugins(EnabledPlugins);

TArray<FString> EditorOnlyRoots;
for (int32 i = 0; i < EnabledPlugins.Num(); ++i)
{
	if (EnabledPlugins[i].bIsEditorOnly && EnabledPlugins[i].bCanContainContent)
	{
		EditorOnlyRoots.Add(FString::Format("/{}/", EnabledPlugins[i].Name));
	}
}

TArray<FAssetData> GameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), GameAssets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

FJsonArray Leaks;
int32 ScannedCount = 0;

for (int32 i = 0; i < GameAssets.Num() && ScannedCount < 1000; ++i)
{
	FString AssetPkg = GameAssets[i].PackageName.ToString();
	if (AssetPkg.StartsWith("/Game/Developers/") || AssetPkg.StartsWith("/Game/Editor/"))
	{
		continue;
	}

	ScannedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(GameAssets[i].PackageName, DepOptions, Deps);

	for (int32 d = 0; d < Deps.Num(); ++d)
	{
		FString DepStr = Deps[d].ToString();
		for (int32 r = 0; r < EditorOnlyRoots.Num(); ++r)
		{
			if (DepStr.StartsWith(EditorOnlyRoots[r]))
			{
				FJsonObject Leak;
				Leak.SetStringField("runtimeAsset", AssetPkg);
				Leak.SetStringField("editorPluginDependency", DepStr);
				Leak.SetStringField("editorPluginRoot", EditorOnlyRoots[r]);
				Leaks.AddObject(Leak);
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Leaks.Num() == 0);
Report.SetNumberField("editorOnlyPluginRoots", EditorOnlyRoots.Num());
Report.SetNumberField("scannedGameAssets", ScannedCount);
Report.SetNumberField("leakCount", Leaks.Num());
Report.SetArrayField("leaks", Leaks);

if (Leaks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} runtime assets referencing Editor-only plugin content.", Leaks.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Scanned {} /Game assets against {} Editor-only plugin roots: {} leaks.", ScannedCount, EditorOnlyRoots.Num(), Leaks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
