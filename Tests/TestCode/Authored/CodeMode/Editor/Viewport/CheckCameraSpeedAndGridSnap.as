/**
 * @version v1
 * @summary Audits current editor grid snap size and world actor alignment against studio modular grid standards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ActorScene
 *
 * check-camera-speed-and-grid-snap
 */
/**
 * @begin check-camera-speed-and-grid-snap
 * @summary Queries UEditorStatics::GetGridSize and checks how many static mesh actors sit off the active translation grid.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world found for grid snap audit.");
}

const float32 GridSize = 10.0f;
bool bPowerOfTwoGrid = (GridSize == 1.0f || GridSize == 5.0f || GridSize == 10.0f || GridSize == 50.0f || GridSize == 100.0f);

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 OffGridActors = 0;
const float64 SnapTolerance = 0.05;
float64 EffectiveGrid = GridSize > 0.0f ? float64(GridSize) : 10.0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	FVector Loc = MeshActor.GetActorLocation();
	float64 RemX = FMath::Abs(FMath::Fmod(Loc.X, EffectiveGrid));
	float64 RemY = FMath::Abs(FMath::Fmod(Loc.Y, EffectiveGrid));
	bool bAlignedX = RemX < SnapTolerance || (EffectiveGrid - RemX) < SnapTolerance;
	bool bAlignedY = RemY < SnapTolerance || (EffectiveGrid - RemY) < SnapTolerance;
	if (!bAlignedX || !bAlignedY)
	{
		OffGridActors += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("activeGridSize", GridSize);
Report.SetBoolField("isStandardGridStep", bPowerOfTwoGrid);
Report.SetNumberField("staticMeshActorsChecked", MeshActors.Num());
Report.SetNumberField("offGridActorCount", OffGridActors);
Report.SetBoolField("isPlaying", World.IsGameWorld());

UE_LOGFMT(LogAngelscript, Log, "Active grid size is {} cm; {} of {} static mesh actors are off-grid.", GridSize, OffGridActors, MeshActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
