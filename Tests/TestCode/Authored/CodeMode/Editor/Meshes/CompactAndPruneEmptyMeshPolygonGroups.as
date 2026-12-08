/**
 * @version v1
 * @summary Inspects FMeshDescription polygon groups for empty zero-triangle material sections and compacts them to eliminate dead draw calls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * compact-and-prune-empty-mesh-polygon-groups
 */
/**
 * @begin compact-and-prune-empty-mesh-polygon-groups
 * @summary Iterates FMeshDescription::PolygonGroups() on LOD0, deletes polygon groups containing zero polygons, and commits the compacted description.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray CompactedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshDescription MeshDesc = StaticMesh.GetMeshDescription(0);
	if (!MeshDesc.IsValid())
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FPolygonGroupID> EmptyGroups;

	for (FPolygonGroupID GroupId : MeshDesc.PolygonGroups().GetElementIDs())
	{
		if (MeshDesc.GetNumPolygonGroupPolygons(GroupId) == 0)
		{
			EmptyGroups.Add(GroupId);
		}
	}

	if (EmptyGroups.Num() == 0)
	{
		continue;
	}

	StaticMesh.Modify();
	for (int32 GroupIdx = 0; GroupIdx < EmptyGroups.Num(); ++GroupIdx)
	{
		MeshDesc.DeletePolygonGroup(EmptyGroups[GroupIdx]);
	}

	MeshDesc.Compact();
	StaticMesh.CommitMeshDescription(0);
	StaticMesh.Build(false);

	FJsonObject Item;
	Item.SetStringField("asset", StaticMesh.GetPathName());
	Item.SetNumberField("prunedEmptyGroups", EmptyGroups.Num());
	Item.SetNumberField("remainingGroups", MeshDesc.PolygonGroups().Num());
	CompactedMeshes.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("compactedCount", CompactedMeshes.Num());
Report.SetArrayField("compactedMeshes", CompactedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Pruned empty polygon groups and compacted {} of {} static meshes.", CompactedMeshes.Num(), AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
