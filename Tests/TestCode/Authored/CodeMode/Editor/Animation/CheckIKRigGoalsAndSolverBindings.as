/**
 * @version v1
 * @summary Audits IK Rig effector goals and solver bindings to detect orphaned goals or goals targeting nonexistent bones.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-ik-rig-goals-and-solver-bindings
 */
/**
 * @begin check-ik-rig-goals-and-solver-bindings
 * @summary Uses UIKRigController to verify that every UIKRigEffectorGoal is connected to at least one enabled solver and targets a valid skeleton bone.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedRigs = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UIKRigDefinition IKRig = Cast<UIKRigDefinition>(Assets[Index].GetAsset());
	if (IKRig == nullptr)
	{
		continue;
	}

	UIKRigController Controller = UIKRigController::GetController(IKRig);
	if (Controller == nullptr)
	{
		continue;
	}

	ScannedRigs += 1;
	int32 SolverCount = Controller.GetNumSolvers();
	TArray<UIKRigEffectorGoal> Goals = Controller.GetAllGoals();
	FJsonArray OrphanGoals;
	FJsonArray InvalidBoneGoals;

	for (int32 GIdx = 0; GIdx < Goals.Num(); ++GIdx)
	{
		UIKRigEffectorGoal Goal = Goals[GIdx];
		if (Goal == nullptr)
		{
			continue;
		}

		FName BoneName = Controller.GetBoneForGoal(Goal.GoalName);
		if (BoneName == NAME_None)
		{
			InvalidBoneGoals.AddString(FString::Format("{}", Goal.GoalName));
		}

		bool bConnectedToAnySolver = false;
		for (int32 SIdx = 0; SIdx < SolverCount; ++SIdx)
		{
			if (Controller.IsGoalConnectedToSolver(Goal.GoalName, SIdx))
			{
				bConnectedToAnySolver = true;
				break;
			}
		}

		if (!bConnectedToAnySolver)
		{
			OrphanGoals.AddString(FString::Format("{}", Goal.GoalName));
		}
	}

	if (OrphanGoals.Num() > 0 || InvalidBoneGoals.Num() > 0 || (Goals.Num() > 0 && SolverCount == 0))
	{
		FJsonObject Entry;
		Entry.SetStringField("ikRig", IKRig.GetPathName());
		Entry.SetNumberField("solverCount", SolverCount);
		Entry.SetNumberField("goalCount", Goals.Num());
		Entry.SetArrayField("orphanGoals", OrphanGoals);
		Entry.SetArrayField("invalidBoneGoals", InvalidBoneGoals);
		Findings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedIKRigs", ScannedRigs);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited IK Rig goals and solver bindings across {} rigs; found {} assets with issues.", ScannedRigs, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
