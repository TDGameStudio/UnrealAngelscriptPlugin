/**
 * @version v1
 * @summary Inspects live internal and external Chaos strain distributions on GeometryCollections to detect pre-stressed clusters near spontaneous collapse.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * inspect-geometry-collection-internal-strain-distribution
 */
/**
 * @begin inspect-geometry-collection-internal-strain-distribution
 * @summary Reads per-cluster strain ratios from UGeometryCollectionComponent Chaos proxies to flag structures exceeding eighty percent fracture capacity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection strain distribution inspection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 InspectedCount = 0;
int32 NearCollapseCount = 0;
float32 WarningRatio = 0.8f;
FJsonArray StressedStructures;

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

		InspectedCount++;
		FChaosClusterStrainSummary Strain = ChaosDestructionDebug::GetClusterStrainSummary(Geo);
		if (Strain.MaxStrainToThresholdRatio >= WarningRatio && Strain.IntactClusterCount > 0)
		{
			NearCollapseCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("intactClusters", Strain.IntactClusterCount);
			Item.SetNumberField("peakExternalStrain", Strain.PeakExternalStrain);
			Item.SetNumberField("minInternalThreshold", Strain.MinInternalThreshold);
			Item.SetNumberField("maxStrainRatio", Strain.MaxStrainToThresholdRatio);
			StressedStructures.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedCollections", InspectedCount);
Report.SetNumberField("nearCollapseCount", NearCollapseCount);
Report.SetArrayField("stressedStructures", StressedStructures);

if (NearCollapseCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} GeometryCollections above {}% fracture strain capacity.", NearCollapseCount, WarningRatio * 100.0f);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Inspected strain distribution across {} GeometryCollections; none near spontaneous collapse.", InspectedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
