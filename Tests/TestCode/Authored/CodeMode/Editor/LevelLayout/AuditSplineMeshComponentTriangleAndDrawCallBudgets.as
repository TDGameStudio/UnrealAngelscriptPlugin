/**
 * @version v1
 * @summary Audits per-actor USplineMeshComponent counts, shadow casting, and material draw-call budgets on spline-driven props.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-mesh-component-triangle-and-draw-call-budgets
 */
/**
 * @begin audit-spline-mesh-component-triangle-and-draw-call-budgets
 * @summary Tallies USplineMeshComponent counts and material slots per actor, flagging actors exceeding 40 spline mesh segments or 80 draw calls.
 * @topic CodeMode
 */
const int32 MaxSegmentsPerActor = 40;
const int32 MaxDrawCallsPerActor = 80;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SplineMeshActorCount = 0;
int32 TotalSplineMeshSegments = 0;
int32 TotalEstimatedDrawCalls = 0;
int32 OverBudgetActors = 0;
FJsonArray HeavyActors;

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

	SplineMeshActorCount += 1;
	int32 ActorDrawCalls = 0;
	int32 ShadowCastingSegments = 0;

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		int32 MatSlots = Math::Max(Comp.GetNumMaterials(), 1);
		ActorDrawCalls += MatSlots;
		if (Comp.CastShadow)
		{
			ShadowCastingSegments += 1;
		}
	}

	TotalSplineMeshSegments += SplineMeshes.Num();
	TotalEstimatedDrawCalls += ActorDrawCalls;

	if (SplineMeshes.Num() > MaxSegmentsPerActor || ActorDrawCalls > MaxDrawCallsPerActor)
	{
		OverBudgetActors += 1;
		Warning(f"{Actor.GetActorNameOrLabel()} uses {SplineMeshes.Num()} spline mesh segments (~{ActorDrawCalls} base draw calls).");

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("segmentCount", SplineMeshes.Num());
		Entry.SetNumberField("estimatedBaseDrawCalls", ActorDrawCalls);
		Entry.SetNumberField("shadowCastingSegments", ShadowCastingSegments);
		HeavyActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("splineMeshActorCount", SplineMeshActorCount);
Report.SetNumberField("totalSplineMeshSegments", TotalSplineMeshSegments);
Report.SetNumberField("totalEstimatedDrawCalls", TotalEstimatedDrawCalls);
Report.SetNumberField("overBudgetActorCount", OverBudgetActors);
Report.SetArrayField("overBudgetActors", HeavyActors);

Log(f"Audited {SplineMeshActorCount} spline mesh actors ({TotalSplineMeshSegments} segments, ~{TotalEstimatedDrawCalls} draw calls; {OverBudgetActors} over budget).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
