/**
 * @version v1
 * @summary Audit runtime skeletal mesh components for always-tick-pose settings combined with every-frame ticking on non-player meshes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AnimRuntime
 *
 * audit-skeletal-mesh-component-tick-pose-options
 */
/**
 * @begin audit-skeletal-mesh-component-tick-pose-options
 * @summary Inspects all USkeletalMeshComponents for AlwaysTickPoseAndRefreshBones and zero tick interval on non-player actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for skeletal mesh tick pose audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalSkelComps = 0;
int32 AlwaysTickPoseCount = 0;
int32 NonPlayerAlwaysTickCount = 0;
FJsonArray FlaggedMeshes;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	APawn AsPawn = Cast<APawn>(Actor);
	bool bIsPlayer = AsPawn != nullptr && AsPawn.IsPlayerControlled();

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);

	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr || !Skel.IsComponentTickEnabled())
		{
			continue;
		}

		TotalSkelComps += 1;
		bool bAlwaysRefresh = Skel.VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		if (bAlwaysRefresh)
		{
			AlwaysTickPoseCount += 1;
			if (!bIsPlayer && Skel.PrimaryComponentTick.TickInterval <= 0.0f)
			{
				NonPlayerAlwaysTickCount += 1;
				if (FlaggedMeshes.Num() < 40)
				{
					FJsonObject Item;
					Item.SetStringField("actor", Actor.GetActorNameOrLabel());
					Item.SetStringField("component", Skel.GetName());
					Item.SetBoolField("enableUpdateRateOptimizations", Skel.bEnableUpdateRateOptimizations);
					Item.SetNumberField("tickInterval", Skel.PrimaryComponentTick.TickInterval);
					FlaggedMeshes.AddObject(Item);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("tickingSkeletalMeshComponents", TotalSkelComps);
Report.SetNumberField("alwaysTickPoseAndRefreshBonesCount", AlwaysTickPoseCount);
Report.SetNumberField("nonPlayerAlwaysTickEveryFrameCount", NonPlayerAlwaysTickCount);
Report.SetArrayField("flaggedMeshes", FlaggedMeshes);

Log(f"Skeletal tick pose audit: {NonPlayerAlwaysTickCount} non-player meshes always ticking pose & refreshing bones every frame.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
