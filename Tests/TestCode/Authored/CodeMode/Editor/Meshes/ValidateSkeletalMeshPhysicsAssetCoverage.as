/**
 * @version v1
 * @summary Verifies that character USkeletalMesh assets bind valid UPhysicsAssets with non-empty SkeletalBodySetups and bounded ragdoll body counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-skeletal-mesh-physics-asset-coverage
 */
/**
 * @begin validate-skeletal-mesh-physics-asset-coverage
 * @summary Inspects USkeletalMesh::GetPhysicsAsset() and UPhysicsAsset::SkeletalBodySetups to catch missing physics assets, empty setups, or excessive ragdoll bodies.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxRagdollBodies = 28;
FJsonArray Issues;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Assets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	UPhysicsAsset PhysAsset = SkelMesh.GetPhysicsAsset();
	if (PhysAsset == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("asset", SkelMesh.GetPathName());
		Item.SetStringField("issue", "MissingPhysicsAsset");
		Issues.AddObject(Item);
		continue;
	}

	int32 BodyCount = PhysAsset.SkeletalBodySetups.Num();
	int32 ConstraintCount = PhysAsset.ConstraintSetup.Num();
	int32 InvalidBoneLinks = 0;

	const FReferenceSkeleton& RefSkel = SkelMesh.GetRefSkeleton();
	for (int32 BodyIdx = 0; BodyIdx < BodyCount; ++BodyIdx)
	{
		USkeletalBodySetup Body = PhysAsset.SkeletalBodySetups[BodyIdx];
		if (Body != nullptr && RefSkel.FindBoneIndex(Body.BoneName) == INDEX_NONE)
		{
			InvalidBoneLinks += 1;
		}
	}

	if (BodyCount == 0 || BodyCount > MaxRagdollBodies || InvalidBoneLinks > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", SkelMesh.GetPathName());
		Item.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Item.SetNumberField("bodyCount", BodyCount);
		Item.SetNumberField("constraintCount", ConstraintCount);
		Item.SetNumberField("invalidBoneLinks", InvalidBoneLinks);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSkeletalMeshes", AuditedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited physics asset coverage across {} skeletal meshes; found {} missing, bloated, or stale-bone physics setups.", AuditedCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
