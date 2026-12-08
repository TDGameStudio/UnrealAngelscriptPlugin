/**
 * @version v1
 * @summary Validate weapon muzzle clearance by tracing from each live character eye position to its attached weapon muzzle to catch wall-clipping exploits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-weapon-muzzle-clearance
 */
/**
 * @begin validate-weapon-muzzle-clearance
 * @summary Runs world-static line traces between character viewpoints and attached Weapon tagged actors to detect obstructed muzzles poking through geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for weapon muzzle clearance check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Occlusions;
int32 WeaponsChecked = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	TArray<AActor> Attached;
	GetAllActorsOfClass(Attached);

	FVector EyeLocation = CharActor.GetActorLocation() + FVector(0.0, 0.0, 64.0);
	for (int32 AIdx = 0; AIdx < Attached.Num(); ++AIdx)
	{
		AActor Weapon = Attached[AIdx];
		if (Weapon == nullptr || !Weapon.ActorHasTag(FName("Weapon")))
		{
			continue;
		}

		WeaponsChecked += 1;
		FVector MuzzleLocation = Weapon.GetActorLocation() + Weapon.GetActorRotation().Vector() * 45.0;
		FHitResult Hit;
		bool bBlocked = World.LineTraceSingleByChannel(Hit, EyeLocation, MuzzleLocation, ECollisionChannel::ECC_Visibility);
		if (bBlocked)
		{
			FJsonObject Item;
			Item.SetStringField("character", CharActor.GetActorNameOrLabel());
			Item.SetStringField("weapon", Weapon.GetActorNameOrLabel());
			Item.SetStringField("blockingActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "WorldGeometry");
			Item.SetNumberField("hitDistance", Hit.Distance);
			Occlusions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("weaponsChecked", WeaponsChecked);
Report.SetNumberField("occlusionCount", Occlusions.Num());
Report.SetBoolField("passed", Occlusions.Num() == 0);
Report.SetArrayField("occlusions", Occlusions);

UE_LOGFMT(LogAngelscript, Log, "Weapon muzzle clearance check tested {} attached weapons ({} wall occlusions).", WeaponsChecked, Occlusions.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
