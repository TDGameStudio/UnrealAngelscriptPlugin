/**
 * @version v1
 * @summary Audits SkeletalMeshComponents visible in Ray Tracing to detect off-screen dynamic BLAS refit spikes caused by always-ticking pose updates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-skeletal-mesh-ray-tracing-dynamic-geometry-cost
 */
/**
 * @begin audit-skeletal-mesh-ray-tracing-dynamic-geometry-cost
 * @summary Scans USkeletalMeshComponents with bVisibleInRayTracing enabled and flags components using AlwaysTickPoseAndRefreshBones.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray ExpensiveDynamicBlas;
int32 TotalRtSkelComps = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);

	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent SkelComp = SkelComps[CompIdx];
		if (SkelComp == nullptr || !SkelComp.bVisibleInRayTracing)
		{
			continue;
		}

		TotalRtSkelComps += 1;
		if (SkelComp.VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", SkelComp.GetName());
			Entry.SetNumberField("boundsRadiusCm", SkelComp.Bounds.SphereRadius);
			Entry.SetStringField("tickOption", "AlwaysTickPoseAndRefreshBones");
			Entry.SetStringField("issue", "Triggers dynamic Ray Tracing BLAS skinning and refit even when off-screen.");
			ExpensiveDynamicBlas.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalRtSkeletalComponents", TotalRtSkelComps);
Report.SetNumberField("expensiveDynamicBlasCount", ExpensiveDynamicBlas.Num());
Report.SetArrayField("expensiveDynamicBlas", ExpensiveDynamicBlas);

if (ExpensiveDynamicBlas.Num() > 0)
{
	Warning(f"Found {ExpensiveDynamicBlas.Num()} Ray Tracing skeletal meshes refreshing bones off-screen every frame.");
}
else
{
	Log(f"All {TotalRtSkelComps} Ray Tracing skeletal meshes use visibility-culled bone refresh modes.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
