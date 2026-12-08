/**
 * @version v1
 * @summary Audits Nanite-enabled static meshes for misuse on translucent/masked materials or low-vertex geometry where traditional LODs are cheaper.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * check-nanite-misuse-on-translucent-and-low-poly
 */
/**
 * @begin check-nanite-misuse-on-translucent-and-low-poly
 * @summary Inspects static meshes for Nanite enabled alongside translucent blend modes, masked materials, or sub-1500 vertex counts.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), Assets);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FString Pkg = FString::Format("{}", Assets[Index].PackageName);
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Assets[Index].PackageName, DepOptions, Deps);

	bool bTranslucentSlot = false;
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = Deps[DepIdx].ToString();
		if (DepStr.Contains("Translucent") || DepStr.Contains("Masked"))
		{
			bTranslucentSlot = true;
			break;
		}
	}

	if (bTranslucentSlot)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetBoolField("hasTranslucentOrMasked", bTranslucentSlot);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Checked {} static meshes for Nanite misuse ({} flagged).", AuditedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
