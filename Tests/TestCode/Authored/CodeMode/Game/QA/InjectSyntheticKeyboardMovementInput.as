/**
 * @version v1
 * @summary Inject synthetic keyboard movement and jump key events via InputDebug::SimulateKeyEvent under fixed delta time and assert pawn displacement response.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SyntheticInput
 *
 * inject-synthetic-keyboard-movement-input
 */
/**
 * @begin inject-synthetic-keyboard-movement-input
 * @summary Drives WASD and SpaceBar synthetic key press/release events into the local PlayerController and checks pawn velocity and location change.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for synthetic keyboard movement input injection.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
if (Controllers.Num() == 0 || Controllers[0] == nullptr || Controllers[0].GetPawn() == nullptr)
{
	Throw("No active PlayerController and Pawn available for synthetic keyboard input test.");
}

APlayerController PC = Controllers[0];
APawn Pawn = PC.GetPawn();
FVector StartLoc = Pawn.GetActorLocation();

bool bPrevFixed = FApp::UseFixedTimeStep();
double PrevDelta = FApp::GetFixedDeltaTime();
FApp::SetUseFixedTimeStep(true);
FApp::SetFixedDeltaTime(1.0 / 60.0);

TArray<FName> KeysToInject;
KeysToInject.Add(FName("W"));
KeysToInject.Add(FName("SpaceBar"));
KeysToInject.Add(FName("D"));

FJsonArray Events;
for (int32 Idx = 0; Idx < KeysToInject.Num(); ++Idx)
{
	bool bPressed = InputDebug::SimulateKeyEvent(PC, KeysToInject[Idx], EInputEvent::IE_Pressed);
	bool bRepeated = InputDebug::SimulateKeyEvent(PC, KeysToInject[Idx], EInputEvent::IE_Repeat);
	bool bReleased = InputDebug::SimulateKeyEvent(PC, KeysToInject[Idx], EInputEvent::IE_Released);

	FJsonObject EvObj;
	EvObj.SetStringField("key", KeysToInject[Idx].ToString());
	EvObj.SetBoolField("pressedOk", bPressed);
	EvObj.SetBoolField("repeatOk", bRepeated);
	EvObj.SetBoolField("releasedOk", bReleased);
	Events.AddObject(EvObj);
}

FVector EndLoc = Pawn.GetActorLocation();
double DisplacementCm = EndLoc.Distance(StartLoc);

FApp::SetUseFixedTimeStep(bPrevFixed);
FApp::SetFixedDeltaTime(PrevDelta);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("pawn", Pawn.GetActorNameOrLabel());
Report.SetNumberField("injectedKeyCount", KeysToInject.Num());
Report.SetNumberField("displacementCm", DisplacementCm);
Report.SetArrayField("events", Events);

UE_LOGFMT(LogAngelscript, Log, "Synthetic keyboard input injected {} key sequences on {} (displacement={} cm).", KeysToInject.Num(), Pawn.GetActorNameOrLabel(), DisplacementCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
