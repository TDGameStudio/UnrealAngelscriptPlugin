/**
 * @version v1
 * @summary Validate weapon muzzle clearance by tracing from each live character eye position to its attached weapon muzzle to catch wall-clipping exploits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * validate-weapon-socket-and-muzzle-trace-clearance
 */
/**
 * @begin validate-weapon-socket-and-muzzle-trace-clearance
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
	CharActor.GetAttachedActors(Attached, true);

	FVector EyeLocation = CharActor.GetActorLocation() + FVector(0.0, 0.0, 64.0);
	for (int32 AIdx = 0; AIdx < Attached.Num(); ++AIdx)
	{
		AActor Weapon = Attached[AIdx];
		if (Weapon == nullptr || !Weapon.ActorHasTag(n"Weapon"))
		{
			continue;
		}

		WeaponsChecked += 1;
		FVector MuzzleLocation = Weapon.GetActorLocation() + Weapon.GetActorForwardVector() * 45.0;
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(CharActor);
		Params.AddIgnoredActor(Weapon);

		bool bBlocked = System::LineTraceSingleByChannel(Hit, EyeLocation, MuzzleLocation, ECollisionChannel::ECC_WorldStatic, Params);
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
Report.SetStringField("world", World.GetName());
Report.SetNumberField("weaponsChecked", WeaponsChecked);
Report.SetNumberField("occlusionCount", Occlusions.Num());
Report.SetBoolField("passed", Occlusions.Num() == 0);
Report.SetArrayField("occlusions", Occlusions);

Log(f"Weapon muzzle clearance check tested {WeaponsChecked} attached weapons ({Occlusions.Num()} wall occlusions).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
