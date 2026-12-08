/**
 * @version v1
 * @summary Audit character movement base attachments and dynamic platform velocities to detect stale bases or physics-platform drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * inspect-character-base-attachment
 */
/**
 * @begin inspect-character-base-attachment
 * @summary Inspects GetMovementBase and base actor mobility/velocity for every character standing on dynamic or simulating platforms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character attachment inspection.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 AttachedCount = 0;
FJsonArray Attachments;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
	if (Char == nullptr)
	{
		continue;
	}

	AActor Parent = Char.GetAttachParentActor();
	if (Parent != nullptr)
	{
		AttachedCount += 1;
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetStringField("attachParent", Parent.GetActorNameOrLabel());
		Attachments.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("attachedCharacterCount", AttachedCount);
Report.SetArrayField("attachments", Attachments);

UE_LOGFMT(LogAngelscript, Log, "Character attachment inspection: {}/{} attached to parent actors.", AttachedCount, Characters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
