/**
 * @version v1
 * @summary Audits static environment mesh actors that unnecessarily enable GenerateOverlapEvents and bloat broadphase queries.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-overlap-events-on-static-environment-meshes
 */
/**
 * @begin audit-overlap-events-on-static-environment-meshes
 * @summary Scans Static mobility AStaticMeshActor instances with active overlap event generation and aggregates offending mesh assets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for static mesh overlap audit.");
}

TArray<AStaticMeshActor> StaticMeshActors;
GetAllActorsOfClass(StaticMeshActors);

int32 StaticMobilityTotal = 0;
int32 UnneededOverlapCount = 0;
TMap<FString, int32> OffendingMeshAssets;
FJsonArray FlaggedActors;

for (int32 Idx = 0; Idx < StaticMeshActors.Num(); ++Idx)
{
	AStaticMeshActor MeshActor = StaticMeshActors[Idx];
	if (MeshActor == nullptr || MeshActor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	UStaticMeshComponent Comp = MeshActor.StaticMeshComponent;
	if (Comp.Mobility != EComponentMobility::Static)
	{
		continue;
	}

	StaticMobilityTotal += 1;
	if (!Comp.GetGenerateOverlapEvents())
	{
		continue;
	}

	UnneededOverlapCount += 1;
	FString MeshName = Comp.StaticMesh != nullptr ? f"{Comp.StaticMesh.GetName()}" : "<None>";
	int32 PrevCount = 0;
	OffendingMeshAssets.Find(MeshName, PrevCount);
	OffendingMeshAssets.Add(MeshName, PrevCount + 1);

	if (FlaggedActors.Num() < 60)
	{
		FJsonObject Item;
		Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
		Item.SetStringField("staticMesh", MeshName);
		Item.SetStringField("collisionProfile", f"{Comp.GetCollisionProfileName()}");
		FlaggedActors.AddObject(Item);
	}
}

FJsonObject MeshHistogram;
for (auto Key, auto Value : OffendingMeshAssets)
{
	MeshHistogram.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("staticMobilityMeshActors", StaticMobilityTotal);
Report.SetNumberField("unneededOverlapEventCount", UnneededOverlapCount);
Report.SetObjectField("offendingMeshHistogram", MeshHistogram);
Report.SetArrayField("flaggedActors", FlaggedActors);

Log(f"Static overlap audit: {UnneededOverlapCount} of {StaticMobilityTotal} static meshes have GenerateOverlapEvents enabled.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
