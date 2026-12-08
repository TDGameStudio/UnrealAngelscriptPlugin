/**
 * @version v1
 * @summary Audits every landscape component via FLandscapeEditDataInterface to flag tiles exceeding the maximum weight-blended paint layer budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-component-weight-layers
 */
/**
 * @begin check-landscape-component-weight-layers
 * @summary Counts non-zero weight-blended paint layers per ULandscapeComponent and reports tiles exceeding four active layers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape component weight-layer audit.");
}

const int32 MaxRecommendedLayers = 4;
const uint8 ActiveWeightThreshold = 8;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 TotalComponentsInspected = 0;
int32 MaxLayersObserved = 0;
FJsonArray OverBudgetComponents;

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

	TArray<ULandscapeLayerInfoObject> RegisteredLayers;
	LandscapeInfo.GetRegisteredLayerInfos(RegisteredLayers);

	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		ULandscapeComponent Comp = Components[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalComponentsInspected += 1;
		int32 MinX = Comp.SectionBaseX;
		int32 MinY = Comp.SectionBaseY;
		int32 MaxX = MinX + Comp.ComponentSizeQuads;
		int32 MaxY = MinY + Comp.ComponentSizeQuads;

		int32 ActiveLayerCount = 0;
		FJsonArray ActiveLayerNames;

		for (int32 LayerIdx = 0; LayerIdx < RegisteredLayers.Num(); ++LayerIdx)
		{
			ULandscapeLayerInfoObject LayerInfo = RegisteredLayers[LayerIdx];
			if (LayerInfo == nullptr || LayerInfo.bNoWeightBlend)
			{
				continue;
			}

			TArray<uint8> WeightData;
			EditInterface.GetWeightDataFast(LayerInfo, MinX, MinY, MaxX, MaxY, WeightData);

			bool bLayerUsed = false;
			for (int32 SampleIdx = 0; SampleIdx < WeightData.Num(); ++SampleIdx)
			{
				if (WeightData[SampleIdx] >= ActiveWeightThreshold)
				{
					bLayerUsed = true;
					break;
				}
			}

			if (bLayerUsed)
			{
				ActiveLayerCount += 1;
				ActiveLayerNames.AddString(FString::Format("{}", LayerInfo.LayerName));
			}
		}

		if (ActiveLayerCount > MaxLayersObserved)
		{
			MaxLayersObserved = ActiveLayerCount;
		}

		if (ActiveLayerCount > MaxRecommendedLayers)
		{
			FJsonObject Entry;
			Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Comp.GetName());
			Entry.SetNumberField("sectionBaseX", MinX);
			Entry.SetNumberField("sectionBaseY", MinY);
			Entry.SetNumberField("activeWeightLayers", ActiveLayerCount);
			Entry.SetArrayField("layers", ActiveLayerNames);
			OverBudgetComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxRecommendedLayers", MaxRecommendedLayers);
Report.SetNumberField("inspectedComponents", TotalComponentsInspected);
Report.SetNumberField("maxLayersObserved", MaxLayersObserved);
Report.SetNumberField("overBudgetCount", OverBudgetComponents.Num());
Report.SetArrayField("overBudgetComponents", OverBudgetComponents);

if (OverBudgetComponents.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape components exceeding {} active weight-blended layers (peak {}).", OverBudgetComponents.Num(), MaxRecommendedLayers, MaxLayersObserved);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape components; all stay within {} active weight-blended layers.", TotalComponentsInspected, MaxRecommendedLayers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
