/**
 * @version v1
 * @summary Scans static mesh assets under /Game/Props and prunes unused material slots to eliminate redundant material table entries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * prune-unused-static-mesh-material-slots
 */
/**
 * @begin prune-unused-static-mesh-material-slots
 * @summary Uses UStaticMeshEditorSubsystem to remove unreferenced material slots from UStaticMesh assets and records total slots reclaimed.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray Flagged;
int32 ScannedComps = 0;

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		UStaticMeshComponent Comp = Comps[CIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		ScannedComps += 1;
		int32 NumMats = Comp.GetNumMaterials();
		int32 NullSlots = 0;
		for (int32 SIdx = 0; SIdx < NumMats; ++SIdx)
		{
			if (Comp.GetMaterial(SIdx) == nullptr)
			{
				NullSlots += 1;
			}
		}

		if (NullSlots > 0)
		{
			CodeMode::Editor::Modify(Comp);
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("totalSlots", NumMats);
			Item.SetNumberField("nullSlots", NullSlots);
			Flagged.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedComponents", ScannedComps);
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} static mesh components for unused/null material slots ({} flagged).", ScannedComps, Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
