/**
 * @version v1
 * @summary Audits Nanite tessellation and displacement materials for unbounded displacement magnitudes and assignment to non-Nanite meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-nanite-displacement-tess-materials
 */
/**
 * @begin check-nanite-displacement-tess-materials
 * @summary Inspects UMaterial tessellation settings and cross-checks AssetRegistry referencers to flag displacement materials on non-Nanite meshes.
 * @topic CodeMode
 */
float32 MaxDisplacementMagnitudeCm = 12.0f;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray UnboundedDisplacementMats;
FJsonArray NonNaniteMeshAssignments;
int32 TessellatedMaterialCount = 0;

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeHardPackageReferences = true;

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", Materials[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	FMaterialTessellationStats TessStats = MaterialAudit::GetTessellationStats(Material);
	if (!TessStats.bEnableTessellation)
	{
		continue;
	}

	TessellatedMaterialCount += 1;
	if (TessStats.DisplacementMagnitudeCm > MaxDisplacementMagnitudeCm || TessStats.DisplacementFadeMaxDistanceCm <= 0.0f)
	{
		FJsonObject MatEntry;
		MatEntry.SetStringField("materialPath", Material.GetPathName());
		MatEntry.SetNumberField("displacementMagnitudeCm", TessStats.DisplacementMagnitudeCm);
		MatEntry.SetNumberField("fadeMaxDistanceCm", TessStats.DisplacementFadeMaxDistanceCm);
		UnboundedDisplacementMats.AddObject(MatEntry);
	}

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Materials[Index].PackageName, RefOptions, Referencers);
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		TArray<FAssetData> RefAssets;
		IAssetRegistry::GetAssetsByPackageName(Referencers[RefIdx], RefAssets);
		for (int32 AssetIdx = 0; AssetIdx < RefAssets.Num(); ++AssetIdx)
		{
			UStaticMesh RefMesh = Cast<UStaticMesh>(RefAssets[AssetIdx].GetAsset());
			if (RefMesh != nullptr && !MeshAudit::IsNaniteEnabled(RefMesh))
			{
				FJsonObject AssignEntry;
				AssignEntry.SetStringField("materialPath", Material.GetPathName());
				AssignEntry.SetStringField("nonNaniteMeshPath", RefMesh.GetPathName());
				NonNaniteMeshAssignments.AddObject(AssignEntry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("tessellatedMaterialCount", TessellatedMaterialCount);
Report.SetNumberField("unboundedDisplacementCount", UnboundedDisplacementMats.Num());
Report.SetNumberField("nonNaniteAssignmentCount", NonNaniteMeshAssignments.Num());
Report.SetArrayField("unboundedDisplacementMaterials", UnboundedDisplacementMats);
Report.SetArrayField("nonNaniteMeshAssignments", NonNaniteMeshAssignments);

if (UnboundedDisplacementMats.Num() > 0 || NonNaniteMeshAssignments.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Nanite tessellation audit found {} unbounded materials and {} non-Nanite mesh assignments.", UnboundedDisplacementMats.Num(), NonNaniteMeshAssignments.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Nanite tessellation materials have bounded displacement and valid Nanite mesh assignments.", TessellatedMaterialCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
