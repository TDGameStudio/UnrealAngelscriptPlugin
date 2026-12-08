/**
 * @version v1
 * @summary Audits /Game materials for PSO precache vertex factory coverage across Nanite, SkeletalMesh, Landscape, and Niagara sprite permutations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-material-pso-precache-vertex-factory-coverage
 */
/**
 * @begin validate-material-pso-precache-vertex-factory-coverage
 * @summary Queries MaterialAudit PSO precache coverage per material asset and flags materials missing required vertex factory PSO initializers.
 * @topic CodeMode
 */
TArray<FAssetData> Materials;
FTopLevelAssetPath MatClass(FName("/Script/Engine"), FName("Material"));
IAssetRegistry::GetAssetsByClass(MatClass, Materials);

FJsonArray UncoveredMaterials;
int32 AuditedCount = 0;
int32 TotalMissingVertexFactories = 0;

for (int32 i = 0; i < Materials.Num() && AuditedCount < 250; ++i)
{
	FString Pkg = Materials[i].PackageName.ToString();
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedCount += 1;
	FMaterialPsoCoverageInfo Coverage;
	MaterialAudit::GetPsoPrecacheCoverage(Materials[i].GetSoftObjectPath().ToString(), Coverage);

	if (Coverage.MissingVertexFactories.Num() > 0)
	{
		TotalMissingVertexFactories += Coverage.MissingVertexFactories.Num();
		FJsonArray MissingList;
		for (int32 m = 0; m < Coverage.MissingVertexFactories.Num(); ++m)
		{
			MissingList.AddString(Coverage.MissingVertexFactories[m]);
		}

		FJsonObject Item;
		Item.SetStringField("material", Pkg);
		Item.SetNumberField("expectedPsoCount", Coverage.ExpectedPsoCount);
		Item.SetNumberField("precachedPsoCount", Coverage.PrecachedPsoCount);
		Item.SetArrayField("missingVertexFactories", MissingList);
		UncoveredMaterials.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", UncoveredMaterials.Num() == 0);
Report.SetNumberField("auditedMaterialCount", AuditedCount);
Report.SetNumberField("uncoveredMaterialCount", UncoveredMaterials.Num());
Report.SetNumberField("totalMissingVertexFactories", TotalMissingVertexFactories);
Report.SetArrayField("uncoveredMaterials", UncoveredMaterials);

UE_LOGFMT(LogAngelscript, Log, "Audited PSO vertex factory coverage across {} materials: {} have coverage gaps.", AuditedCount, UncoveredMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
