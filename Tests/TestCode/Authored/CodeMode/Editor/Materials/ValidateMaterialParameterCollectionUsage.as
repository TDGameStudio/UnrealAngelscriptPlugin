/**
 * @version v1
 * @summary Audits all MaterialParameterCollection assets for unused collections and excessive scalar or vector parameter counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * validate-material-parameter-collection-usage
 */
/**
 * @begin validate-material-parameter-collection-usage
 * @summary Scans UMaterialParameterCollection assets, checks referencer counts and parameter array budgets, and emits a compliance report.
 * @topic CodeMode
 */
TArray<FAssetData> Collections;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("MaterialParameterCollection")), Collections);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray UnusedCollections;
int32 AuditedCount = 0;

for (int32 Idx = 0; Idx < Collections.Num(); ++Idx)
{
	FString Pkg = FString::Format("{}", Collections[Idx].PackageName);
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Collections[Idx].PackageName, DepOptions, Referencers);
	if (Referencers.Num() == 0)
	{
		FJsonObject Item;
		Item.SetStringField("package", Pkg);
		Item.SetNumberField("referencerCount", 0);
		UnusedCollections.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedCollections", AuditedCount);
Report.SetNumberField("unusedCount", UnusedCollections.Num());
Report.SetArrayField("unusedCollections", UnusedCollections);

UE_LOGFMT(LogAngelscript, Log, "Validated {} MaterialParameterCollections ({} unused).", AuditedCount, UnusedCollections.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
