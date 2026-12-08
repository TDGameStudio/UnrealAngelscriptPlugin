/**
 * @version v1
 * @summary Audits UDataRegistry DataSources to verify backing DataTable and CurveTable soft pointers resolve and match the registry ItemStruct.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataRegistryInspect
 *
 * check-data-registry-source-backing-tables
 */
/**
 * @begin check-data-registry-source-backing-tables
 * @summary Inspects UDataRegistrySource_DataTable and UDataRegistrySource_CurveTable sources on every UDataRegistry for missing tables or struct mismatches.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

FJsonArray SourceIssues;
int32 ScannedRegistries = 0;
int32 ScannedSources = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("DataRegistry"))
	{
		continue;
	}

	UDataRegistry Registry = Cast<UDataRegistry>(Assets[Index].GetAsset());
	if (Registry == nullptr)
	{
		continue;
	}

	ScannedRegistries += 1;
	UScriptStruct ExpectedStruct = Registry.GetItemStruct();

	TArray<FDataRegistrySourceAuditInfo> Sources;
	DataRegistryAudit::GetRegistrySources(Registry, Sources);

	for (int32 SIdx = 0; SIdx < Sources.Num(); ++SIdx)
	{
		ScannedSources += 1;
		FDataRegistrySourceAuditInfo Source = Sources[SIdx];

		bool bMissingBackingAsset = Source.BackingAssetPath.IsEmpty() || !IAssetRegistry::GetAssetByObjectPath(Source.BackingAssetPath).IsValid();
		bool bStructMismatch = ExpectedStruct != nullptr && Source.RowStruct != nullptr && !Source.RowStruct.IsChildOf(ExpectedStruct);

		if (Source.bIsNullSource || bMissingBackingAsset || bStructMismatch)
		{
			FJsonObject Entry;
			Entry.SetStringField("registryPath", Registry.GetPathName());
			Entry.SetStringField("sourceClass", Source.SourceClassName);
			Entry.SetStringField("backingAssetPath", Source.BackingAssetPath);
			Entry.SetBoolField("nullSource", Source.bIsNullSource);
			Entry.SetBoolField("missingBackingAsset", bMissingBackingAsset);
			Entry.SetBoolField("structMismatch", bStructMismatch);
			SourceIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRegistries", ScannedRegistries);
Report.SetNumberField("scannedSources", ScannedSources);
Report.SetNumberField("sourceIssueCount", SourceIssues.Num());
Report.SetArrayField("sourceIssues", SourceIssues);

if (SourceIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} invalid or struct-mismatched DataRegistry sources across {} registries.", SourceIssues.Num(), ScannedRegistries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} DataRegistry sources across {} registries resolve cleanly and match their ItemStruct.", ScannedSources, ScannedRegistries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
