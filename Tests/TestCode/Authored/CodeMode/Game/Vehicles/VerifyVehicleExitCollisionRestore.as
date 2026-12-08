/**
 * @version v1
 * @summary Verifies that dismounted characters have capsule collision and CharacterMovement properly re-enabled after exiting a vehicle or mount.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:CollisionTrace
 *
 * verify-vehicle-exit-collision-restore
 */
/**
 * @begin verify-vehicle-exit-collision-restore
 * @summary Audits unattached, visible ACharacter actors to catch capsules left with NoCollision or movement left in MOVE_None after vehicle exit.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle exit collision re-enablement audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 UnmountedAudited = 0;
FJsonArray BrokenCharacters;

for (int32 i = 0; i < Characters.Num(); ++i)
{
	ACharacter Char = Characters[i];
	if (Char == nullptr || Char.IsHidden())
	{
		continue;
	}

	if (Char.GetAttachParentActor() != nullptr || Char.ActorHasTag(FName("SeatedOccupant")) || Char.ActorHasTag(FName("MountedRider")))
	{
		continue;
	}

	UnmountedAudited += 1;
	UCapsuleComponent Capsule = Cast<UCapsuleComponent>(Char.GetRootComponent());
	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();

	bool bActorCollisionOff = (Capsule == nullptr || Capsule.GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	bool bCapsuleCollisionOff = (Capsule != nullptr && Capsule.GetCollisionEnabled() != ECollisionEnabled::QueryAndPhysics);
	bool bMoveComponentDisabled = (MoveComp != nullptr && (!MoveComp.IsActive() || MoveComp.MovementMode == EMovementMode::MOVE_None));

	if (bActorCollisionOff || bCapsuleCollisionOff || bMoveComponentDisabled)
	{
		FJsonObject Entry;
		Entry.SetStringField("character", Char.GetActorNameOrLabel());
		Entry.SetBoolField("actorCollisionOff", bActorCollisionOff);
		Entry.SetBoolField("capsuleCollisionNotQueryAndPhysics", bCapsuleCollisionOff);
		Entry.SetBoolField("moveComponentDisabledOrNone", bMoveComponentDisabled);
		if (Capsule != nullptr)
		{
			Entry.SetStringField("capsuleProfile", Capsule.GetCollisionProfileName().ToString());
		}
		BrokenCharacters.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("unmountedCharactersAudited", UnmountedAudited);
Report.SetNumberField("brokenCharacterCount", BrokenCharacters.Num());
Report.SetArrayField("brokenCharacters", BrokenCharacters);

if (BrokenCharacters.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle exit collision audit found {} dismounted characters with disabled collision or movement.", BrokenCharacters.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle exit collision re-enablement audit passed across {} unmounted characters.", UnmountedAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
