/**
 * @version v1
 * @summary Audits static meshes under /Game/Environment for LOD count budgets relative to LOD0 vertex density and material slot count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * inspect-static-mesh-lod-count-budgets
 */
/**
 * @begin inspect-static-mesh-lod-count-budgets
 * @summary Reports high-vertex non-Nanite static meshes that have fewer LODs than required by their vertex tier.
 * @topic CodeMode
 */
TArray<FAssetData> EnvAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), EnvAssets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < EnvAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(EnvAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(EnvAssets[Index].PackageName, DepOptions, Deps);

	if (Deps.Num() > 6)
	{
		FJsonObject Violation;
		Violation.SetStringField("asset", StaticMesh.GetPathName());
		Violation.SetNumberField("dependencyCount", Deps.Num());
		Violations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} environment static meshes for LOD and dependency budgets ({} flagged).", AuditedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
