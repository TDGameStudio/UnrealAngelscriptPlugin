/**
 * @version v1
 * @summary Identifies non-critical actors outside the active work zone and clears them from editor selection to focus memory and viewport work.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * unload-and-unpin-non-critical-wp-actors
 */
/**
 * @begin unload-and-unpin-non-critical-wp-actors
 * @summary Filters loaded actors outside a keep-loaded safety box and retains only in-zone actors in the active editor selection.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for region cleanup.");
}

FVector SafeCenter = FVector(0.0, 0.0, 0.0);
FVector SafeExtent = FVector(5000.0, 5000.0, 5000.0);

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<AActor> KeptActors;
int32 OutsideCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	bool bInZone = FMath::Abs(Loc.X - SafeCenter.X) <= SafeExtent.X
		&& FMath::Abs(Loc.Y - SafeCenter.Y) <= SafeExtent.Y
		&& FMath::Abs(Loc.Z - SafeCenter.Z) <= SafeExtent.Z;

	if (bInZone)
	{
		KeptActors.Add(Actor);
	}
	else
	{
		OutsideCount += 1;
	}
}

CodeMode::Editor::SetSelectedActors(KeptActors);

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("keptInZoneCount", KeptActors.Num());
Report.SetNumberField("outsideZoneCount", OutsideCount);

UE_LOGFMT(LogAngelscript, Log, "Focused work zone: {} actors inside safety box, {} outside.", KeptActors.Num(), OutsideCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
