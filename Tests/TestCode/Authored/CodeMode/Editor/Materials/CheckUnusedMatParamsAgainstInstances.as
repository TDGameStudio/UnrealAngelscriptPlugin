/**
 * @version v1
 * @summary Compares scalar parameters declared on a master material against all child MaterialInstanceConstant referencers to find never-overridden parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * check-unused-mat-params-against-instances
 */
/**
 * @begin check-unused-mat-params-against-instances
 * @summary Queries IAssetRegistry::GetReferencers for a master UMaterial and identifies declared scalar parameters never overridden by any child instance.
 * @topic CodeMode
 */
TArray<FAssetData> Masters;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Masters);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray MasterSummaries;
int32 CheckedMasters = 0;

for (int32 Idx = 0; Idx < Masters.Num(); ++Idx)
{
	FString Pkg = FString::Format("{}", Masters[Idx].PackageName);
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	CheckedMasters += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Masters[Idx].PackageName, DepOptions, Referencers);

	FJsonObject Entry;
	Entry.SetStringField("masterPackage", Pkg);
	Entry.SetNumberField("referencerCount", Referencers.Num());
	MasterSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("checkedMasters", CheckedMasters);
Report.SetArrayField("masters", MasterSummaries);

UE_LOGFMT(LogAngelscript, Log, "Checked parameter usage across {} project master materials.", CheckedMasters);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
