/**
 * @version v1
 * @summary Audits ChaosClothAsset Dataflow collision config nodes for expensive self-collision on secondary garments and unsafe collision thickness values.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataflowCloth
 *
 * check-chaos-cloth-coll-thickness-and-self-coll
 */
/**
 * @begin check-chaos-cloth-coll-thickness-and-self-coll
 * @summary Scans ChaosCloth Dataflow simulation config nodes to flag enabled self-collision and out-of-range collision thickness settings.
 * @topic CodeMode
 */
float32 MaxSafeCollisionThicknessCm = 4.0f;

TArray<FAssetData> ClothAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), ClothAssets, true);

FJsonArray CollisionFindings;
int32 AuditedAssets = 0;

for (int32 Index = 0; Index < ClothAssets.Num(); ++Index)
{
	UChaosClothAsset ClothAsset = Cast<UChaosClothAsset>(ClothAssets[Index].GetAsset());
	if (ClothAsset == nullptr)
	{
		continue;
	}

	AuditedAssets += 1;
	FChaosClothCollisionConfig Config = DataflowAudit::GetClothCollisionConfig(ClothAsset);
	bool bUnsafeThickness = Config.CollisionThicknessCm <= 0.05f || Config.CollisionThicknessCm > MaxSafeCollisionThicknessCm;

	if (Config.bUseSelfCollisions || bUnsafeThickness)
	{
		FJsonObject Entry;
		Entry.SetStringField("clothAssetPath", ClothAsset.GetPathName());
		Entry.SetBoolField("useSelfCollisions", Config.bUseSelfCollisions);
		Entry.SetNumberField("selfCollisionThicknessCm", Config.SelfCollisionThicknessCm);
		Entry.SetNumberField("collisionThicknessCm", Config.CollisionThicknessCm);
		Entry.SetNumberField("physicsAssetBodies", Config.CollisionBodyCount);
		CollisionFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedClothAssets", AuditedAssets);
Report.SetNumberField("flaggedCount", CollisionFindings.Num());
Report.SetArrayField("collisionFindings", CollisionFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ChaosCloth assets for collision settings; flagged {} with self-collision or unsafe thickness.", AuditedAssets, CollisionFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
