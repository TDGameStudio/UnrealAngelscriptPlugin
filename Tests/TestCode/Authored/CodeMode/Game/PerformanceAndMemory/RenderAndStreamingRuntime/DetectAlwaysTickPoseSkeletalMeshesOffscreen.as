/**
 * @version v1
 * @summary Detect offscreen SkeletalMeshComponents configured with AlwaysTickPoseAndRefreshBones wasting CPU skinning work.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-always-tick-pose-skeletal-meshes-offscreen
 */
/**
 * @begin detect-always-tick-pose-skeletal-meshes-offscreen
 * @summary Finds live USkeletalMeshComponents refreshing bones every frame despite not being recently rendered on screen.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for offscreen SkeletalMesh tick audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AlwaysRefreshTotal = 0;
int32 OffscreenWastefulCount = 0;
FJsonArray Offenders;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr || !Skel.IsVisible())
		{
			continue;
		}

		if (Skel.VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones)
		{
			AlwaysRefreshTotal += 1;
			if (!Skel.WasRecentlyRendered(1.0f))
			{
				OffscreenWastefulCount += 1;
				if (Offenders.Num() < 30)
				{
					FJsonObject Item;
					Item.SetStringField("actor", Actor.GetActorNameOrLabel());
					Item.SetStringField("component", Skel.GetName());
					Item.SetBoolField("uroEnabled", Skel.bEnableUpdateRateOptimizations);
					Item.SetNumberField("boundsRadiusCm", Skel.GetBoundsRadius());
					Offenders.AddObject(Item);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("alwaysTickAndRefreshCount", AlwaysRefreshTotal);
Report.SetNumberField("offscreenAlwaysRefreshOffenders", OffscreenWastefulCount);
Report.SetArrayField("offscreenOffenderSamples", Offenders);

Log(f"Offscreen SkeletalMesh audit: {OffscreenWastefulCount}/{AlwaysRefreshTotal} AlwaysTickPoseAndRefreshBones components were not rendered in the last 1.0s.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
