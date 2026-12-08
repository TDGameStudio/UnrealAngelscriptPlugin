/**
 * @version v1
 * @summary Audits Landscape GrassMap varieties for excessive instance density, missing cull distances, and expensive dynamic shadows.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-grass-density-cull-dist
 */
/**
 * @begin check-landscape-grass-density-cull-dist
 * @summary Scans ULandscapeGrassType assets in /Game and flags FGrassVariety entries violating density, EndCullDistance, or dynamic shadow budgets.
 * @topic CodeMode
 */
const float32 MaxSafeDensity = 400.0f;
const int32 MaxSafeCullDistanceCm = 12000;
const float32 ShadowDensityThreshold = 150.0f;

TArray<FAssetData> GrassAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Landscape"), FName("LandscapeGrassType")), GrassAssets);

int32 VarietiesInspected = 0;
FJsonArray Violations;

for (int32 AssetIdx = 0; AssetIdx < GrassAssets.Num(); ++AssetIdx)
{
	ULandscapeGrassType GrassType = Cast<ULandscapeGrassType>(GrassAssets[AssetIdx].GetAsset());
	if (GrassType == nullptr)
	{
		continue;
	}

	for (int32 VarIdx = 0; VarIdx < GrassType.GrassVarieties.Num(); ++VarIdx)
	{
		FGrassVariety Variety = GrassType.GrassVarieties[VarIdx];
		VarietiesInspected += 1;

		float32 Density = Variety.GrassDensity.Default;
		int32 EndCull = Variety.EndCullDistance.Default;
		int32 StartCull = Variety.StartCullDistance.Default;

		bool bTooDense = Density > MaxSafeDensity;
		bool bNoCull = EndCull <= 0 || EndCull > MaxSafeCullDistanceCm;
		bool bInvalidCullOrder = StartCull > EndCull && EndCull > 0;
		bool bExpensiveShadow = Variety.bCastDynamicShadow && Density > ShadowDensityThreshold;

		if (bTooDense || bNoCull || bInvalidCullOrder || bExpensiveShadow)
		{
			FJsonObject Issue;
			Issue.SetStringField("grassTypePath", GrassType.GetPathName());
			Issue.SetNumberField("varietyIndex", VarIdx);
			Issue.SetStringField("meshName", Variety.GrassMesh != nullptr ? Variety.GrassMesh.GetName() : "None");
			Issue.SetNumberField("density", Density);
			Issue.SetNumberField("startCullDistance", StartCull);
			Issue.SetNumberField("endCullDistance", EndCull);
			Issue.SetBoolField("castDynamicShadow", Variety.bCastDynamicShadow);
			Issue.SetBoolField("tooDense", bTooDense);
			Issue.SetBoolField("invalidCullDistance", bNoCull || bInvalidCullOrder);
			Issue.SetBoolField("expensiveDynamicShadow", bExpensiveShadow);
			Violations.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("grassTypeAssets", GrassAssets.Num());
Report.SetNumberField("varietiesInspected", VarietiesInspected);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} LandscapeGrassType variety budget violations across {} varieties.", Violations.Num(), VarietiesInspected);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape grass varieties across {} assets with zero violations.", VarietiesInspected, GrassAssets.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
