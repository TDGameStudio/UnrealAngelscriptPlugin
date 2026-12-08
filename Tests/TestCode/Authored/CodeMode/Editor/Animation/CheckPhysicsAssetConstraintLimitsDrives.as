/**
 * @version v1
 * @summary Audits PhysicsAsset constraint setups for unlocked linear axes, unrestricted angular swings, and disabled projection.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-physics-asset-constraint-limits-drives
 */
/**
 * @begin check-physics-asset-constraint-limits-drives
 * @summary Inspects UPhysicsAsset ConstraintSetup FConstraintInstance linear and angular motion limits to prevent unstable or stretching ragdoll joints.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedAssets = 0;
int32 AuditedConstraints = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPhysicsAsset PhysAsset = Cast<UPhysicsAsset>(Assets[Index].GetAsset());
	if (PhysAsset == nullptr)
	{
		continue;
	}

	ScannedAssets += 1;
	TArray<UPhysicsConstraintTemplate> Constraints = PhysAsset.ConstraintSetup;
	FJsonArray UnstableJoints;

	for (int32 CIdx = 0; CIdx < Constraints.Num(); ++CIdx)
	{
		UPhysicsConstraintTemplate Template = Constraints[CIdx];
		if (Template == nullptr)
		{
			continue;
		}

		AuditedConstraints += 1;
		FConstraintInstance Inst = Template.DefaultInstance;
		bool bLinearUnlocked = (Inst.GetLinearXMotion() != ELinearConstraintMotion::LCM_Locked)
			|| (Inst.GetLinearYMotion() != ELinearConstraintMotion::LCM_Locked)
			|| (Inst.GetLinearZMotion() != ELinearConstraintMotion::LCM_Locked);

		bool bAllAngularFree = (Inst.GetAngularSwing1Motion() == EAngularConstraintMotion::ACM_Free)
			&& (Inst.GetAngularSwing2Motion() == EAngularConstraintMotion::ACM_Free)
			&& (Inst.GetAngularTwistMotion() == EAngularConstraintMotion::ACM_Free);

		bool bProjectionOff = !Inst.ProfileInstance.bEnableProjection;

		if (bLinearUnlocked || bAllAngularFree || bProjectionOff)
		{
			FJsonObject Joint;
			Joint.SetStringField("jointName", FString::Format("{}", Inst.JointName));
			Joint.SetBoolField("linearUnlocked", bLinearUnlocked);
			Joint.SetBoolField("allAngularFree", bAllAngularFree);
			Joint.SetBoolField("projectionDisabled", bProjectionOff);
			UnstableJoints.AddObject(Joint);
		}
	}

	if (UnstableJoints.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Entry.SetNumberField("constraintCount", Constraints.Num());
		Entry.SetArrayField("unstableJoints", UnstableJoints);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPhysicsAssets", ScannedAssets);
Report.SetNumberField("auditedConstraints", AuditedConstraints);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ragdoll constraints across {} PhysicsAssets; {} assets have unstable joints.", AuditedConstraints, ScannedAssets, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
