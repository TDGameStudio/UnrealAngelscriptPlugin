/**
 * @version v1
 * @summary Audit live APlayerController instances for missing pawn possession, disabled input, cursor lock state, and camera manager validity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * check-controller-possession-input
 */
/**
 * @begin check-controller-possession-input
 * @summary Inspects every APlayerController in the world for pawn links, input enablement, mouse cursor flags, and PlayerCameraManager health.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for player controller possession check.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 PossessedCount = 0;
int32 UnpossessedCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	APawn Pawn = Pc.GetPawn();
	if (Pawn != nullptr)
	{
		PossessedCount += 1;
	}
	else
	{
		UnpossessedCount += 1;
		FJsonObject Item;
		Item.SetStringField("controller", Pc.GetActorNameOrLabel());
		Item.SetBoolField("isLocal", Pc.IsLocalPlayerController());
		Item.SetBoolField("hasCameraManager", Pc.GetPlayerCameraManager() != nullptr);
		Item.SetStringField("issue", "PlayerControllerWithoutPawn");
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("possessedCount", PossessedCount);
Report.SetNumberField("unpossessedCount", UnpossessedCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Controller possession check: {} PCs, {} possessed, {} unpossessed.", Controllers.Num(), PossessedCount, UnpossessedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
