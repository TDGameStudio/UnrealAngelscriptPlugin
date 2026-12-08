/**
 * @version v1
 * @summary Cross-checks PhysicsAsset body bone bindings against the preview SkeletalMesh and flags invalid mass scale overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-physics-asset-bone-binding-and-mass-scale
 */
/**
 * @begin check-physics-asset-bone-binding-and-mass-scale
 * @summary Verifies every USkeletalBodySetup::BoneName exists in the preview USkeletalMesh FReferenceSkeleton and checks mass scale bounds.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedAssets = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPhysicsAsset PhysAsset = Cast<UPhysicsAsset>(Assets[Index].GetAsset());
	if (PhysAsset == nullptr)
	{
		continue;
	}

	USkeletalMesh PreviewMesh = PhysAsset.GetPreviewMesh();
	if (PreviewMesh == nullptr)
	{
		continue;
	}

	ScannedAssets += 1;
	FReferenceSkeleton RefSkel = PreviewMesh.GetRefSkeleton();
	TArray<USkeletalBodySetup> Bodies = PhysAsset.SkeletalBodySetups;

	FJsonArray OrphanBodies;
	FJsonArray BadMassBodies;

	for (int32 BIdx = 0; BIdx < Bodies.Num(); ++BIdx)
	{
		USkeletalBodySetup Body = Bodies[BIdx];
		if (Body == nullptr)
		{
			continue;
		}

		if (RefSkel.FindBoneIndex(Body.BoneName) == INDEX_NONE)
		{
			OrphanBodies.AddString(FString::Format("{}", Body.BoneName));
		}

		float32 MassScale = Body.DefaultInstance.MassScale;
		if (MassScale <= 0.01 || MassScale > 25.0)
		{
			BadMassBodies.AddString(FString::Format("{}:{}", Body.BoneName, MassScale));
		}
	}

	if (OrphanBodies.Num() > 0 || BadMassBodies.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Entry.SetStringField("previewMesh", PreviewMesh.GetPathName());
		Entry.SetArrayField("orphanBoneBodies", OrphanBodies);
		Entry.SetArrayField("invalidMassScaleBodies", BadMassBodies);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPhysicsAssets", ScannedAssets);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Verified bone bindings and mass scales across {} PhysicsAssets; flagged {} assets.", ScannedAssets, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
