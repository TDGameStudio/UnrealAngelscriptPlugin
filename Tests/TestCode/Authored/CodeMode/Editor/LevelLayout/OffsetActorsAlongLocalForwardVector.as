/**
 * @version v1
 * @summary Nudges every selected actor forward along its own local forward vector by a fixed distance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * offset-actors-along-local-forward-vector
 */
/**
 * @begin offset-actors-along-local-forward-vector
 * @summary Computes each selected actor's local GetActorForwardVector() and translates it forward by 50 cm while preserving rotation.
 * @topic CodeMode
 */

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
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

	FVector ForwardDir = Actor.GetActorRotation().Vector().GetSafeNormal();
	FVector OldLoc = Actor.GetActorLocation();
	FVector NewLoc = OldLoc + (ForwardDir * ForwardDistanceCm);

	Actor.Modify();
	{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(NewLoc, false, _Sweep, true); } }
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

UE_LOGFMT(LogAngelscript, Log, "Offset {} selected actors by {} cm along their local forward axes.", MovedCount, ForwardDistanceCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
