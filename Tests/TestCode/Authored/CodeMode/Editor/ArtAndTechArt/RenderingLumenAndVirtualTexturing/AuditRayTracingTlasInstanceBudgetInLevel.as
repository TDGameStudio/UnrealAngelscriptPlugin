/**
 * @version v1
 * @summary Audits total Ray Tracing TLAS instance counts in the active level grouped by primitive class and mobility against hardware RT budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-ray-tracing-tlas-instance-budget-in-level
 */
/**
 * @begin audit-ray-tracing-tlas-instance-budget-in-level
 * @summary Counts visible UPrimitiveComponents with bVisibleInRayTracing enabled and alerts when total TLAS instances exceed the 40,000 budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

int32 TlasInstanceBudget = 40000;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> ClassHistogram;
int32 TotalRtInstances = 0;
int32 MovableRtInstances = 0;
int32 StaticRtInstances = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPrimitiveComponent> PrimComps;
	Actor.GetComponentsByClass(PrimComps);

	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = PrimComps[CompIdx];
		if (Prim == nullptr || !Prim.IsVisible() || !Prim.bVisibleInRayTracing)
		{
			continue;
		}

		int32 InstanceWeight = 1;
		UInstancedStaticMeshComponent IsmComp = Cast<UInstancedStaticMeshComponent>(Prim);
		if (IsmComp != nullptr)
		{
			InstanceWeight = IsmComp.GetInstanceCount();
		}

		TotalRtInstances += InstanceWeight;
		if (Prim.Mobility == EComponentMobility::Movable)
		{
			MovableRtInstances += InstanceWeight;
		}
		else
		{
			StaticRtInstances += InstanceWeight;
		}

		FString CompClassName = Prim.GetClass().GetName();
		if (ClassHistogram.Contains(CompClassName))
		{
			ClassHistogram[CompClassName] = ClassHistogram[CompClassName] + InstanceWeight;
		}
		else
		{
			ClassHistogram.Add(CompClassName, InstanceWeight);
		}
	}
}

FJsonObject BreakdownJson;
for (auto Key, auto Value : ClassHistogram)
{
	BreakdownJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("tlasInstanceBudget", TlasInstanceBudget);
Report.SetNumberField("totalRtInstances", TotalRtInstances);
Report.SetNumberField("staticRtInstances", StaticRtInstances);
Report.SetNumberField("movableRtInstances", MovableRtInstances);
Report.SetBoolField("overBudget", TotalRtInstances > TlasInstanceBudget);
Report.SetObjectField("instancesByComponentClass", BreakdownJson);

if (TotalRtInstances > TlasInstanceBudget)
{
	Warning(f"Ray Tracing TLAS count ({TotalRtInstances}) exceeds budget ({TlasInstanceBudget}) in {World.GetName()}.");
}
else
{
	Log(f"Ray Tracing TLAS instance count is {TotalRtInstances} / {TlasInstanceBudget} ({MovableRtInstances} movable).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
