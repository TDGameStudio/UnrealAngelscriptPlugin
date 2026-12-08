/**
 * @version v1
 * @summary Audits lingering UObjectRedirector assets under /Game and classifies them into zero-referencer orphans versus active redirectors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-lingering-asset-redirectors
 */
/**
 * @begin check-lingering-asset-redirectors
 * @summary Queries AssetRegistry for ObjectRedirector assets and checks referencers to separate safe-to-delete orphans from active fixup targets.
 * @topic CodeMode
 */
TArray<FAssetData> RedirectorAssets;
FTopLevelAssetPath RedirectorClassPath(FName("/Script/CoreUObject"), FName("ObjectRedirector"));
IAssetRegistry::GetAssetsByClass(RedirectorClassPath, RedirectorAssets);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray OrphanRedirectors;
FJsonArray ActiveRedirectors;
int32 GameRedirectorCount = 0;

for (int32 i = 0; i < RedirectorAssets.Num(); ++i)
{
	FString PkgStr = RedirectorAssets[i].PackageName.ToString();
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	GameRedirectorCount += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(RedirectorAssets[i].PackageName, RefOptions, Referencers);

	FJsonObject Entry;
	Entry.SetStringField("package", PkgStr);
	Entry.SetNumberField("referencerCount", Referencers.Num());

	if (Referencers.Num() == 0)
	{
		OrphanRedirectors.AddObject(Entry);
	}
	else
	{
		ActiveRedirectors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetBoolField("clean", GameRedirectorCount == 0);
Report.SetNumberField("totalGameRedirectors", GameRedirectorCount);
Report.SetNumberField("orphanCount", OrphanRedirectors.Num());
Report.SetNumberField("activeCount", ActiveRedirectors.Num());
Report.SetArrayField("orphanRedirectors", OrphanRedirectors);
Report.SetArrayField("activeRedirectors", ActiveRedirectors);

if (GameRedirectorCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} lingering ObjectRedirectors under /Game ({} orphans, {} active).", GameRedirectorCount, OrphanRedirectors.Num(), ActiveRedirectors.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Audited lingering /Game ObjectRedirectors: {} total.", GameRedirectorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
