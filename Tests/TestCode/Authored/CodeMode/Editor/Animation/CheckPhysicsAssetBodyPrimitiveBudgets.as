/**
 * @version v1
 * @summary Audits PhysicsAsset body setup primitive counts and flags expensive convex hulls on ragdoll rigs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-physics-asset-body-primitive-budgets
 */
/**
 * @begin check-physics-asset-body-primitive-budgets
 * @summary Inspects UPhysicsAsset SkeletalBodySetups AggGeom spheres, boxes, capsules, and convex elements against ragdoll simulation budgets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxBodiesBudget = 24;
int32 MaxPrimitivesBudget = 32;
int32 ScannedAssets = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPhysicsAsset PhysAsset = Cast<UPhysicsAsset>(Assets[Index].GetAsset());
	if (PhysAsset == nullptr)
	{
		continue;
	}

	ScannedAssets += 1;
	TArray<USkeletalBodySetup> Bodies = PhysAsset.SkeletalBodySetups;
	int32 TotalSpheres = 0;
	int32 TotalBoxes = 0;
	int32 TotalCapsules = 0;
	int32 TotalConvexes = 0;

	for (int32 BIdx = 0; BIdx < Bodies.Num(); ++BIdx)
	{
		USkeletalBodySetup Body = Bodies[BIdx];
		if (Body == nullptr)
		{
			continue;
		}

		TotalSpheres += Body.AggGeom.SphereElems.Num();
		TotalBoxes += Body.AggGeom.BoxElems.Num();
		TotalCapsules += Body.AggGeom.SphylElems.Num();
		TotalConvexes += Body.AggGeom.ConvexElems.Num();
	}

	int32 TotalPrimitives = TotalSpheres + TotalBoxes + TotalCapsules + TotalConvexes;
	if (Bodies.Num() > MaxBodiesBudget || TotalPrimitives > MaxPrimitivesBudget || TotalConvexes > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("physicsAsset", PhysAsset.GetPathName());
		Entry.SetNumberField("bodyCount", Bodies.Num());
		Entry.SetNumberField("totalPrimitives", TotalPrimitives);
		Entry.SetNumberField("spheres", TotalSpheres);
		Entry.SetNumberField("boxes", TotalBoxes);
		Entry.SetNumberField("capsules", TotalCapsules);
		Entry.SetNumberField("convexHulls", TotalConvexes);
		Violations.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "PhysicsAsset {} exceeds ragdoll budget: bodies={}, prims={}, convex={}.", PhysAsset.GetName(), Bodies.Num(), TotalPrimitives, TotalConvexes);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPhysicsAssets", ScannedAssets);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited body primitive budgets across {} PhysicsAssets; flagged {} assets.", ScannedAssets, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
