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
CoreRagdollBones.Add(FName("pelvis"));
CoreRagdollBones.Add(FName("spine_01"));
CoreRagdollBones.Add(FName("head"));
CoreRagdollBones.Add(FName("thigh_l"));
CoreRagdollBones.Add(FName("thigh_r"));
CoreRagdollBones.Add(FName("calf_l"));
CoreRagdollBones.Add(FName("calf_r"));
CoreRagdollBones.Add(FName("upperarm_l"));
CoreRagdollBones.Add(FName("upperarm_r"));

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters/Humanoid"), Assets, true);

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
			MissingCoreBones.AddString(FString::Format("{}", BoneName));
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
			EmptyBodies.AddString(FString::Format("{}", Body.BoneName));
		}
	}

	if (MissingCoreBones.Num() > 0 || EmptyBodies.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Entry.SetArrayField("missingCoreRagdollBones", MissingCoreBones);
		Entry.SetArrayField("emptyCollisionBodies", EmptyBodies);
		NonCompliant.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Humanoid PhysicsAsset {} missing {} core bones and has {} empty bodies.", PhysAsset.GetName(), MissingCoreBones.Num(), EmptyBodies.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedHumanoidPhysicsAssets", ScannedAssets);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetArrayField("nonCompliant", NonCompliant);

UE_LOGFMT(LogAngelscript, Log, "Audited core ragdoll coverage across {} humanoid PhysicsAssets; {} require fixes.", ScannedAssets, NonCompliant.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
