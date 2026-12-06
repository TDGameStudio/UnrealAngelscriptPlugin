/**
 * @version v1
 * @summary Summarizes AIController move status distribution and flags controllers moving without a valid focal point or path.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AIController
 *
 * audit-ai-controller-move-status-and-targets
 */
/**
 * @begin audit-ai-controller-move-status-and-targets
 * @summary Categorizes every AAIController by EPathFollowingStatus and identifies inconsistent moving states lacking valid paths.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AIController move status audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 IdleCount = 0;
int32 WaitingCount = 0;
int32 PausedCount = 0;
int32 MovingCount = 0;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	EPathFollowingStatus Status = AI.GetMoveStatus();
	if (Status == EPathFollowingStatus::Idle)
	{
		IdleCount += 1;
	}
	else if (Status == EPathFollowingStatus::Waiting)
	{
		WaitingCount += 1;
	}
	else if (Status == EPathFollowingStatus::Paused)
	{
		PausedCount += 1;
	}
	else if (Status == EPathFollowingStatus::Moving)
	{
		MovingCount += 1;
		UPathFollowingComponent PathComp = AI.GetPathFollowingComponent();
		bool bValidPath = (PathComp != nullptr && PathComp.HasValidPath());
		if (!bValidPath)
		{
			FJsonObject Issue;
			Issue.SetStringField("controller", AI.GetActorNameOrLabel());
			Issue.SetStringField("pawn", AI.GetPawn().GetActorNameOrLabel());
			Issue.SetBoolField("hasValidPath", bValidPath);
			Issue.SetBoolField("hasFocusActor", AI.GetFocusActor() != nullptr);
			Anomalies.AddObject(Issue);
			Warning(f"AIController {AI.GetActorNameOrLabel()} reports Moving without a valid path.");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("idleCount", IdleCount);
Report.SetNumberField("waitingCount", WaitingCount);
Report.SetNumberField("pausedCount", PausedCount);
Report.SetNumberField("movingCount", MovingCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

Log(f"AIController move status: Idle={IdleCount}, Waiting={WaitingCount}, Paused={PausedCount}, Moving={MovingCount}, Anomalies={Anomalies.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
