/**
 * @version v1
 * @summary Audits skeletal mesh components in the level that lack an active AnimInstance or still tick pose updates while hidden.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-skeletal-meshes-without-anim
 */
/**
 * @begin check-skeletal-meshes-without-anim
 * @summary Inspects all USkeletalMeshComponent instances for missing AnimInstance on ticking meshes and invisible bone-ticking configurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for skeletal mesh animation hygiene check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalSkelComps = 0;
int32 TickingWithoutLinkedAnimCount = 0;
int32 HiddenTickingSkelCount = 0;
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
		int32 LinkedCount = Comp.GetLinkedAnimInstances().Num();
		if (bCompTicking && LinkedCount == 0)
		{
			TickingWithoutLinkedAnimCount += 1;
			Issues.AddString("ticking-without-linked-anim-instances");
		}

		bool bIsHidden = Actor.IsHidden() || !Comp.IsVisible();
		if (bIsHidden && bCompTicking)
		{
			HiddenTickingSkelCount += 1;
			Issues.AddString("hidden-skeletal-mesh-ticking");
		}

		if (Issues.Num() > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Entry.SetBoolField("isHidden", bIsHidden);
			Entry.SetNumberField("linkedAnimInstances", LinkedCount);
			Entry.SetArrayField("issues", Issues);
			Anomalies.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSkeletalMeshComponents", TotalSkelComps);
Report.SetNumberField("tickingWithoutLinkedAnimCount", TickingWithoutLinkedAnimCount);
Report.SetNumberField("hiddenTickingSkelCount", HiddenTickingSkelCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Skeletal mesh hygiene: {} checked, {} ticking without linked anims, {} hidden ticking.", TotalSkelComps, TickingWithoutLinkedAnimCount, HiddenTickingSkelCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
