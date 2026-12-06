/**
 * @version v1
 * @summary Scans static mesh assets under /Game/Props and prunes unused material slots to eliminate redundant material table entries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * prune-unused-static-mesh-material-slots
 */
/**
 * @begin prune-unused-static-mesh-material-slots
 * @summary Uses UStaticMeshEditorSubsystem to remove unreferenced material slots from UStaticMesh assets and records total slots reclaimed.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem StaticMeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (StaticMeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Props", Assets, true);

FJsonArray PrunedMeshes;
int32 AuditedMeshes = 0;
int32 TotalRemovedSlots = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh Mesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}

	AuditedMeshes += 1;
	int32 SlotsBefore = Mesh.GetStaticMaterials().Num();
	int32 RemovedCount = StaticMeshSubsystem.RemoveUnusedMaterialSlots(Mesh);
	if (RemovedCount <= 0)
	{
		continue;
	}

	TotalRemovedSlots += RemovedCount;
	FJsonObject Entry;
	Entry.SetStringField("meshPath", Mesh.GetPathName());
	Entry.SetNumberField("slotsBefore", SlotsBefore);
	Entry.SetNumberField("slotsRemoved", RemovedCount);
	Entry.SetNumberField("slotsAfter", Mesh.GetStaticMaterials().Num());
	PrunedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedMeshes);
Report.SetNumberField("meshesModified", PrunedMeshes.Num());
Report.SetNumberField("totalSlotsRemoved", TotalRemovedSlots);
Report.SetArrayField("prunedMeshes", PrunedMeshes);

Log(f"Pruned {TotalRemovedSlots} unused material slots across {PrunedMeshes.Num()} static meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
