/**
 * @version v1
 * @summary Traverses AnimBlueprint state machines to detect unreachable orphan states and dead-end states with no exit transitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:BPGraph
 *
 * check-anim-state-machine-unlinked-states
 */
/**
 * @begin check-anim-state-machine-unlinked-states
 * @summary Inspects UAnimationStateMachineGraph state nodes and transition edges using flat traversal arrays to catch unreachable or trapped states.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedMachines = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimBlueprint AnimBp = Cast<UAnimBlueprint>(Assets[Index].GetAsset());
	if (AnimBp == nullptr)
	{
		continue;
	}

	TArray<UAnimationStateMachineGraph> StateMachines;
	AnimAudit::GetStateMachineGraphs(AnimBp, StateMachines);

	for (int32 SmIdx = 0; SmIdx < StateMachines.Num(); ++SmIdx)
	{
		UAnimationStateMachineGraph SmGraph = StateMachines[SmIdx];
		if (SmGraph == nullptr)
		{
			continue;
		}

		ScannedMachines += 1;
		TArray<UAnimStateNodeBase> StateNodes;
		AnimAudit::GetStateMachineStates(SmGraph, StateNodes);

		FJsonArray UnreachableStates;
		FJsonArray DeadEndStates;

		for (int32 SIdx = 0; SIdx < StateNodes.Num(); ++SIdx)
		{
			UAnimStateNodeBase State = StateNodes[SIdx];
			if (State == nullptr)
			{
				continue;
			}

			int32 IncomingCount = AnimAudit::GetStateIncomingTransitionCount(State);
			int32 OutgoingCount = AnimAudit::GetStateOutgoingTransitionCount(State);
			bool bIsEntryTarget = AnimAudit::IsStateMachineEntryTarget(SmGraph, State);

			if (!bIsEntryTarget && IncomingCount == 0)
			{
				UnreachableStates.AddString(State.GetStateName());
			}
			if (OutgoingCount == 0 && !State.GetStateName().ToLower().Contains("death"))
			{
				DeadEndStates.AddString(State.GetStateName());
			}
		}

		if (UnreachableStates.Num() > 0 || DeadEndStates.Num() > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("animBlueprint", AnimBp.GetPathName());
			Entry.SetStringField("stateMachine", SmGraph.GetName());
			Entry.SetNumberField("stateCount", StateNodes.Num());
			Entry.SetArrayField("unreachableStates", UnreachableStates);
			Entry.SetArrayField("deadEndStates", DeadEndStates);
			Findings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateMachines", ScannedMachines);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} animation state machines; found {} graphs with unreachable or dead-end states.", ScannedMachines, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
