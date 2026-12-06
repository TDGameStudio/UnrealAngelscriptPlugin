/**
 * @version v1
 * @summary Audits skeletal mesh components in the level that lack an active AnimInstance or still tick pose updates while hidden.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-skeletal-mesh-actors-without-animation
 */
/**
 * @begin audit-skeletal-mesh-actors-without-animation
 * @summary Inspects all USkeletalMeshComponent instances for missing AnimInstance on ticking meshes and invisible bone-ticking configurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for skeletal mesh animation hygiene audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalSkelComps = 0;
int32 TickingWithoutAnimCount = 0;
int32 HiddenAlwaysTickPoseCount = 0;
FJsonArray Anomalies;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);

	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Comp = SkelComps[CompIdx];
		if (Comp == nullptr || Comp.GetSkeletalMeshAsset() == nullptr)
		{
			continue;
		}

		TotalSkelComps += 1;
		FJsonArray Issues;

		bool bCompTicking = Comp.IsComponentTickEnabled();
		if (bCompTicking && Comp.GetAnimInstance() == nullptr && Comp.GetAnimationMode() == EAnimationMode::AnimationBlueprint)
		{
			TickingWithoutAnimCount += 1;
			Issues.AddString("ticking-without-anim-instance");
		}

		bool bIsHidden = Actor.IsHidden() || !Comp.IsVisible();
		if (bIsHidden && Comp.VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones)
		{
			HiddenAlwaysTickPoseCount += 1;
			Issues.AddString("hidden-always-tick-pose-and-bones");
		}

		if (Issues.Num() > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Comp.GetName()}");
			Entry.SetBoolField("isHidden", bIsHidden);
			Entry.SetArrayField("issues", Issues);
			Anomalies.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSkeletalMeshComponents", TotalSkelComps);
Report.SetNumberField("tickingWithoutAnimCount", TickingWithoutAnimCount);
Report.SetNumberField("hiddenAlwaysTickPoseCount", HiddenAlwaysTickPoseCount);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Skeletal mesh hygiene: {TotalSkelComps} checked, {TickingWithoutAnimCount} ticking without AnimInstance, {HiddenAlwaysTickPoseCount} hidden always-ticking bones.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
