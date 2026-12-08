/**
 * @version v1
 * @summary Detects zero-weight paint layer allocations on landscape components that waste texture samplers and weightmap memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * prune-zero-weight-landscape-paint-layers
 */
/**
 * @begin prune-zero-weight-landscape-paint-layers
 * @summary Inspects each ULandscapeComponent weightmap allocation via FLandscapeEditDataInterface and flags allocated layers whose maximum pixel weight is zero.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for empty landscape paint layer audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 ComponentsScanned = 0;
int32 TotalAllocationsChecked = 0;
FJsonArray EmptyAllocations;
TMap<FName, int32> EmptyCountByLayer;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Proxies[ProxyIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	ULandscapeInfo LandscapeInfo = Proxy.GetLandscapeInfo();
	if (LandscapeInfo == nullptr)
	{
		continue;
	}

	FLandscapeEditDataInterface EditInterface(LandscapeInfo);
	TArray<ULandscapeComponent> Components;
	Proxy.GetComponentsByClass(Components);

	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		ULandscapeComponent Comp = Components[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		ComponentsScanned += 1;
		int32 MinX = Comp.SectionBaseX;
		int32 MinY = Comp.SectionBaseY;
		int32 MaxX = MinX + Comp.ComponentSizeQuads;
		int32 MaxY = MinY + Comp.ComponentSizeQuads;

		TArray<FWeightmapLayerAllocationInfo> Allocations = Comp.GetWeightmapLayerAllocations();
		for (int32 AllocIdx = 0; AllocIdx < Allocations.Num(); ++AllocIdx)
		{
			ULandscapeLayerInfoObject LayerInfo = Allocations[AllocIdx].LayerInfo;
			if (LayerInfo == nullptr)
			{
				continue;
			}

			TotalAllocationsChecked += 1;
			TArray<uint8> Weights;
			EditInterface.GetWeightDataFast(LayerInfo, MinX, MinY, MaxX, MaxY, Weights);

			uint8 MaxWeight = 0;
			for (int32 PixelIdx = 0; PixelIdx < Weights.Num(); ++PixelIdx)
			{
				if (Weights[PixelIdx] > MaxWeight)
				{
					MaxWeight = Weights[PixelIdx];
				}
			}

			if (MaxWeight == 0)
			{
				FJsonObject Entry;
				Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
				Entry.SetStringField("componentName", Comp.GetName());
				Entry.SetStringField("layerName", FString::Format("{}", LayerInfo.LayerName));
				Entry.SetNumberField("weightmapTextureIndex", Allocations[AllocIdx].WeightmapTextureIndex);
				Entry.SetNumberField("weightmapChannel", Allocations[AllocIdx].WeightmapTextureChannel);
				EmptyAllocations.AddObject(Entry);

				int32 PrevCount = 0;
				EmptyCountByLayer.Find(LayerInfo.LayerName, PrevCount);
				EmptyCountByLayer.Add(LayerInfo.LayerName, PrevCount + 1);
			}
		}
	}
}

FJsonArray SummaryByLayer;
for (auto& __Pair : EmptyCountByLayer)
{
	auto LayerKey = __Pair.Key;
	auto EmptyCount = __Pair.Value;
	FJsonObject LayerSummary;
	LayerSummary.SetStringField("layerName", FString::Format("{}", LayerKey));
	LayerSummary.SetNumberField("emptyComponentCount", EmptyCount);
	SummaryByLayer.AddObject(LayerSummary);
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("componentsScanned", ComponentsScanned);
Report.SetNumberField("allocationsChecked", TotalAllocationsChecked);
Report.SetNumberField("emptyAllocationCount", EmptyAllocations.Num());
Report.SetArrayField("summaryByLayer", SummaryByLayer);
Report.SetArrayField("emptyAllocations", EmptyAllocations);

if (EmptyAllocations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} zero-weight landscape layer allocations across {} components.", EmptyAllocations.Num(), ComponentsScanned);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} landscape weightmap allocations with zero empty layers.", TotalAllocationsChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
