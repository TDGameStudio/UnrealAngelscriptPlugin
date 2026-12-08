/**
 * @version v1
 * @summary Aligns the active perspective editor viewport camera to the primary PlayerStart eye-height sightline and measures forward visibility clearance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * align-viewport-camera-to-player-start
 */
/**
 * @begin align-viewport-camera-to-player-start
 * @summary Moves the active perspective viewport to APlayerStart eye height and traces forward to verify initial spawn sightline clearance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for PlayerStart sightline alignment.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

TArray<APlayerStart> PlayerStarts;
GetAllActorsOfClass(PlayerStarts);
if (PlayerStarts.Num() == 0)
{
	Throw("Level contains no APlayerStart actors.");
}

APlayerStart PrimaryStart = PlayerStarts[0];
const float64 EyeHeightOffsetCm = 64.0;
FVector EyeLocation = PrimaryStart.GetActorLocation() + FVector(0.0, 0.0, EyeHeightOffsetCm);
FRotator SpawnRotation = PrimaryStart.GetActorRotation();

ActiveViewport.SetViewLocation(EyeLocation);
ActiveViewport.SetViewRotation(SpawnRotation);
ActiveViewport.Invalidate();

FVector ForwardDir = SpawnRotation.Vector();
FVector TraceEnd = EyeLocation + ForwardDir * 10000.0;
FHitResult Hit;
FCollisionQueryParams QueryParams;
QueryParams.AddIgnoredActor(PrimaryStart);

bool bHit = World.LineTraceSingleByChannel(Hit, EyeLocation, TraceEnd, ECollisionChannel::ECC_Visibility, QueryParams);
float64 SightlineClearanceCm = bHit ? Hit.Distance : 10000.0;
FString BlockingActorName = (bHit && Hit.GetActor() != nullptr) ? Hit.GetActor().GetActorNameOrLabel() : "None";

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("playerStart", PrimaryStart.GetActorNameOrLabel());
Report.SetNumberField("sightlineClearanceCm", SightlineClearanceCm);
Report.SetStringField("firstBlockingActor", BlockingActorName);
Report.SetBoolField("obstructedClose", bHit && SightlineClearanceCm < 200.0);

if (bHit && SightlineClearanceCm < 200.0)
{
	UE_LOGFMT(LogAngelscript, Warning, "PlayerStart {} has an immediate sightline obstruction at {} cm ({}).", PrimaryStart.GetActorNameOrLabel(), SightlineClearanceCm, BlockingActorName);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Aligned viewport to {} with {} cm forward clearance.", PrimaryStart.GetActorNameOrLabel(), SightlineClearanceCm);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
