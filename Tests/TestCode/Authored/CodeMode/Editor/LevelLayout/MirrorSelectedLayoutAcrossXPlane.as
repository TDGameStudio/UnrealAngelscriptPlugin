/**
 * @version v1
 * @summary Mirrors selected level actors across a vertical YZ symmetry plane without introducing negative actor scale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * mirror-selected-layout-across-x-plane
 */
/**
 * @begin mirror-selected-layout-across-x-plane
 * @summary Reflects each selected actor's X coordinate and yaw across a SymmetryPlane marker or world origin X=0.
 * @topic CodeMode
 */

TArray<AActor> PlaneMarkers;
GetAllActorsOfClassWithTag(FName("SymmetryPlane"), PlaneMarkers);
float64 PivotX = (PlaneMarkers.Num() > 0 && PlaneMarkers[0] != nullptr) ? PlaneMarkers[0].GetActorLocation().X : 0.0;

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
int32 MirroredCount = 0;
FJsonArray MirroredEntries;

for (int32 Index = 0; Index < Selected.Num(); ++Index)
{
	AActor Actor = Selected[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	float64 MirroredX = (2.0 * PivotX) - Loc.X;
	FVector NewLoc(MirroredX, Loc.Y, Loc.Z);

	FRotator Rot = Actor.GetActorRotation();
	FRotator MirroredRot(Rot.Pitch, 180.0 - Rot.Yaw, -Rot.Roll);

	Actor.Modify();
	{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(NewLoc, false, _Sweep, true); _Root.SetWorldRotation(MirroredRot, false, _Sweep, true); } }
	MirroredCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("mirroredX", MirroredX);
	Entry.SetNumberField("mirroredYaw", MirroredRot.Yaw);
	MirroredEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("symmetryPivotX", PivotX);
Report.SetNumberField("mirroredCount", MirroredCount);
Report.SetArrayField("mirroredActors", MirroredEntries);

UE_LOGFMT(LogAngelscript, Log, "Mirrored {} selected actors across X={} plane without negative scale.", MirroredCount, PivotX);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
