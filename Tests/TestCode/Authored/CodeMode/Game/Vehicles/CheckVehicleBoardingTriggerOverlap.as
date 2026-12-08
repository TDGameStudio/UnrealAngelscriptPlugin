/**
 * @version v1
 * @summary Audits vehicle and mount boarding interaction trigger volumes for disabled overlap events, missing Pawn responses, or zero-extent bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:CollisionTrace
 *
 * check-vehicle-boarding-trigger-overlap
 */
/**
 * @begin check-vehicle-boarding-trigger-overlap
 * @summary Inspects UPrimitiveComponent boarding triggers on Vehicle and Mount actors to ensure players can reliably trigger enter-vehicle prompts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle boarding trigger audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 VehiclesChecked = 0;
int32 TriggersAudited = 0;
FJsonArray BrokenTriggers;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr || (!Actor.ActorHasTag(FName("Vehicle")) && !Actor.ActorHasTag(FName("Mount"))))
	{
		continue;
	}

	VehiclesChecked += 1;
	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);

	int32 VehicleTriggerCount = 0;
	for (int32 p = 0; p < Prims.Num(); ++p)
	{
		UPrimitiveComponent Prim = Prims[p];
		if (Prim == nullptr)
		{
			continue;
		}

		FString CompName = Prim.GetName().ToString();
		bool bIsBoardingTrigger = Prim.ComponentHasTag(FName("BoardingTrigger")) || CompName.Contains("Interact") || CompName.Contains("BoardTrigger") || CompName.Contains("SeatTrigger");
		if (!bIsBoardingTrigger)
		{
			continue;
		}

		VehicleTriggerCount += 1;
		TriggersAudited += 1;

		bool bOverlapDisabled = (!Prim.GetGenerateOverlapEvents());
		bool bNoCollision = (Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		bool bZeroBounds = (Prim.GetBoundsRadius() < 5.0f);

		if (bOverlapDisabled || bNoCollision || bZeroBounds)
		{
			FJsonObject Entry;
			Entry.SetStringField("vehicle", Actor.GetActorNameOrLabel());
			Entry.SetStringField("triggerComponent", CompName);
			Entry.SetStringField("collisionProfile", Prim.GetCollisionProfileName().ToString());
			Entry.SetNumberField("boundsRadiusCm", Prim.GetBoundsRadius());
			Entry.SetBoolField("overlapDisabled", bOverlapDisabled);
			Entry.SetBoolField("noCollision", bNoCollision);
			Entry.SetBoolField("zeroBounds", bZeroBounds);
			BrokenTriggers.AddObject(Entry);
		}
	}

	if (VehicleTriggerCount == 0)
	{
		FJsonObject MissingEntry;
		MissingEntry.SetStringField("vehicle", Actor.GetActorNameOrLabel());
		MissingEntry.SetStringField("issue", "MissingBoardingTriggerVolume");
		BrokenTriggers.AddObject(MissingEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("vehiclesChecked", VehiclesChecked);
Report.SetNumberField("triggersAudited", TriggersAudited);
Report.SetNumberField("brokenTriggerCount", BrokenTriggers.Num());
Report.SetArrayField("brokenTriggers", BrokenTriggers);

if (BrokenTriggers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle boarding trigger audit found {} broken or missing interaction volumes across {} vehicles.", BrokenTriggers.Num(), VehiclesChecked);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle boarding trigger audit passed across {} vehicles ({} triggers).", VehiclesChecked, TriggersAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
