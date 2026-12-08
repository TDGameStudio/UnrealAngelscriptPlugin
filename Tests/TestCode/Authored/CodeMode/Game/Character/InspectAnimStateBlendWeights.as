/**
 * @version v1
 * @summary Inspect live FAnimNode_StateMachine active states and transition blend weights via Clang-bound AnimDebug::GetStateMachineStates.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * inspect-anim-state-blend-weights
 */
/**
 * @begin inspect-anim-state-blend-weights
 * @summary Queries active animation state machines on live characters and flags states stuck mid-transition or with non-normalized blend weights.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for anim state machine blend weight audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray StateSnapshots;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.Mesh == nullptr)
	{
		continue;
	}

	UAnimInstance AnimInst = Char.Mesh.GetAnimInstance();
	if (AnimInst == nullptr)
	{
		continue;
	}

	TArray<FAnimStateMachineStateInfo> Machines;
	AnimDebug::GetStateMachineStates(AnimInst, Machines);

	for (int32 MIdx = 0; MIdx < Machines.Num(); ++MIdx)
	{
		FAnimStateMachineStateInfo Info = Machines[MIdx];
		FJsonObject Snap;
		Snap.SetStringField("actor", Char.GetActorNameOrLabel());
		Snap.SetStringField("machineName", FString::Format("{}", Info.MachineName));
		Snap.SetStringField("currentState", FString::Format("{}", Info.CurrentStateName));
		Snap.SetNumberField("currentStateWeight", Info.CurrentStateWeight);
		Snap.SetNumberField("activeTransitionCount", Info.ActiveTransitionCount);
		Snap.SetNumberField("elapsedTimeInState", Info.ElapsedTime);
		StateSnapshots.AddObject(Snap);

		if (Info.ActiveTransitionCount >= 3)
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("machineName", FString::Format("{}", Info.MachineName));
			Issue.SetNumberField("activeTransitionCount", Info.ActiveTransitionCount);
			Issue.SetStringField("issue", "ExcessiveConcurrentStateTransitions");
			Anomalies.AddObject(Issue);
		}

		if (!FMath::IsFinite(Info.CurrentStateWeight) || Info.CurrentStateWeight < 0.0 || Info.CurrentStateWeight > 1.05)
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("machineName", FString::Format("{}", Info.MachineName));
			Issue.SetStringField("currentState", FString::Format("{}", Info.CurrentStateName));
			Issue.SetStringField("issue", "InvalidStateBlendWeight");
			Anomalies.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("stateMachineCount", StateSnapshots.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("stateMachines", StateSnapshots);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Anim state machine audit inspected {} state machines ({} anomalies).", StateSnapshots.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
