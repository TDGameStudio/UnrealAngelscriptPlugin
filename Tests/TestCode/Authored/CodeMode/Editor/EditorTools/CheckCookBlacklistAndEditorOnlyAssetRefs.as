/**
 * @version v1
 * @summary Verifies that EditorUtilityWidgetBlueprint and EditorUtilityBlueprint assets under /Game have zero runtime referencers before packaging.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-cook-blacklist-and-editor-only-asset-refs
 */
/**
 * @begin check-cook-blacklist-and-editor-only-asset-refs
 * @summary Finds EditorUtility assets in /Game and queries AssetRegistry referencers to ensure no runtime asset pulls editor utilities into cook.
 * @topic CodeMode
 */
TArray<FAssetData> GameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), GameAssets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray RuntimeLeaks;
int32 EditorUtilityCount = 0;

for (int32 i = 0; i < GameAssets.Num(); ++i)
{
	FString ClassName = GameAssets[i].AssetClassPath.ToString();
	if (!ClassName.Contains("EditorUtility"))
	{
		continue;
	}

	EditorUtilityCount += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(GameAssets[i].PackageName, RefOptions, Referencers);

	for (int32 r = 0; r < Referencers.Num(); ++r)
	{
		FString RefPkg = Referencers[r].ToString();
		if (RefPkg.StartsWith("/Game/") && !RefPkg.Contains("/Editor/") && !RefPkg.Contains("/Developers/"))
		{
			FJsonObject Leak;
			Leak.SetStringField("editorUtilityAsset", GameAssets[i].PackageName.ToString());
			Leak.SetStringField("assetClass", ClassName);
			Leak.SetStringField("runtimeReferencer", RefPkg);
			RuntimeLeaks.AddObject(Leak);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", RuntimeLeaks.Num() == 0);
Report.SetNumberField("editorUtilityAssetCount", EditorUtilityCount);
Report.SetNumberField("runtimeLeakCount", RuntimeLeaks.Num());
Report.SetArrayField("runtimeLeaks", RuntimeLeaks);

UE_LOGFMT(LogAngelscript, Log, "Audited {} EditorUtility assets for runtime cook references: {} leaks.", EditorUtilityCount, RuntimeLeaks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
