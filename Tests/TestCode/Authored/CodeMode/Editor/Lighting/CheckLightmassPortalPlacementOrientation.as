/**
 * @version v1
 * @summary Audits LightmassPortal actors for degenerate scale, oversized apertures, and negative scale inversions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-lightmass-portal-placement-orientation
 */
/**
 * @begin check-lightmass-portal-placement-orientation
 * @summary Scans all ALightmassPortal actors in the level to flag zero-thickness portals, negative scale axes, and excessively large openings.
 * @topic CodeMode
 */
TArray<ALightmassPortal> Portals;
GetAllActorsOfClass(Portals);

int32 DegenerateCount = 0;
int32 OversizedCount = 0;
int32 NegativeScaleCount = 0;
FJsonArray PortalIssues;

for (int32 Index = 0; Index < Portals.Num(); ++Index)
{
	ALightmassPortal Portal = Portals[Index];
	if (Portal == nullptr)
	{
		continue;
	}

	FVector Scale = Portal.GetActorScale3D();
	FVector Origin;
	FVector Extent;
	Portal.GetActorBounds(false, Origin, Extent);

	bool bNegative = Scale.X < 0.0f || Scale.Y < 0.0f || Scale.Z < 0.0f;
	bool bDegenerate = FMath::Abs(Extent.X) < 1.0f || FMath::Abs(Extent.Y) < 1.0f || FMath::Abs(Extent.Z) < 1.0f;
	float MaxSpanCm = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z)) * 2.0f;
	bool bOversized = MaxSpanCm > 2500.0f;

	if (bNegative)
	{
		NegativeScaleCount += 1;
	}
	if (bDegenerate)
	{
		DegenerateCount += 1;
	}
	if (bOversized)
	{
		OversizedCount += 1;
	}

	if (bNegative || bDegenerate || bOversized)
	{
		FJsonObject Entry;
		Entry.SetStringField("portal", Portal.GetActorNameOrLabel());
		Entry.SetBoolField("negativeScale", bNegative);
		Entry.SetBoolField("degenerateBounds", bDegenerate);
		Entry.SetBoolField("oversizedSpan", bOversized);
		Entry.SetNumberField("maxSpanCm", MaxSpanCm);
		PortalIssues.AddObject(Entry);
	}
}

if (PortalIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LightmassPortal audit found {} invalid portals out of {}.", PortalIssues.Num(), Portals.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} LightmassPortal actors have valid non-degenerate bounds.", Portals.Num());
}

FJsonObject Report;
Report.SetNumberField("totalPortals", Portals.Num());
Report.SetNumberField("degenerateCount", DegenerateCount);
Report.SetNumberField("oversizedCount", OversizedCount);
Report.SetNumberField("negativeScaleCount", NegativeScaleCount);
Report.SetArrayField("issues", PortalIssues);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
