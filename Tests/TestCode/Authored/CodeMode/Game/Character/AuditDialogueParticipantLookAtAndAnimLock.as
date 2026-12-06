/**
 * @version v1
 * @summary Audits dialogue participant characters for lingering movement-mode locks or stuck talk montages after conversation exit.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:Animation
 *
 * audit-dialogue-participant-look-at-and-anim-lock
 */
/**
 * @begin audit-dialogue-participant-look-at-and-anim-lock
 * @summary Checks characters tagged DialogueParticipant when no dialogue is active to detect MOVE_None movement locks or lingering dialogue montages.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dialogue participant anim-lock audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 AuditedParticipants = 0;
FJsonArray StuckParticipants;

for (int32 i = 0; i < Characters.Num(); ++i)
{
	ACharacter Char = Characters[i];
	if (Char == nullptr || !Char.ActorHasTag(n"DialogueParticipant"))
	{
		continue;
	}

	if (Char.ActorHasTag(n"State:InDialogue"))
	{
		continue;
	}

	AuditedParticipants += 1;
	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();
	bool bMoveLocked = (MoveComp != nullptr && MoveComp.MovementMode == EMovementMode::MOVE_None);

	bool bStuckDialogueMontage = false;
	FString ActiveMontageName = "";
	USkeletalMeshComponent Mesh = Char.GetMesh();
	if (Mesh != nullptr && Mesh.GetAnimInstance() != nullptr)
	{
		UAnimInstance Anim = Mesh.GetAnimInstance();
		if (Anim.IsAnyMontagePlaying() && Anim.GetCurrentActiveMontage() != nullptr)
		{
			ActiveMontageName = Anim.GetCurrentActiveMontage().GetName();
			if (ActiveMontageName.Contains("Dialogue") || ActiveMontageName.Contains("Talk") || ActiveMontageName.Contains("Cutscene"))
			{
				bStuckDialogueMontage = true;
			}
		}
	}

	if (bMoveLocked || bStuckDialogueMontage)
	{
		FJsonObject Entry;
		Entry.SetStringField("character", Char.GetActorNameOrLabel());
		Entry.SetBoolField("movementModeNone", bMoveLocked);
		Entry.SetBoolField("stuckDialogueMontage", bStuckDialogueMontage);
		Entry.SetStringField("activeMontage", ActiveMontageName);
		StuckParticipants.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedParticipants", AuditedParticipants);
Report.SetNumberField("stuckParticipantCount", StuckParticipants.Num());
Report.SetArrayField("stuckParticipants", StuckParticipants);

if (StuckParticipants.Num() > 0)
{
	Warning(f"Dialogue participant audit found {StuckParticipants.Num()} characters with lingering movement or montage locks.");
}
else
{
	Log(f"Dialogue participant anim-lock audit passed across {AuditedParticipants} characters.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
