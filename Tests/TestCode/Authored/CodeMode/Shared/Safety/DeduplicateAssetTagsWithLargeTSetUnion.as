/**
 * @version v1
 * @summary Computes deduplicated union, intersection, and symmetric difference across two large TSet tag collections.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ContainerBoundary
 *
 * deduplicate-asset-tags-with-large-tset-union
 */
/**
 * @begin deduplicate-asset-tags-with-large-tset-union
 * @summary Populates two overlapping TSet<FName> tag sets with duplicate insertions and reports exact set algebra counts.
 * @topic CodeMode
 */
TSet<FName> BaselineTags;
TSet<FName> CandidateTags;

for (int32 Index = 0; Index < 300; ++Index)
{
	FName TagName = FName(FString::Format("AssetTag_{}", Index % 180));
	BaselineTags.Add(TagName);
}

for (int32 Index = 90; Index < 390; ++Index)
{
	FName TagName = FName(FString::Format("AssetTag_{}", Index % 240));
	CandidateTags.Add(TagName);
}

TSet<FName> UnionTags;
int32 IntersectionCount = 0;
int32 OnlyBaselineCount = 0;
int32 OnlyCandidateCount = 0;

for (FName Tag : BaselineTags)
{
	UnionTags.Add(Tag);
	if (CandidateTags.Contains(Tag))
	{
		IntersectionCount += 1;
	}
	else
	{
		OnlyBaselineCount += 1;
	}
}

for (FName Tag : CandidateTags)
{
	UnionTags.Add(Tag);
	if (!BaselineTags.Contains(Tag))
	{
		OnlyCandidateCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("baselineUniqueCount", BaselineTags.Num());
Report.SetNumberField("candidateUniqueCount", CandidateTags.Num());
Report.SetNumberField("unionCount", UnionTags.Num());
Report.SetNumberField("intersectionCount", IntersectionCount);
Report.SetNumberField("onlyBaselineCount", OnlyBaselineCount);
Report.SetNumberField("onlyCandidateCount", OnlyCandidateCount);

UE_LOGFMT(LogAngelscript, Log, "TSet algebra complete: union={}, intersection={}", UnionTags.Num(), IntersectionCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
