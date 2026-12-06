/**
 * @version v1
 * @summary Audit USkeletalMeshComponent visibility-based anim tick options, update rate optimizations, and paused-animation flags at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AnimRuntime
 *
 * audit-skeletal-mesh-anim-tick-and-visibility-optimization
 */
/**
 * @begin audit-skeletal-mesh-anim-tick-and-visibility-optimization
 * @summary Flags off-screen characters ticking full bone poses unnecessarily or visible characters with bPauseAnims or bNoSkeletonUpdate enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for skeletal mesh tick optimization audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray PerfWarnings;
FJsonArray BrokenVisuals;
int32 SkelMeshCount = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Owner.GetComponentsByClass(SkelComps);

	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr || Skel.GetSkeletalMeshAsset() == nullptr)
		{
			continue;
		}

		SkelMeshCount += 1;
		bool bVisible = Skel.IsVisible() && !Owner.IsHidden();
		EVisibilityBasedAnimTickOption TickOpt = Skel.VisibilityBasedAnimTickOption;

		if (bVisible && (Skel.bPauseAnims || Skel.bNoSkeletonUpdate))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Skel.GetName());
			Item.SetBoolField("pauseAnims", Skel.bPauseAnims);
			Item.SetBoolField("noSkeletonUpdate", Skel.bNoSkeletonUpdate);
			BrokenVisuals.AddObject(Item);
		}

		if (TickOpt == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones && !Skel.bEnableUpdateRateOptimizations)
		{
			FJsonObject Warn;
			Warn.SetStringField("actor", Owner.GetActorNameOrLabel());
			Warn.SetStringField("component", Skel.GetName());
			Warn.SetStringField("tickOption", f"{TickOpt}");
			Warn.SetBoolField("uroEnabled", Skel.bEnableUpdateRateOptimizations);
			PerfWarnings.AddObject(Warn);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("skeletalMeshCount", SkelMeshCount);
Report.SetNumberField("brokenVisualCount", BrokenVisuals.Num());
Report.SetNumberField("perfWarningCount", PerfWarnings.Num());
Report.SetArrayField("brokenVisuals", BrokenVisuals);
Report.SetArrayField("perfWarnings", PerfWarnings);

Log(f"Skeletal mesh anim tick audit checked {SkelMeshCount} meshes ({BrokenVisuals.Num()} paused/frozen visible, {PerfWarnings.Num()} always-ticking without URO).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
