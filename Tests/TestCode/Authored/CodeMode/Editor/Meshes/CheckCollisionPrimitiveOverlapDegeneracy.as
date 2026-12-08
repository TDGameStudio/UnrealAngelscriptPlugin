/**
 * @version v1
 * @summary Inspects UBodySetup::AggGeom box, sphere, and capsule primitives for degenerate zero dimensions or collision shapes wildly outside render bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-collision-primitive-overlap-degeneracy
 */
/**
 * @begin check-collision-primitive-overlap-degeneracy
 * @summary Validates AggGeom BoxElems, SphereElems, and SphylElems against minimum extent thresholds and the static mesh render bounding sphere.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray Issues;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	UBodySetup BodySetup = StaticMesh.GetBodySetup();
	if (BodySetup == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	const FKAggregateGeom& Agg = BodySetup.AggGeom;
	FBoxSphereBounds RenderBounds = StaticMesh.GetBounds();
	float MaxAllowedCenterOffset = RenderBounds.SphereRadius * 2.0 + 50.0;

	int32 DegeneratePrimitives = 0;
	int32 DetachedPrimitives = 0;

	for (int32 Idx = 0; Idx < Agg.BoxElems.Num(); ++Idx)
	{
		const FKBoxElem& Box = Agg.BoxElems[Idx];
		if (Box.X <= 0.1 || Box.Y <= 0.1 || Box.Z <= 0.1)
		{
			DegeneratePrimitives += 1;
		}
		if ((Box.Center - RenderBounds.Origin).Size() > MaxAllowedCenterOffset)
		{
			DetachedPrimitives += 1;
		}
	}

	for (int32 Idx = 0; Idx < Agg.SphereElems.Num(); ++Idx)
	{
		const FKSphereElem& Sphere = Agg.SphereElems[Idx];
		if (Sphere.Radius <= 0.1)
		{
			DegeneratePrimitives += 1;
		}
		if ((Sphere.Center - RenderBounds.Origin).Size() > MaxAllowedCenterOffset)
		{
			DetachedPrimitives += 1;
		}
	}

	for (int32 Idx = 0; Idx < Agg.SphylElems.Num(); ++Idx)
	{
		const FKSphylElem& Capsule = Agg.SphylElems[Idx];
		if (Capsule.Radius <= 0.1 || Capsule.Length < 0.0)
		{
			DegeneratePrimitives += 1;
		}
		if ((Capsule.Center - RenderBounds.Origin).Size() > MaxAllowedCenterOffset)
		{
			DetachedPrimitives += 1;
		}
	}

	if (DegeneratePrimitives > 0 || DetachedPrimitives > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("degeneratePrimitives", DegeneratePrimitives);
		Item.SetNumberField("detachedPrimitives", DetachedPrimitives);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited AggGeom simple primitives on {} meshes; found {} with degenerate or detached shapes.", AuditedCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
