/**
 * @version v1
 * @summary Checks spherical spawn zones around squad spawn points via overlap queries to ensure clear formation space.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-spawn-zone-radius-free-space
 */
/**
 * @begin verify-spawn-zone-radius-free-space
 * @summary Executes OverlapMultiByChannel using a 250 cm squad formation sphere around SquadSpawn actors to detect blocking obstructions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for squad spawn zone clearance audit.");
}

TArray<AActor> SquadSpawns;
GetAllActorsOfClassWithTag(FName("SquadSpawn"), SquadSpawns);

const float32 FormationRadius = 250.0f;
FCollisionShape ZoneSphere = FCollisionShape::MakeSphere(FormationRadius);

int32 ClearZones = 0;
int32 EncroachedZones = 0;
FJsonArray Encroachments;

for (int32 Index = 0; Index < SquadSpawns.Num(); ++Index)
{
	AActor Spawn = SquadSpawns[Index];
	if (Spawn == nullptr)
	{
		continue;
	}

	FVector Center = Spawn.GetActorLocation() + FVector(0.0, 0.0, 120.0);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Spawn);

	TArray<FOverlapResult> Overlaps;
	World.OverlapMultiByChannel(
		Overlaps,
		Center,
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		ZoneSphere,
		Params
	);

	int32 BlockingCount = 0;
	for (int32 O = 0; O < Overlaps.Num(); ++O)
	{
		if (Overlaps[O].GetbBlockingHit())
		{
			BlockingCount += 1;
		}
	}

	if (BlockingCount > 0)
	{
		EncroachedZones += 1;
		FJsonObject Item;
		Item.SetStringField("squadSpawn", Spawn.GetActorNameOrLabel());
		Item.SetNumberField("blockingOverlaps", BlockingCount);
		Item.SetNumberField("totalOverlaps", Overlaps.Num());
		Encroachments.AddObject(Item);
	}
	else
	{
		ClearZones += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("squadSpawnsAudited", SquadSpawns.Num());
Report.SetNumberField("clearZones", ClearZones);
Report.SetNumberField("encroachedZones", EncroachedZones);
Report.SetArrayField("encroachments", Encroachments);

UE_LOGFMT(LogAngelscript, Log, "Squad spawn zone audit: {} clear, {} encroached within {} cm.", ClearZones, EncroachedZones, FormationRadius);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
