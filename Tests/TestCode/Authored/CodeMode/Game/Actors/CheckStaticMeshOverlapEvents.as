/**
 * @version v1
 * @summary Audits static environment mesh actors that unnecessarily enable GenerateOverlapEvents and bloat broadphase queries.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-static-mesh-overlap-events
 */
/**
 * @begin check-static-mesh-overlap-events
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
	if (MeshActor == nullptr || MeshActor.GetStaticMeshComponent() == nullptr)
	{
		continue;
	}

	UStaticMeshComponent Comp = MeshActor.GetStaticMeshComponent();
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
	FString MeshName = FString::Format("{}", Comp.GetName());
	int32 PrevCount = 0;
	OffendingMeshAssets.Find(MeshName, PrevCount);
	OffendingMeshAssets.Add(MeshName, PrevCount + 1);

	if (FlaggedActors.Num() < 60)
	{
		FJsonObject Item;
		Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
		Item.SetStringField("staticMesh", MeshName);
		Item.SetStringField("collisionProfile", FString::Format("{}", Comp.GetCollisionProfileName()));
		FlaggedActors.AddObject(Item);
	}
}

FJsonObject MeshHistogram;
TArray<FString> OffendingMeshAssetsKeys;
OffendingMeshAssets.GetKeys(OffendingMeshAssetsKeys);
for (int32 KeyIdx = 0; KeyIdx < OffendingMeshAssetsKeys.Num(); ++KeyIdx)
{
	FString Key = OffendingMeshAssetsKeys[KeyIdx];
	int32 Value = OffendingMeshAssets[Key];
	MeshHistogram.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("staticMobilityMeshActors", StaticMobilityTotal);
Report.SetNumberField("unneededOverlapEventCount", UnneededOverlapCount);
Report.SetObjectField("offendingMeshHistogram", MeshHistogram);
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Static overlap audit: {} of {} static meshes have GenerateOverlapEvents enabled.", UnneededOverlapCount, StaticMobilityTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
