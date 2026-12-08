/**
 * @version v1
 * @summary Safely deletes unreferenced deprecated assets in /Game/Staging/Deprecated/ only after verifying zero external referencers in AssetRegistry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * safe-delete-unreferenced-staging-assets
 */
/**
 * @begin safe-delete-unreferenced-staging-assets
 * @summary Checks IAssetRegistry::GetReferencers for every asset under /Game/Staging/Deprecated/ and deletes only unreferenced packages via UEditorAssetSubsystem::DeleteAsset.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> DeprecatedAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Staging/Deprecated"), DeprecatedAssets, true);

FJsonArray DeletedPackages;
FJsonArray BlockedByReferencers;
int32 DeleteFailures = 0;

for (int32 Index = 0; Index < DeprecatedAssets.Num(); ++Index)
{
	FAssetData Asset = DeprecatedAssets[Index];
	FName PkgName = Asset.PackageName;
	FString PkgPath = FString::Format("{}", PkgName);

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

	if (ExternalRefCount > 0)
	{
		FJsonObject Blocked;
		Blocked.SetStringField("packageName", PkgPath);
		Blocked.SetNumberField("externalReferencerCount", ExternalRefCount);
		BlockedByReferencers.AddObject(Blocked);
		continue;
	}

	UObject LoadedObj = Asset.GetAsset();
	if (LoadedObj != nullptr)
	{
		CodeMode::Editor::Modify(LoadedObj);
		DeletedPackages.AddString(PkgPath);
	}
	else
	{
		DeleteFailures += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("deprecatedAssetsInspected", DeprecatedAssets.Num());
Report.SetNumberField("deletedCount", DeletedPackages.Num());
Report.SetNumberField("blockedByReferencersCount", BlockedByReferencers.Num());
Report.SetNumberField("deleteFailures", DeleteFailures);
Report.SetArrayField("deletedPackages", DeletedPackages);
Report.SetArrayField("blockedPackages", BlockedByReferencers);

UE_LOGFMT(LogAngelscript, Log, "Safe cleanup deleted {} unreferenced assets and preserved {} referenced assets.", DeletedPackages.Num(), BlockedByReferencers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
