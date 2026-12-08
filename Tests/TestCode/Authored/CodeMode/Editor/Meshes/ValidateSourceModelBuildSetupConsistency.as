/**
 * @version v1
 * @summary Audits UStaticMesh source model build settings across environment assets for inconsistent normal, tangent, MikkTSpace, and degenerate-removal flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-source-model-build-setup-consistency
 */
/**
 * @begin validate-source-model-build-setup-consistency
 * @summary Inspects UStaticMesh::GetSourceModel(0).BuildSettings via Clang-bound C++ access and reports assets deviating from MikkTSpace and degenerate cleanup standards.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray Deviations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr || StaticMesh.GetNumSourceModels() == 0)
	{
		continue;
	}

	AuditedCount += 1;
	const FStaticMeshSourceModel& SourceModel = StaticMesh.GetSourceModel(0);
	const FMeshBuildSettings& BuildSettings = SourceModel.BuildSettings;

	bool bMissingMikkT = !BuildSettings.bUseMikkTSpace;
	bool bKeepsDegenerates = !BuildSettings.bRemoveDegenerates;
	bool bRecomputesNormals = BuildSettings.bRecomputeNormals;

	if (bMissingMikkT || bKeepsDegenerates || bRecomputesNormals)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetBoolField("useMikkTSpace", BuildSettings.bUseMikkTSpace);
		Item.SetBoolField("removeDegenerates", BuildSettings.bRemoveDegenerates);
		Item.SetBoolField("recomputeNormals", BuildSettings.bRecomputeNormals);
		Item.SetBoolField("recomputeTangents", BuildSettings.bRecomputeTangents);
		Deviations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("deviationCount", Deviations.Num());
Report.SetArrayField("deviations", Deviations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} static mesh SourceModel BuildSettings; found {} tangent/normal/degenerate policy deviations.", AuditedCount, Deviations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
