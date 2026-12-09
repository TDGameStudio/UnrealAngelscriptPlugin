/**
 * @version v1
 * @summary Audits BlockingVolume actors to verify blocking collision is active and flag volumes mistakenly set to NoCollision or Overlap.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-blocking-volume-collision-profiles
 */
/**
 * @begin check-blocking-volume-collision-profiles
 * @summary Inspects BlockingVolume primitive components for disabled collision or non-blocking collision profiles.
 * @topic CodeMode
 */
TArray<ABlockingVolume> BlockingVolumes;
GetAllActorsOfClass(BlockingVolumes);

int32 MisconfiguredCount = 0;
FJsonArray Misconfigured;

for (int32 Index = 0; Index < BlockingVolumes.Num(); ++Index)
{
	ABlockingVolume Volume = BlockingVolumes[Index];
	if (Volume == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Volume.GetComponentsByClass(Prims);
	for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Prims[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		FName Profile = Prim.GetCollisionProfileName();
		ECollisionEnabled CollisionMode = Prim.GetCollisionEnabled();
		bool bDisabled = CollisionMode == ECollisionEnabled::NoCollision;
		bool bOverlapProfile = Profile == FName("OverlapAll") || Profile == FName("OverlapAllDynamic") || Profile == FName("Trigger");

		if (bDisabled || bOverlapProfile)
		{
			MisconfiguredCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", Volume.GetActorNameOrLabel());
			Entry.SetStringField("collisionProfile", Profile.ToString());
			Entry.SetBoolField("collisionDisabled", bDisabled);
			Entry.SetBoolField("usesOverlapProfile", bOverlapProfile);
			Misconfigured.AddObject(Entry);
		}
	}
}

if (MisconfiguredCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} misconfigured BlockingVolumes out of {} total.", MisconfiguredCount, BlockingVolumes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BlockingVolumes have active blocking collision.", BlockingVolumes.Num());
}

FJsonObject Report;
Report.SetNumberField("totalBlockingVolumes", BlockingVolumes.Num());
Report.SetNumberField("misconfiguredCount", MisconfiguredCount);
Report.SetArrayField("misconfiguredVolumes", Misconfigured);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
