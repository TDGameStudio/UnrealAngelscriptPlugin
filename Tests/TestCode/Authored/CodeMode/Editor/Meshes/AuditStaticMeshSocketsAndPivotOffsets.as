/**
 * @version v1
 * @summary Audits interactive prop static meshes for off-center pivot offsets and missing required interaction sockets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * audit-static-mesh-sockets-and-pivot-offsets
 */
/**
 * @begin audit-static-mesh-sockets-and-pivot-offsets
 * @summary Checks static meshes under /Game/Gameplay/Interactables for bounds origins far from local zero and missing Attach_Interact sockets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Gameplay/Interactables", Assets, true);

FJsonArray Issues;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FBoxSphereBounds Bounds = StaticMesh.GetBounds();
	float PivotOffsetDist = Bounds.Origin.Size();
	bool bPivotOutOfBounds = PivotOffsetDist > (Bounds.SphereRadius * 1.5 + 25.0);

	UStaticMeshSocket InteractSocket = StaticMesh.FindSocket(n"Attach_Interact");
	bool bMissingSocket = InteractSocket == nullptr;

	if (bPivotOutOfBounds || bMissingSocket)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("pivotOffsetCm", PivotOffsetDist);
		Item.SetNumberField("boundsRadiusCm", Bounds.SphereRadius);
		Item.SetBoolField("pivotOutOfBounds", bPivotOutOfBounds);
		Item.SetBoolField("missingInteractSocket", bMissingSocket);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedInteractables", AuditedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Audited {AuditedCount} interactable static meshes; found {Issues.Num()} pivot offset or missing socket issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
