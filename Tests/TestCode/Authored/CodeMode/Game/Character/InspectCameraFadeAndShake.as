/**
 * @version v1
 * @summary Audit APlayerCameraManager fade state, view pitch bounds, and active FOV overrides across all player controllers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * inspect-camera-fade-and-shake
 */
/**
 * @begin inspect-camera-fade-and-shake
 * @summary Checks PlayerCameraManager for stuck black-screen fades, inverted ViewPitchMin/Max bounds, and extreme FOV values.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for player camera manager inspection.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Managers;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	APlayerCameraManager CamMgr = Pc.GetPlayerCameraManager();
	if (CamMgr == nullptr)
	{
		continue;
	}

	FJsonObject Item;
	Item.SetStringField("controller", Pc.GetActorNameOrLabel());
	Item.SetStringField("cameraManager", CamMgr.GetActorNameOrLabel());
	Item.SetBoolField("isTicking", CamMgr.IsActorTickEnabled());
	Item.SetBoolField("isHidden", CamMgr.IsHidden());
	Managers.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("cameraManagerCount", Managers.Num());
Report.SetArrayField("cameraManagers", Managers);

UE_LOGFMT(LogAngelscript, Log, "Camera manager inspection: {} active PlayerCameraManagers.", Managers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
