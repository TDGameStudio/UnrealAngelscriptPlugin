/**
 * @version v1
 * @summary Audits humanoid PhysicsAssets for missing core anatomical ragdoll bodies and empty or zero-primitive simulated setups.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-physics-asset-zero-scale-no-ragdoll-cover
 */
/**
 * @begin check-physics-asset-zero-scale-no-ragdoll-cover
 * @summary Verifies core pelvis, spine, head, thigh, calf, and arm bodies exist on humanoid UPhysicsAsset rigs and contain at least one collision shape.
 * @topic CodeMode
 */
TArray<FName> CoreRagdollBones;
CoreRagdollBones.Add(n"pelvis");
CoreRagdollBones.Add(n"spine_01");
CoreRagdollBones.Add(n"head");
CoreRagdollBones.Add(n"thigh_l");
CoreRagdollBones.Add(n"thigh_r");
CoreRagdollBones.Add(n"calf_l");
CoreRagdollBones.Add(n"calf_r");
CoreRagdollBones.Add(n"upperarm_l");
CoreRagdollBones.Add(n"upperarm_r");

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Characters/Humanoid", Assets, true);

int32 ScannedAssets = 0;
FJsonArray NonCompliant;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPhysicsAsset PhysAsset = Cast<UPhysicsAsset>(Assets[Index].GetAsset());
	if (PhysAsset == nullptr)
	{
		continue;
	}

	ScannedAssets += 1;
	FJsonArray MissingCoreBones;
	FJsonArray EmptyBodies;

	for (int32 ReqIdx = 0; ReqIdx < CoreRagdollBones.Num(); ++ReqIdx)
	{
		FName BoneName = CoreRagdollBones[ReqIdx];
		int32 BodyIdx = PhysAsset.FindBodyIndex(BoneName);
		if (BodyIdx == INDEX_NONE)
		{
			MissingCoreBones.AddString(f"{BoneName}");
		}
	}

	TArray<USkeletalBodySetup> Bodies = PhysAsset.SkeletalBodySetups;
	for (int32 BIdx = 0; BIdx < Bodies.Num(); ++BIdx)
	{
		USkeletalBodySetup Body = Bodies[BIdx];
		if (Body == nullptr)
		{
			continue;
		}

		int32 ShapeCount = Body.AggGeom.GetElementCount();
		if (ShapeCount == 0)
		{
			EmptyBodies.AddString(f"{Body.BoneName}");
		}
	}

	if (MissingCoreBones.Num() > 0 || EmptyBodies.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Entry.SetArrayField("missingCoreRagdollBones", MissingCoreBones);
		Entry.SetArrayField("emptyCollisionBodies", EmptyBodies);
		NonCompliant.AddObject(Entry);
		Warning(f"Humanoid PhysicsAsset {PhysAsset.GetName()} missing {MissingCoreBones.Num()} core bones and has {EmptyBodies.Num()} empty bodies.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedHumanoidPhysicsAssets", ScannedAssets);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetArrayField("nonCompliant", NonCompliant);

Log(f"Audited core ragdoll coverage across {ScannedAssets} humanoid PhysicsAssets; {NonCompliant.Num()} require fixes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
