/**
 * @version v1
 * @summary Aligns all selected level actors onto a common line parallel to the world X axis using the first selected actor as anchor.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * align-selected-actors-along-x-axis
 */
/**
 * @begin align-selected-actors-along-x-axis
 * @summary Locks the Y and Z world coordinates of every selected actor to the anchor actor while preserving each actor's X position.
 * @topic CodeMode
 */

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
FJsonObject Report;

if (Selected.Num() < 2 || Selected[0] == nullptr)
{
	UE_LOGFMT(LogAngelscript, Warning, "Select at least two actors to align along the X axis.");
	Report.SetBoolField("aligned", false);
	Report.SetNumberField("selectedCount", Selected.Num());
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	AActor Anchor = Selected[0];
	FVector AnchorLoc = Anchor.GetActorLocation();
	int32 MovedCount = 0;
	FJsonArray MovedNames;

	for (int32 Index = 1; Index < Selected.Num(); ++Index)
	{
		AActor Actor = Selected[Index];
		if (Actor == nullptr)
		{
			continue;
		}

		FVector Loc = Actor.GetActorLocation();
		FVector AlignedLoc(Loc.X, AnchorLoc.Y, AnchorLoc.Z);
		Actor.Modify();
		{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(AlignedLoc, false, _Sweep, true); } }
		MovedCount += 1;
		MovedNames.AddString(Actor.GetActorNameOrLabel());
	}

	Report.SetBoolField("aligned", true);
	Report.SetStringField("anchorActor", Anchor.GetActorNameOrLabel());
	Report.SetNumberField("anchorY", AnchorLoc.Y);
	Report.SetNumberField("anchorZ", AnchorLoc.Z);
	Report.SetNumberField("movedCount", MovedCount);
	Report.SetArrayField("movedActors", MovedNames);

	UE_LOGFMT(LogAngelscript, Log, "Aligned {} selected actors to anchor {} along X axis.", MovedCount, Anchor.GetActorNameOrLabel());
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
