/**
 * @version v1
 * @summary Detects large spatially loaded World Partition actors that are missing HLOD layer assignments or excluded from HLOD generation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-actors-missing-hlod-layer-assignment
 */
/**
 * @begin detect-actors-missing-hlod-layer-assignment
 * @summary Iterates World Partition actor descriptors and flags large static actors with bounds exceeding 800 cm that lack a valid HLODLayer.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for missing HLOD assignment audit.");
}

const float64 LandmarkExtentThresholdCm = 800.0;

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

int32 SpatiallyLoadedLandmarks = 0;
FJsonArray MissingHlodActors;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	FBox Bounds = Desc.Bounds;
	FVector Extent = Bounds.GetExtent();
	float64 MaxExtent = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z));

	if (MaxExtent < LandmarkExtentThresholdCm)
	{
		continue;
	}

	SpatiallyLoadedLandmarks += 1;
	bool bNoHlodLayer = !Desc.HLODLayer.IsValid();
	bool bExcludedFromHlod = !Desc.bIncludeInHLOD;

	if (bNoHlodLayer || bExcludedFromHlod)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", FString::Format("{}", Desc.ActorLabel));
		Entry.SetStringField("actorClass", FString::Format("{}", Desc.NativeClass));
		Entry.SetStringField("guid", Desc.Guid.ToString());
		Entry.SetNumberField("maxExtentCm", MaxExtent);
		Entry.SetBoolField("missingHLODLayer", bNoHlodLayer);
		Entry.SetBoolField("excludedFromHLOD", bExcludedFromHlod);
		MissingHlodActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalActorDescs", ActorDescs.Num());
Report.SetNumberField("spatiallyLoadedLandmarks", SpatiallyLoadedLandmarks);
Report.SetNumberField("missingHlodCount", MissingHlodActors.Num());
Report.SetArrayField("missingHlodActors", MissingHlodActors);

if (MissingHlodActors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} large spatially loaded actors missing HLOD coverage.", MissingHlodActors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified HLOD coverage across {} large spatially loaded World Partition actors.", SpatiallyLoadedLandmarks);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
