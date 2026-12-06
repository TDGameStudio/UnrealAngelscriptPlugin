/**
 * @version v1
 * @summary Verifies sibling USplineMeshComponent components on each actor share a consistent ForwardAxis and valid non-zero SplineUpDir.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-mesh-forward-axis-and-up-direction-consistency
 */
/**
 * @begin audit-spline-mesh-forward-axis-and-up-direction-consistency
 * @summary Compares ForwardAxis and SplineUpDir across sibling USplineMeshComponent chains to catch inverted axes or degenerate up vectors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 MultiSegmentActors = 0;
int32 AxisMismatchActors = 0;
int32 InvalidUpDirSegments = 0;
FJsonArray ConsistencyIssues;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineMeshes;
	Actor.GetComponentsByClass(SplineMeshes);
	if (SplineMeshes.Num() == 0)
	{
		continue;
	}

	if (SplineMeshes.Num() >= 2)
	{
		MultiSegmentActors += 1;
	}

	ESplineMeshAxis BaselineAxis = SplineMeshes[0].ForwardAxis;
	FVector BaselineUp = SplineMeshes[0].SplineUpDir.GetSafeNormal();
	bool bHasAxisMismatch = false;
	bool bHasUpFlip = false;
	int32 BadUpCount = 0;

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		if (Comp.ForwardAxis != BaselineAxis)
		{
			bHasAxisMismatch = true;
		}

		float64 UpLen = Comp.SplineUpDir.Size();
		if (UpLen < 0.01)
		{
			BadUpCount += 1;
			InvalidUpDirSegments += 1;
		}
		else if (BaselineUp.Size() > 0.5)
		{
			float64 UpDot = FVector::DotProduct(BaselineUp, Comp.SplineUpDir.GetSafeNormal());
			if (UpDot < 0.0)
			{
				bHasUpFlip = true;
			}
		}
	}

	if (bHasAxisMismatch || bHasUpFlip || BadUpCount > 0)
	{
		if (bHasAxisMismatch)
		{
			AxisMismatchActors += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("segmentCount", SplineMeshes.Num());
		Entry.SetBoolField("forwardAxisMismatch", bHasAxisMismatch);
		Entry.SetBoolField("splineUpDirInverted", bHasUpFlip);
		Entry.SetNumberField("zeroUpDirSegments", BadUpCount);
		ConsistencyIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("multiSegmentActorCount", MultiSegmentActors);
Report.SetNumberField("axisMismatchActorCount", AxisMismatchActors);
Report.SetNumberField("invalidUpDirSegmentCount", InvalidUpDirSegments);
Report.SetArrayField("consistencyIssues", ConsistencyIssues);

if (ConsistencyIssues.Num() > 0)
{
	Warning(f"Found {ConsistencyIssues.Num()} spline mesh actors with inconsistent ForwardAxis or SplineUpDir settings.");
}
else
{
	Log(f"Verified consistent ForwardAxis and SplineUpDir across {MultiSegmentActors} multi-segment spline mesh actors.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
