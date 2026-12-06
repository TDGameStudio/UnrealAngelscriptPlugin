/**
 * @version v1
 * @summary Nudges every selected actor forward along its own local forward vector by a fixed distance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * offset-actors-along-local-forward-vector
 */
/**
 * @begin offset-actors-along-local-forward-vector
 * @summary Computes each selected actor's local GetActorForwardVector() and translates it forward by 50 cm while preserving rotation.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> Selected = ActorSubsystem.GetSelectedLevelActors();
float64 ForwardDistanceCm = 50.0;
int32 MovedCount = 0;
FJsonArray MovedEntries;

for (int32 Index = 0; Index < Selected.Num(); ++Index)
{
	AActor Actor = Selected[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector ForwardDir = Actor.GetActorForwardVector().GetSafeNormal();
	FVector OldLoc = Actor.GetActorLocation();
	FVector NewLoc = OldLoc + (ForwardDir * ForwardDistanceCm);

	Actor.Modify();
	Actor.SetActorLocation(NewLoc);
	MovedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("newX", NewLoc.X);
	Entry.SetNumberField("newY", NewLoc.Y);
	Entry.SetNumberField("newZ", NewLoc.Z);
	MovedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("forwardDistanceCm", ForwardDistanceCm);
Report.SetNumberField("movedCount", MovedCount);
Report.SetArrayField("movedActors", MovedEntries);

Log(f"Offset {MovedCount} selected actors by {ForwardDistanceCm} cm along their local forward axes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
