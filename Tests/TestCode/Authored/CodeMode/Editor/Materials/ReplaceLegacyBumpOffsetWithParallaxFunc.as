/**
 * @version v1
 * @summary Audits legacy BumpOffset nodes across project materials, captures HeightRatio and ReferencePlane settings, and flags hero POM upgrade candidates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * replace-legacy-bump-offset-with-parallax-func
 */
/**
 * @begin replace-legacy-bump-offset-with-parallax-func
 * @summary Scans /Game/Materials for UMaterialExpressionBumpOffset nodes and classifies extreme HeightRatio usages for ParallaxOcclusionMapping migration.
 * @topic CodeMode
 */
float32 HighDepthThreshold = 0.05f;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Assets, true);

FJsonArray BumpOffsetFindings;
int32 AuditedMaterials = 0;
int32 TotalBumpNodes = 0;
int32 PomUpgradeCandidates = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedMaterials += 1;
	TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);

	for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
	{
		UMaterialExpressionBumpOffset BumpNode = Cast<UMaterialExpressionBumpOffset>(Expressions[ExprIdx]);
		if (BumpNode == nullptr)
		{
			continue;
		}

		TotalBumpNodes += 1;
		bool bExceedsThreshold = FMath::Abs(BumpNode.HeightRatio) >= HighDepthThreshold;
		if (bExceedsThreshold)
		{
			PomUpgradeCandidates += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("heightRatio", BumpNode.HeightRatio);
		Entry.SetNumberField("referencePlane", BumpNode.ReferencePlane);
		Entry.SetBoolField("recommendPomUpgrade", bExceedsThreshold);
		BumpOffsetFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("totalBumpOffsetNodes", TotalBumpNodes);
Report.SetNumberField("pomUpgradeCandidates", PomUpgradeCandidates);
Report.SetNumberField("heightRatioThreshold", HighDepthThreshold);
Report.SetArrayField("findings", BumpOffsetFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} legacy BumpOffset nodes across {} materials ({} POM upgrade candidates).", TotalBumpNodes, AuditedMaterials, PomUpgradeCandidates);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
