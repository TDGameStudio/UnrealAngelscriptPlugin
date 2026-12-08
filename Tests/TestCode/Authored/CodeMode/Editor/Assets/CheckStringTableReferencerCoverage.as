/**
 * @version v1
 * @summary Audits referencer counts for every StringTable asset under /Game/ to identify unused localization tables and heavily shared localization hubs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-string-table-referencer-coverage
 */
/**
 * @begin check-string-table-referencer-coverage
 * @summary Queries all StringTable assets in the AssetRegistry and inspects IAssetRegistry::GetReferencers to flag unreferenced tables and high-fan-in hubs.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> StringTables;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StringTable")), StringTables);

int32 GameTablesAudited = 0;
FJsonArray UnusedTables;
FJsonArray HighFanInHubs;

for (int32 Index = 0; Index < StringTables.Num(); ++Index)
{
	FName PkgName = StringTables[Index].PackageName;
	FString PkgStr = FString::Format("{}", PkgName);
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	GameTablesAudited += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(PkgName, DepOptions, Referencers);

	int32 ExternalRefCount = 0;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		if (Referencers[RefIdx] != PkgName)
		{
			ExternalRefCount += 1;
		}
	}

	if (ExternalRefCount == 0)
	{
		UnusedTables.AddString(PkgStr);
	}
	else if (ExternalRefCount >= 20)
	{
		FJsonObject Hub;
		Hub.SetStringField("stringTable", PkgStr);
		Hub.SetNumberField("referencerCount", ExternalRefCount);
		HighFanInHubs.AddObject(Hub);
	}
}

FJsonObject Report;
Report.SetNumberField("gameStringTablesAudited", GameTablesAudited);
Report.SetNumberField("unusedTableCount", UnusedTables.Num());
Report.SetNumberField("highFanInHubCount", HighFanInHubs.Num());
Report.SetArrayField("unusedTables", UnusedTables);
Report.SetArrayField("highFanInHubs", HighFanInHubs);

if (UnusedTables.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "StringTable coverage audit found {} unreferenced StringTables out of {}.", UnusedTables.Num(), GameTablesAudited);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} game StringTables are actively referenced ({} shared hubs).", GameTablesAudited, HighFanInHubs.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
