/**
 * @version v1
 * @summary Audits static meshes for excessive or null material slots across environment assets and reports draw-call reduction opportunities.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * remove-unused-static-mesh-material-slots
 */
/**
 * @begin remove-unused-static-mesh-material-slots
 * @summary Inspects UStaticMesh material slots for null entries or slot counts exceeding the 4-material draw-call budget.
 * @topic CodeMode
 */
const int32 MaxRecommendedSlots = 4;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray FlaggedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	MeshActor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		UStaticMeshComponent Comp = Comps[CIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedCount += 1;
		int32 SlotCount = Comp.GetNumMaterials();
		int32 NullSlotCount = 0;
		for (int32 SlotIdx = 0; SlotIdx < SlotCount; ++SlotIdx)
		{
			if (Comp.GetMaterial(SlotIdx) == nullptr)
			{
				NullSlotCount += 1;
			}
		}

		if (SlotCount > MaxRecommendedSlots || NullSlotCount > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", MeshActor.GetActorNameOrLabel());
			Entry.SetNumberField("slotCount", SlotCount);
			Entry.SetNumberField("nullSlotCount", NullSlotCount);
			FlaggedMeshes.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("flaggedCount", FlaggedMeshes.Num());
Report.SetArrayField("flaggedMeshes", FlaggedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} static mesh components for excessive or null material slots ({} flagged).", AuditedCount, FlaggedMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
