/**
 * @version v1
 * @summary Audits Chaos GeometryCollection cluster hierarchies for excessive nesting depth, orphan child nodes, and invalid parent indices.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * validate-geom-collection-cluster-tree
 */
/**
 * @begin validate-geom-collection-cluster-tree
 * @summary Walks UGeometryCollectionComponent dynamic cluster trees to flag deep hierarchies, broken parent links, and unreferenced leaf shards.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection cluster hierarchy audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 IntegrityViolations = 0;
int32 MaxAllowedDepth = 5;
FJsonArray ViolationList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 CompIdx = 0; CompIdx < GeoComps.Num(); ++CompIdx)
	{
		UGeometryCollectionComponent Geo = GeoComps[CompIdx];
		if (Geo == nullptr)
		{
			continue;
		}

		AuditedCount++;
		FChaosClusterHierarchyReport Hierarchy = ChaosDestructionDebug::InspectClusterHierarchy(Geo);
		bool bTooDeep = Hierarchy.MaxHierarchyDepth > MaxAllowedDepth;
		bool bHasOrphans = Hierarchy.OrphanNodeCount > 0;
		bool bHasInvalidParent = Hierarchy.InvalidParentLinkCount > 0;

		if (bTooDeep || bHasOrphans || bHasInvalidParent)
		{
			IntegrityViolations++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("totalNodes", Hierarchy.TotalNodeCount);
			Item.SetNumberField("maxDepth", Hierarchy.MaxHierarchyDepth);
			Item.SetNumberField("orphanNodes", Hierarchy.OrphanNodeCount);
			Item.SetNumberField("invalidParentLinks", Hierarchy.InvalidParentLinkCount);
			ViolationList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedCollections", AuditedCount);
Report.SetNumberField("integrityViolations", IntegrityViolations);
Report.SetArrayField("violations", ViolationList);

if (IntegrityViolations > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} GeometryCollection cluster hierarchy integrity issues across {} components.", IntegrityViolations, AuditedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Cluster hierarchy integrity verified cleanly across {} GeometryCollection components.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
