/**
 * @version v1
 * @summary Audits UGroomAsset RBF interpolation flags and guide-to-hair influence counts to prevent GPU skinning stalls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-interpolation-rbf-guide-settings
 */
/**
 * @begin check-groom-interpolation-rbf-guide-settings
 * @summary Inspects FHairGroupsInterpolation across project grooms to flag unnecessary RBF global interpolation on non-hero assets or excessive guide weights.
 * @topic CodeMode
 */
int32 MaxGuideWeightsPerStrand = 3;

TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FJsonArray InterpolationFindings;
int32 InspectedGroups = 0;
int32 RbfEnabledCount = 0;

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

	bool bIsHeroAsset = PackageStr.Contains("/Hero/") || PackageStr.Contains("/Cinematics/");
	int32 GroupCount = GroomAudit::GetHairGroupCount(Groom);

	for (int32 GroupIndex = 0; GroupIndex < GroupCount; ++GroupIndex)
	{
		InspectedGroups += 1;
		bool bUseRbf = GroomAudit::IsRbfInterpolationEnabled(Groom, GroupIndex);
		int32 InterpolationQuality = GroomAudit::GetInterpolationQualityLevel(Groom, GroupIndex);
		bool bUseUniqueGuide = GroomAudit::IsUniqueGuideForced(Groom, GroupIndex);

		if (bUseRbf)
		{
			RbfEnabledCount += 1;
		}

		bool bFlagged = (bUseRbf && !bIsHeroAsset) || (!bUseUniqueGuide && InterpolationQuality > MaxGuideWeightsPerStrand);
		if (bFlagged)
		{
			FJsonObject Entry;
			Entry.SetStringField("groomPath", Groom.GetPathName());
			Entry.SetNumberField("groupIndex", GroupIndex);
			Entry.SetBoolField("rbfEnabled", bUseRbf);
			Entry.SetBoolField("isHeroAsset", bIsHeroAsset);
			Entry.SetNumberField("interpolationQualityLevel", InterpolationQuality);
			Entry.SetBoolField("forceUniqueGuide", bUseUniqueGuide);
			InterpolationFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedGroups", InspectedGroups);
Report.SetNumberField("rbfEnabledGroups", RbfEnabledCount);
Report.SetNumberField("findingCount", InterpolationFindings.Num());
Report.SetArrayField("findings", InterpolationFindings);

if (InterpolationFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom interpolation audit flagged {} groups with costly RBF or high-weight guide interpolation.", InterpolationFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} groom groups ({} RBF-enabled hero groups) within interpolation budgets.", InspectedGroups, RbfEnabledCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
