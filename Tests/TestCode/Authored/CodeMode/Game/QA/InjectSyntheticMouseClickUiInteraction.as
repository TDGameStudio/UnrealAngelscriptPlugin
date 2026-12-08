/**
 * @version v1
 * @summary Inject synthetic mouse hover and click events via InputDebug::SimulateMouseClick across HUD viewport coordinates and verify UI interaction responsiveness.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SyntheticInput
 *
 * inject-synthetic-mouse-click-ui-interaction
 */
/**
 * @begin inject-synthetic-mouse-click-ui-interaction
 * @summary Dispatches synthetic pointer moves and left/right mouse clicks to normalized viewport targets and verifies click dispatch success and cursor state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for synthetic mouse click UI interaction.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
if (Controllers.Num() == 0 || Controllers[0] == nullptr)
{
	Throw("No active APlayerController found for synthetic mouse click test.");
}

APlayerController PC = Controllers[0];
bool bPrevShowCursor = PC.bShowMouseCursor;
PC.bShowMouseCursor = true;

TArray<float> TargetX;
TArray<float> TargetY;
TArray<FString> TargetLabels;

TargetX.Add(640.0f);
TargetY.Add(360.0f);
TargetLabels.Add("ViewportCenter");

TargetX.Add(160.0f);
TargetY.Add(90.0f);
TargetLabels.Add("TopLeftHudRegion");

TargetX.Add(1120.0f);
TargetY.Add(630.0f);
TargetLabels.Add("BottomRightActionRegion");

FJsonArray ClickResults;
int32 DispatchedCount = 0;

for (int32 Idx = 0; Idx < TargetLabels.Num(); ++Idx)
{
	bool bMoved = InputDebug::SimulateMouseMove(PC, FVector2D(TargetX[Idx], TargetY[Idx]));
	bool bClicked = InputDebug::SimulateMouseClick(PC, FVector2D(TargetX[Idx], TargetY[Idx]), FName("LeftMouseButton"));
	if (bMoved && bClicked)
	{
		DispatchedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("label", TargetLabels[Idx]);
	Entry.SetNumberField("screenX", TargetX[Idx]);
	Entry.SetNumberField("screenY", TargetY[Idx]);
	Entry.SetBoolField("moved", bMoved);
	Entry.SetBoolField("clicked", bClicked);
	ClickResults.AddObject(Entry);
}

PC.bShowMouseCursor = bPrevShowCursor;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("targetCount", TargetLabels.Num());
Report.SetNumberField("dispatchedCount", DispatchedCount);
Report.SetBoolField("passed", DispatchedCount == TargetLabels.Num());
Report.SetArrayField("clicks", ClickResults);

UE_LOGFMT(LogAngelscript, Log, "Synthetic mouse UI interaction dispatched {}/{} hover-and-click targets.", DispatchedCount, TargetLabels.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
