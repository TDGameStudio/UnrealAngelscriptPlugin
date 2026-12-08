/**
 * @version v1
 * @summary Audits seated character attachments to vehicles or mounts for seat socket drift, missing attach parents, or duplicate seat occupancy.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Attachment
 *
 * validate-vehicle-seat-socket-alignment
 */
/**
 * @begin validate-vehicle-seat-socket-alignment
 * @summary Inspects SeatedOccupant-tagged characters to verify valid vehicle/mount parent attachment, bounded relative offset, and unique seat socket usage.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle seat attachment audit.");
}

const float32 MaxSeatOffsetDriftCm = 35.0f;

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

TMap<FString, FString> OccupiedSeatKeyToRider;
int32 SeatedCount = 0;
FJsonArray Anomalies;

for (int32 i = 0; i < Characters.Num(); ++i)
{
	ACharacter Rider = Characters[i];
	if (Rider == nullptr)
	{
		continue;
	}

	bool bTaggedSeated = Rider.ActorHasTag(FName("SeatedOccupant")) || Rider.ActorHasTag(FName("MountedRider"));
	AActor ParentActor = Rider.GetAttachParentActor();
	if (!bTaggedSeated && ParentActor == nullptr)
	{
		continue;
	}

	SeatedCount += 1;
	USceneComponent RootComp = Rider.GetRootComponent();
	FName AttachSocket = (RootComp != nullptr) ? RootComp.GetAttachSocketName() : NAME_None;

	if (ParentActor == nullptr)
	{
		FJsonObject OrphanEntry;
		OrphanEntry.SetStringField("rider", Rider.GetActorNameOrLabel());
		OrphanEntry.SetStringField("issue", "TaggedSeatedWithoutAttachParent");
		Anomalies.AddObject(OrphanEntry);
		continue;
	}

	float32 RelOffsetCm = (RootComp != nullptr) ? RootComp.GetRelativeLocation().Size() : 0.0f;
	bool bSocketDrift = (RelOffsetCm > MaxSeatOffsetDriftCm);
	FString SeatKey = ParentActor.GetActorNameOrLabel() + "::" + AttachSocket.ToString();
	bool bDuplicateSeat = OccupiedSeatKeyToRider.Contains(SeatKey);

	if (bSocketDrift || bDuplicateSeat)
	{
		FJsonObject Entry;
		Entry.SetStringField("rider", Rider.GetActorNameOrLabel());
		Entry.SetStringField("vehicle", ParentActor.GetActorNameOrLabel());
		Entry.SetStringField("seatSocket", AttachSocket.ToString());
		Entry.SetNumberField("relativeOffsetCm", RelOffsetCm);
		Entry.SetBoolField("socketDrift", bSocketDrift);
		Entry.SetBoolField("duplicateSeatOccupancy", bDuplicateSeat);
		if (bDuplicateSeat)
		{
			Entry.SetStringField("existingOccupant", OccupiedSeatKeyToRider[SeatKey]);
		}
		Anomalies.AddObject(Entry);
	}
	else
	{
		OccupiedSeatKeyToRider.Add(SeatKey, Rider.GetActorNameOrLabel());
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("seatedOccupantsAudited", SeatedCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle seat attachment audit found {} alignment or duplicate-seat issues across {} riders.", Anomalies.Num(), SeatedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle seat attachment audit clean across {} seated occupants.", SeatedCount);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
