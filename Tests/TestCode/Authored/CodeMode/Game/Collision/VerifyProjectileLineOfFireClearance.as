/**
 * @version v1
 * @summary Traces forward from turret muzzle markers to verify safe projectile arming clearance free of nearby level geometry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-projectile-line-of-fire-clearance
 */
/**
 * @begin verify-projectile-line-of-fire-clearance
 * @summary Casts forward line traces along the aim axis of TurretMuzzle tagged actors to flag obstructions inside minimum safe firing distance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for turret line-of-fire audit.");
}

TArray<AActor> Muzzles;
GetAllActorsOfClassWithTag(FName("TurretMuzzle"), Muzzles);

const float64 SafeArmingDistanceCm = 300.0;
int32 ClearMuzzles = 0;
int32 ObstructedMuzzles = 0;
FJsonArray Obstructions;

for (int32 Index = 0; Index < Muzzles.Num(); ++Index)
{
	AActor Muzzle = Muzzles[Index];
	if (Muzzle == nullptr)
	{
		continue;
	}

	FVector Start = Muzzle.GetActorLocation();
	FVector Forward = Muzzle.GetActorRotation().Vector().GetSafeNormal();
	FVector End = Start + Forward * SafeArmingDistanceCm;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Muzzle);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (bHit)
	{
		ObstructedMuzzles += 1;
		FJsonObject Item;
		Item.SetStringField("muzzle", Muzzle.GetActorNameOrLabel());
		Item.SetNumberField("obstructionDistanceCm", Hit.Distance);
		Item.SetStringField("hitActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
		Obstructions.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Turret muzzle {} obstructed at {} cm.", Muzzle.GetActorNameOrLabel(), Hit.Distance);
	}
	else
	{
		ClearMuzzles += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("muzzlesAudited", Muzzles.Num());
Report.SetNumberField("clearMuzzles", ClearMuzzles);
Report.SetNumberField("obstructedMuzzles", ObstructedMuzzles);
Report.SetArrayField("obstructions", Obstructions);

UE_LOGFMT(LogAngelscript, Log, "Projectile line-of-fire audit complete: {} clear, {} obstructed within {} cm.", ClearMuzzles, ObstructedMuzzles, SafeArmingDistanceCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
