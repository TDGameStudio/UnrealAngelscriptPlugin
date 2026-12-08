/**
 * @version v1
 * @summary Audits UGroomAsset hair groups against hero and crowd strand count and control point budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-asset-strand-count-and-point-bgts
 */
/**
 * @begin check-groom-asset-strand-count-and-point-bgts
 * @summary Inspects each hair group in project UGroomAsset files to flag excessive curve counts or control point totals that strain GPU strand rasterization.
 * @topic CodeMode
 */
int32 HeroStrandBudget = 120000;
int32 CrowdStrandBudget = 25000;
int32 MaxControlPointsPerAsset = 1800000;

TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FJsonArray OverBudgetGrooms;
int32 InspectedGrooms = 0;
int32 TotalGroupsAudited = 0;

for (int32 Index = 0; Index < GroomAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", GroomAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UGroomAsset Groom = Cast<UGroomAsset>(GroomAssets[Index].GetAsset());
	if (Groom == nullptr)
	{
		continue;
	}

	InspectedGrooms += 1;
	bool bIsCrowd = PackageStr.Contains("/Crowd/") || PackageStr.Contains("_Crowd");
	int32 StrandBudget = bIsCrowd ? CrowdStrandBudget : HeroStrandBudget;
	int32 GroupCount = GroomAudit::GetHairGroupCount(Groom);
	int32 AssetTotalStrands = 0;
	int32 AssetTotalPoints = 0;

	for (int32 GroupIndex = 0; GroupIndex < GroupCount; ++GroupIndex)
	{
		TotalGroupsAudited += 1;
		AssetTotalStrands += GroomAudit::GetGroupCurveCount(Groom, GroupIndex);
		AssetTotalPoints += GroomAudit::GetGroupVertexCount(Groom, GroupIndex);
	}

	if (AssetTotalStrands > StrandBudget || AssetTotalPoints > MaxControlPointsPerAsset)
	{
		FJsonObject Entry;
		Entry.SetStringField("groomPath", Groom.GetPathName());
		Entry.SetStringField("tier", bIsCrowd ? "Crowd" : "Hero");
		Entry.SetNumberField("groupCount", GroupCount);
		Entry.SetNumberField("totalStrands", AssetTotalStrands);
		Entry.SetNumberField("strandBudget", StrandBudget);
		Entry.SetNumberField("totalControlPoints", AssetTotalPoints);
		Entry.SetNumberField("pointBudget", MaxControlPointsPerAsset);
		OverBudgetGrooms.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedGrooms", InspectedGrooms);
Report.SetNumberField("totalGroupsAudited", TotalGroupsAudited);
Report.SetNumberField("overBudgetCount", OverBudgetGrooms.Num());
Report.SetArrayField("overBudgetGrooms", OverBudgetGrooms);

if (OverBudgetGrooms.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom strand budget audit flagged {} assets exceeding curve or control point limits.", OverBudgetGrooms.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UGroomAsset files ({} groups) within strand and point budgets.", InspectedGrooms, TotalGroupsAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
