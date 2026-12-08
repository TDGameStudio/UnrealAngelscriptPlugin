/**
 * @version v1
 * @summary Audits PhysicsAsset collision disable tables to ensure constrained adjacent rigid bodies disable self-collision.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-physics-asset-collision-disable-table
 */
/**
 * @begin check-physics-asset-collision-disable-table
 * @summary Cross-checks every UPhysicsConstraintTemplate body pair against UPhysicsAsset::IsCollisionEnabled to catch ragdoll self-collision explosions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedAssets = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPhysicsAsset PhysAsset = Cast<UPhysicsAsset>(Assets[Index].GetAsset());
	if (PhysAsset == nullptr)
	{
		continue;
	}

	ScannedAssets += 1;
	TArray<UPhysicsConstraintTemplate> Constraints = PhysAsset.ConstraintSetup;
	FJsonArray CollidingPairs;

	for (int32 CIdx = 0; CIdx < Constraints.Num(); ++CIdx)
	{
		UPhysicsConstraintTemplate Template = Constraints[CIdx];
		if (Template == nullptr)
		{
			continue;
		}

		FName Bone1 = Template.DefaultInstance.ConstraintBone1;
		FName Bone2 = Template.DefaultInstance.ConstraintBone2;
		int32 BodyIdx1 = PhysAsset.FindBodyIndex(Bone1);
		int32 BodyIdx2 = PhysAsset.FindBodyIndex(Bone2);

		if (BodyIdx1 != INDEX_NONE && BodyIdx2 != INDEX_NONE && PhysAsset.IsCollisionEnabled(BodyIdx1, BodyIdx2))
		{
			CollidingPairs.AddString(FString::Format("{}<->{}", Bone1, Bone2));
		}
	}

	if (CollidingPairs.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Entry.SetNumberField("collidingAdjacentPairCount", CollidingPairs.Num());
		Entry.SetArrayField("collidingPairs", CollidingPairs);
		Findings.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "PhysicsAsset {} has {} constrained body pairs with self-collision enabled.", PhysAsset.GetName(), CollidingPairs.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPhysicsAssets", ScannedAssets);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited collision disable tables across {} PhysicsAssets; found {} assets with colliding adjacent bodies.", ScannedAssets, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
