/**
 * @version v1
 * @summary Blocks changelist submission if newly created or modified UObjectRedirector assets remain unfixed in the active CL.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:AssetRegistryTags
 *
 * gate-cl-stale-redirector-introduction
 */
/**
 * @begin gate-cl-stale-redirector-introduction
 * @summary Scans active changelist packages for UObjectRedirector entries and counts live referencers blocking cleanup.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeSearchableNames = false;
RefOptions.bIncludeSoftManagementReferences = false;
RefOptions.bIncludeHardManagementReferences = false;

int32 ScannedPackages = 0;
int32 ZeroRefRedirectors = 0;
FJsonArray RedirectorFindings;

for (int32 Idx = 0; Idx < ChangelistFiles.Num(); ++Idx)
{
	FString PackagePath;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[Idx], PackagePath))
	{
		continue;
	}

	ScannedPackages += 1;
	TArray<FAssetData> AssetsInPkg;
	IAssetRegistry::GetAssetsByPackageName(FName(PackagePath), AssetsInPkg);

	for (int32 AssetIdx = 0; AssetIdx < AssetsInPkg.Num(); ++AssetIdx)
	{
		FAssetData Item = AssetsInPkg[AssetIdx];
		if (!Item.IsRedirector())
		{
			continue;
		}

		TArray<FName> Referencers;
		IAssetRegistry::GetReferencers(Item.PackageName, RefOptions, Referencers);
		if (Referencers.Num() == 0)
		{
			ZeroRefRedirectors += 1;
		}

		FJsonArray RefList;
		int32 Cap = Referencers.Num() < 15 ? Referencers.Num() : 15;
		for (int32 RefIdx = 0; RefIdx < Cap; ++RefIdx)
		{
			RefList.AddString(FString::Format("{}", Referencers[RefIdx]));
		}

		FJsonObject Finding;
		Finding.SetStringField("redirectorPackage", PackagePath);
		Finding.SetStringField("objectPath", FString::Format("{}", Item.GetSoftObjectPath()));
		Finding.SetNumberField("referencerCount", Referencers.Num());
		Finding.SetBoolField("safeToDeleteImmediately", Referencers.Num() == 0);
		Finding.SetArrayField("sampleReferencers", RefList);
		RedirectorFindings.AddObject(Finding);
	}
}

bool bGatePassed = RedirectorFindings.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("scannedPackages", ScannedPackages);
Report.SetNumberField("redirectorCount", RedirectorFindings.Num());
Report.SetNumberField("zeroReferencerRedirectors", ZeroRefRedirectors);
Report.SetArrayField("redirectors", RedirectorFindings);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist redirector gate found {} redirector assets; run FixupRedirectors before submit.", RedirectorFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist redirector gate passed with zero redirectors across {} packages.", ScannedPackages);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
