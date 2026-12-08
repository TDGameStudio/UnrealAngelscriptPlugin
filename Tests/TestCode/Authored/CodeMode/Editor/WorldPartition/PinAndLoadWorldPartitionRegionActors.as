/**
 * @version v1
 * @summary Selects and pins world actors inside a target working volume for focused level editing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * pin-and-load-wp-region-actors
 */
/**
 * @begin pin-and-load-wp-region-actors
 * @summary Queries loaded actors in a landmark working region, selects them in the editor, and records the pinned region in session state.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for region pinning.");
}

FVector RegionCenter = FVector(0.0, 0.0, 0.0);
FVector RegionExtent = FVector(5000.0, 5000.0, 5000.0);

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<AActor> RegionActors;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	if (FMath::Abs(Loc.X - RegionCenter.X) <= RegionExtent.X
		&& FMath::Abs(Loc.Y - RegionCenter.Y) <= RegionExtent.Y
		&& FMath::Abs(Loc.Z - RegionCenter.Z) <= RegionExtent.Z)
	{
		RegionActors.Add(Actor);
	}
}

int32 SelectedCount = CodeMode::Editor::SetSelectedActors(RegionActors);
CodeMode::SessionSet("PinnedRegionActorCount", FString::Format("{}", RegionActors.Num()));

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("regionActorCount", RegionActors.Num());
Report.SetNumberField("selectedActorCount", SelectedCount);

UE_LOGFMT(LogAngelscript, Log, "Pinned and selected {} actors inside working region.", SelectedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
