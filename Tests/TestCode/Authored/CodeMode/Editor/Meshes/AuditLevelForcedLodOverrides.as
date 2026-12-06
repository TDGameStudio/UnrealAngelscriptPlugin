/**
 * @version v1
 * @summary Detects static and skeletal mesh components in the current level with leftover ForcedLodModel or MinLOD overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * audit-level-forced-lod-overrides
 */
/**
 * @begin audit-level-forced-lod-overrides
 * @summary Scans all actors in the current world for UStaticMeshComponent and USkeletalMeshComponent instances with forced or clamped LOD locks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for LOD override auditing.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

FJsonArray StaticLocks;
FJsonArray SkeletalLocks;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> StaticComps;
	Actor.GetComponentsByClass(StaticComps);
	for (int32 Idx = 0; Idx < StaticComps.Num(); ++Idx)
	{
		UStaticMeshComponent Comp = StaticComps[Idx];
		if (Comp != nullptr && (Comp.ForcedLodModel > 0 || Comp.bOverrideMinLOD))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{Comp.GetName()}");
			Item.SetNumberField("forcedLodModel", Comp.ForcedLodModel);
			Item.SetBoolField("overrideMinLod", Comp.bOverrideMinLOD);
			Item.SetNumberField("minLod", Comp.MinLOD);
			StaticLocks.AddObject(Item);
		}
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 Idx = 0; Idx < SkelComps.Num(); ++Idx)
	{
		USkeletalMeshComponent Comp = SkelComps[Idx];
		if (Comp != nullptr && (Comp.GetForcedLOD() > 0 || Comp.bOverrideMinLod))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{Comp.GetName()}");
			Item.SetNumberField("forcedLod", Comp.GetForcedLOD());
			Item.SetBoolField("overrideMinLod", Comp.bOverrideMinLod);
			Item.SetNumberField("minLodModel", Comp.MinLodModel);
			SkeletalLocks.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("staticLockCount", StaticLocks.Num());
Report.SetNumberField("skeletalLockCount", SkeletalLocks.Num());
Report.SetArrayField("staticLocks", StaticLocks);
Report.SetArrayField("skeletalLocks", SkeletalLocks);

Log(f"Found {StaticLocks.Num()} static mesh and {SkeletalLocks.Num()} skeletal mesh forced-LOD overrides in {World.GetName()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
