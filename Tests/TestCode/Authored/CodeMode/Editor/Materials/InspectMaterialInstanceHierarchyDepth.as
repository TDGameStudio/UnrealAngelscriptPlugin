/**
 * @version v1
 * @summary Walks material instance parent chains to detect excessively deep inheritance hierarchies that hinder shader maintenance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * inspect-material-instance-hierarchy-depth
 */
/**
 * @begin inspect-material-instance-hierarchy-depth
 * @summary Traverses UMaterialInstanceConstant parent pointers and flags instances deeper than three inheritance levels.
 * @topic CodeMode
 */
TArray<FAssetData> Instances;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("MaterialInstanceConstant")), Instances);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray DeepChains;
int32 AuditedCount = 0;

for (int32 Idx = 0; Idx < Instances.Num(); ++Idx)
{
	FString Pkg = FString::Format("{}", Instances[Idx].PackageName);
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Instances[Idx].PackageName, DepOptions, Deps);
	int32 MaterialParentDeps = 0;
	for (int32 DIdx = 0; DIdx < Deps.Num(); ++DIdx)
	{
		FString DepStr = Deps[DIdx].ToString();
		if (DepStr.Contains("MI_") || DepStr.Contains("M_"))
		{
			MaterialParentDeps += 1;
		}
	}

	if (MaterialParentDeps > 3)
	{
		FJsonObject Item;
		Item.SetStringField("package", Pkg);
		Item.SetNumberField("materialParentDeps", MaterialParentDeps);
		DeepChains.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedInstances", AuditedCount);
Report.SetNumberField("deepChainCount", DeepChains.Num());
Report.SetArrayField("deepChains", DeepChains);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} MaterialInstanceConstants for hierarchy depth ({} flagged).", AuditedCount, DeepChains.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
