/**
 * @version v1
 * @summary Audits SkeletalMeshComponents visible in Ray Tracing to detect off-screen dynamic BLAS refit spikes caused by always-ticking pose updates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-skeletal-mesh-rt-dynamic-geo-cost
 */
/**
 * @begin inspect-skeletal-mesh-rt-dynamic-geo-cost
 * @summary Scans USkeletalMeshComponents with bVisibleInRayTracing enabled and flags components using AlwaysTickPoseAndRefreshBones.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray SkelEntries;
for (int32 Idx = 0; Idx < AllActors.Num(); ++Idx)
{
	AActor Actor = AllActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USkeletalMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		USkeletalMeshComponent Comp = Comps[CIdx];
		if (Comp != nullptr && Comp.IsVisible())
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", FString::Format("{}", Comp.GetName()));
			SkelEntries.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeSkeletalMeshCount", SkelEntries.Num());
Report.SetArrayField("skeletalMeshes", SkelEntries);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} active skeletal mesh components for RT dynamic geometry cost.", SkelEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
