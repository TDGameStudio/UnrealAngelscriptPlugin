/**
 * @version v1
 * @summary Validates FBIK solver bone settings on IK Rigs so knee and elbow joints define preferred angles to prevent IK flipping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * validate-ik-rig-bone-settings-and-preferred-angles
 */
/**
 * @begin validate-ik-rig-bone-settings-and-preferred-angles
 * @summary Inspects UIKRigFBIKSolver per-bone settings via UIKRigController to flag knee and elbow bones missing preferred hinge angles.
 * @topic CodeMode
 */
TArray<FName> HingeBones;
HingeBones.Add(n"calf_l");
HingeBones.Add(n"calf_r");
HingeBones.Add(n"lowerarm_l");
HingeBones.Add(n"lowerarm_r");

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Characters", Assets, true);

int32 ScannedRigs = 0;
FJsonArray MissingHinges;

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

	for (int32 SIdx = 0; SIdx < SolverCount; ++SIdx)
	{
		UIKRigFBIKSolver FbikSolver = Cast<UIKRigFBIKSolver>(Controller.GetSolverAtIndex(SIdx));
		if (FbikSolver == nullptr)
		{
			continue;
		}

		FJsonArray UnconstrainedJoints;
		for (int32 BIdx = 0; BIdx < HingeBones.Num(); ++BIdx)
		{
			FName BoneName = HingeBones[BIdx];
			UIKRig_FBIKEffector BoneSettingObj = Cast<UIKRig_FBIKEffector>(Controller.GetBoneSettings(BoneName, SIdx));
			bool bHasPreferredAngles = AnimAudit::HasFBIKPreferredAngles(FbikSolver, BoneName);
			if (BoneSettingObj == nullptr || !bHasPreferredAngles)
			{
				UnconstrainedJoints.AddString(f"{BoneName}");
			}
		}

		if (UnconstrainedJoints.Num() > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("ikRig", IKRig.GetPathName());
			Entry.SetNumberField("solverIndex", SIdx);
			Entry.SetArrayField("unconstrainedHingeJoints", UnconstrainedJoints);
			MissingHinges.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedIKRigs", ScannedRigs);
Report.SetNumberField("missingHingeCount", MissingHinges.Num());
Report.SetArrayField("missingHinges", MissingHinges);

Log(f"Validated FBIK preferred hinge angles across {ScannedRigs} IK Rigs; {MissingHinges.Num()} solvers need hinge setup.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
