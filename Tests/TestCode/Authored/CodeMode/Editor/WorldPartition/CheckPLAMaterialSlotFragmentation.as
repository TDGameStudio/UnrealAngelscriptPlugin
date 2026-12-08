/**
 * @version v1
 * @summary Detects StaticMesh assets split into multiple separate ISM components inside a single APackedLevelActor due to material override fragmentation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-pla-material-slot-fragmentation
 */
/**
 * @begin check-pla-material-slot-fragmentation
 * @summary Counts how many ISM components share the same UStaticMesh inside each APackedLevelActor to expose batch-splitting material overrides.
 * @topic CodeMode
 */
TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

int32 FragmentedMeshGroups = 0;
int32 RedundantIsmComponents = 0;
FJsonArray FragmentedEntries;

for (int32 ActorIdx = 0; ActorIdx < PackedActors.Num(); ++ActorIdx)
{
	APackedLevelActor Pack = PackedActors[ActorIdx];
	if (Pack == nullptr)
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Pack.GetComponentsByClass(IsmComps);

	TMap<FString, int32> MeshComponentCounts;
	TMap<FString, int32> MeshInstanceTotals;

	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr)
		{
			continue;
		}

		FString CompClassKey = FString::Format("{}", Ism.GetClass().GetName());
		int32 PrevCompCount = 0;
		MeshComponentCounts.Find(CompClassKey, PrevCompCount);
		MeshComponentCounts.Add(CompClassKey, PrevCompCount + 1);

		int32 PrevMatCount = 0;
		MeshInstanceTotals.Find(CompClassKey, PrevMatCount);
		MeshInstanceTotals.Add(CompClassKey, PrevMatCount + Ism.GetNumMaterials());
	}

	TArray<FString> MeshKeys;
	MeshComponentCounts.GetKeys(MeshKeys);
	for (int32 KeyIdx = 0; KeyIdx < MeshKeys.Num(); ++KeyIdx)
	{
		FString MeshPath = MeshKeys[KeyIdx];
		int32 CompCount = 0;
		MeshComponentCounts.Find(MeshPath, CompCount);
		if (CompCount > 1)
		{
			int32 TotalInst = 0;
			MeshInstanceTotals.Find(MeshPath, TotalInst);

			FragmentedMeshGroups += 1;
			RedundantIsmComponents += (CompCount - 1);

			FJsonObject Entry;
			Entry.SetStringField("packedActor", Pack.GetActorNameOrLabel());
			Entry.SetStringField("componentGroup", MeshPath);
			Entry.SetNumberField("splitIsmComponentCount", CompCount);
			Entry.SetNumberField("combinedMaterialSlots", TotalInst);
			FragmentedEntries.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("packedActorCount", PackedActors.Num());
Report.SetNumberField("fragmentedMeshGroupCount", FragmentedMeshGroups);
Report.SetNumberField("redundantIsmComponentCount", RedundantIsmComponents);
Report.SetArrayField("fragmentedGroups", FragmentedEntries);

if (FragmentedMeshGroups > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} static meshes split across {} extra ISM components inside PackedLevelActors.", FragmentedMeshGroups, RedundantIsmComponents);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} PackedLevelActors with zero material-fragmented ISM splits.", PackedActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
