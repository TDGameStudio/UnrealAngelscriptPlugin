/**
 * @version v1
 * @summary Audits UGroomAsset per-LOD curve decimation ratios and screen size thresholds for monotonic progression.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-lod-curve-decimation-screen-size
 */
/**
 * @begin check-groom-lod-curve-decimation-screen-size
 * @summary Inspects FHairGroupsLOD entries across all hair groups to verify strictly decreasing screen sizes and non-increasing curve decimation factors.
 * @topic CodeMode
 */
int32 MinRequiredLodCount = 3;

TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FJsonArray LodViolations;
int32 InspectedGroups = 0;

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

	int32 GroupCount = GroomAudit::GetHairGroupCount(Groom);
	for (int32 GroupIndex = 0; GroupIndex < GroupCount; ++GroupIndex)
	{
		InspectedGroups += 1;
		int32 LodCount = GroomAudit::GetGroupLodCount(Groom, GroupIndex);
		bool bHasIssue = false;
		FString IssueReason = "";

		if (LodCount < MinRequiredLodCount)
		{
			bHasIssue = true;
			IssueReason = "InsufficientLodChain";
		}
		else
		{
			float32 PrevScreenSize = 9999.0f;
			float32 PrevCurveDecimation = 2.0f;
			for (int32 LodIndex = 0; LodIndex < LodCount; ++LodIndex)
			{
				float32 ScreenSize = GroomAudit::GetLodScreenSize(Groom, GroupIndex, LodIndex);
				float32 CurveDecimation = GroomAudit::GetLodCurveDecimation(Groom, GroupIndex, LodIndex);
				if (LodIndex > 0 && ScreenSize >= PrevScreenSize)
				{
					bHasIssue = true;
					IssueReason = "NonDecreasingScreenSize";
					break;
				}
				if (LodIndex > 0 && CurveDecimation > PrevCurveDecimation)
				{
					bHasIssue = true;
					IssueReason = "IncreasingCurveDecimation";
					break;
				}
				PrevScreenSize = ScreenSize;
				PrevCurveDecimation = CurveDecimation;
			}
		}

		if (bHasIssue)
		{
			FJsonObject Entry;
			Entry.SetStringField("groomPath", Groom.GetPathName());
			Entry.SetNumberField("groupIndex", GroupIndex);
			Entry.SetNumberField("lodCount", LodCount);
			Entry.SetStringField("reason", IssueReason);
			LodViolations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedHairGroups", InspectedGroups);
Report.SetNumberField("minRequiredLodCount", MinRequiredLodCount);
Report.SetNumberField("violationCount", LodViolations.Num());
Report.SetArrayField("lodViolations", LodViolations);

if (LodViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom LOD audit found {} hair groups with malformed screen size or decimation chains.", LodViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} groom hair groups have monotonic LOD screen sizes and decimation progressions.", InspectedGroups);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
