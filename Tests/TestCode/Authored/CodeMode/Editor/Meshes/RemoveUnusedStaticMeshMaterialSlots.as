/**
 * @version v1
 * @summary Audits static meshes for excessive or null material slots across environment assets and reports draw-call reduction opportunities.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * remove-unused-static-mesh-material-slots
 */
/**
 * @begin remove-unused-static-mesh-material-slots
 * @summary Inspects UStaticMesh material slots for null entries or slot counts exceeding the 4-material draw-call budget.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment", Assets, true);

FJsonArray FlaggedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int32 SlotCount = MeshSubsystem.GetNumberMaterials(StaticMesh);
	int32 NullSlotCount = 0;
	int32 UniqueMaterialCount = 0;
	TArray<FString> SeenMaterialPaths;

	for (int32 SlotIdx = 0; SlotIdx < SlotCount; ++SlotIdx)
	{
		UMaterialInterface Mat = StaticMesh.GetMaterial(SlotIdx);
		if (Mat == nullptr)
		{
			NullSlotCount += 1;
			continue;
		}

		FString MatPath = Mat.GetPathName();
		if (!SeenMaterialPaths.Contains(MatPath))
		{
			SeenMaterialPaths.Add(MatPath);
			UniqueMaterialCount += 1;
		}
	}

	int32 DuplicateSlots = (SlotCount - NullSlotCount) - UniqueMaterialCount;
	if (NullSlotCount > 0 || DuplicateSlots > 0 || SlotCount > 4)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", StaticMesh.GetPathName());
		Entry.SetNumberField("totalSlots", SlotCount);
		Entry.SetNumberField("nullSlots", NullSlotCount);
		Entry.SetNumberField("duplicateMaterialSlots", DuplicateSlots);
		FlaggedMeshes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("flaggedCount", FlaggedMeshes.Num());
Report.SetArrayField("flaggedMeshes", FlaggedMeshes);

Log(f"Audited {AuditedCount} static meshes; flagged {FlaggedMeshes.Num()} with null, duplicate, or excessive material slots.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
