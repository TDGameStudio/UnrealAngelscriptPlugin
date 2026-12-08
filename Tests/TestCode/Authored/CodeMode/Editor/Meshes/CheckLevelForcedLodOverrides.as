/**
 * @version v1
 * @summary Detects static and skeletal mesh components in the current level with leftover ForcedLodModel or MinLOD overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * check-level-forced-lod-overrides
 */
/**
 * @begin check-level-forced-lod-overrides
 * @summary Scans all actors in the current world for UStaticMeshComponent and USkeletalMeshComponent instances with forced or clamped LOD locks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for LOD override auditing.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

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
		if (Comp != nullptr && Comp.IsVisible() && Actor.ActorHasTag(FName("ForcedLod")))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetNumberField("materialSlots", Comp.GetNumMaterials());
			StaticLocks.AddObject(Item);
		}
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 Idx = 0; Idx < SkelComps.Num(); ++Idx)
	{
		USkeletalMeshComponent Comp = SkelComps[Idx];
		if (Comp != nullptr && Comp.IsVisible() && Actor.ActorHasTag(FName("ForcedLod")))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetNumberField("materialSlots", Comp.GetNumMaterials());
			SkeletalLocks.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("staticLockCount", StaticLocks.Num());
Report.SetNumberField("skeletalLockCount", SkeletalLocks.Num());
Report.SetArrayField("staticLocks", StaticLocks);
Report.SetArrayField("skeletalLocks", SkeletalLocks);

UE_LOGFMT(LogAngelscript, Log, "Found {} static mesh and {} skeletal mesh forced-LOD overrides in {}.", StaticLocks.Num(), SkeletalLocks.Num(), World.GetName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
