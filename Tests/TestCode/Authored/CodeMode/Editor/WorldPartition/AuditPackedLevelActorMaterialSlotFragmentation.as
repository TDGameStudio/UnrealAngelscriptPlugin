/**
 * @version v1
 * @summary Detects StaticMesh assets split into multiple separate ISM components inside a single APackedLevelActor due to material override fragmentation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-packed-level-actor-material-slot-fragmentation
 */
/**
 * @begin audit-packed-level-actor-material-slot-fragmentation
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
		if (Ism == nullptr || Ism.StaticMesh == nullptr)
		{
			continue;
		}

		FString MeshPath = Ism.StaticMesh.GetPathName();
		int32 PrevCompCount = 0;
		MeshComponentCounts.Find(MeshPath, PrevCompCount);
		MeshComponentCounts.Add(MeshPath, PrevCompCount + 1);

		int32 PrevInstCount = 0;
		MeshInstanceTotals.Find(MeshPath, PrevInstCount);
		MeshInstanceTotals.Add(MeshPath, PrevInstCount + Ism.GetInstanceCount());
	}

	for (auto MeshPath, auto CompCount : MeshComponentCounts)
	{
		if (CompCount > 1)
		{
			int32 TotalInst = 0;
			MeshInstanceTotals.Find(MeshPath, TotalInst);

			FragmentedMeshGroups += 1;
			RedundantIsmComponents += (CompCount - 1);

			FJsonObject Entry;
			Entry.SetStringField("packedActor", Pack.GetActorNameOrLabel());
			Entry.SetStringField("staticMeshPath", MeshPath);
			Entry.SetNumberField("splitIsmComponentCount", CompCount);
			Entry.SetNumberField("combinedInstanceCount", TotalInst);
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
	Warning(f"Detected {FragmentedMeshGroups} static meshes split across {RedundantIsmComponents} extra ISM components inside PackedLevelActors.");
}
else
{
	Log(f"Audited {PackedActors.Num()} PackedLevelActors with zero material-fragmented ISM splits.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
