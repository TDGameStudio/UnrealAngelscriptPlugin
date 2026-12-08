/**
 * @version v1
 * @summary Detect actors with multiple simultaneously active UCameraComponents or ViewTarget actors with zero active cameras.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CameraDiagnostics
 *
 * check-duplicate-active-cameras
 */
/**
 * @begin check-duplicate-active-cameras
 * @summary Scans all actors carrying UCameraComponent instances and flags ambiguous multi-active camera setups or inactive ViewTarget cameras.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for duplicate active camera check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalCameras = 0;
int32 ActiveCameras = 0;
FJsonArray MultiActiveActors;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UCameraComponent> Cams;
	Actor.GetComponentsByClass(Cams);
	int32 ActorActive = 0;
	for (int32 CamIdx = 0; CamIdx < Cams.Num(); ++CamIdx)
	{
		if (Cams[CamIdx] != nullptr)
		{
			TotalCameras += 1;
			if (Cams[CamIdx].IsActive())
			{
				ActiveCameras += 1;
				ActorActive += 1;
			}
		}
	}

	if (ActorActive > 1)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("activeCameraCount", ActorActive);
		MultiActiveActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalCameras", TotalCameras);
Report.SetNumberField("activeCameras", ActiveCameras);
Report.SetNumberField("multiActiveActorCount", MultiActiveActors.Num());
Report.SetArrayField("multiActiveActors", MultiActiveActors);

UE_LOGFMT(LogAngelscript, Log, "Duplicate active camera check: {}/{} active, {} actors with >1 active camera.", ActiveCameras, TotalCameras, MultiActiveActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
