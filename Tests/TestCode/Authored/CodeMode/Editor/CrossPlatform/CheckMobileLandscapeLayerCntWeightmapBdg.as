/**
 * @version v1
 * @summary Audits ALandscapeProxy components for painted layer counts exceeding 4 layers per component and excessive weightmap texture allocations on mobile.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-mobile-landscape-layer-cnt-weightmap-bdg
 */
/**
 * @begin check-mobile-landscape-layer-cnt-weightmap-bdg
 * @summary Inspects all ALandscapeProxy actors in the level to flag landscape components with more than 4 active weight-blended layers or multiple weightmap textures.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile landscape layer audit.");
}

TArray<AActor> Proxies;
GetAllActorsOfClass(ALandscapeProxy::StaticClass(), Proxies);

const int32 MaxMobileLayersPerComponent = 4;
const int32 MaxWeightmapTexturesPerComponent = 1;

int32 ProxiesChecked = 0;
int32 ComponentsChecked = 0;
int32 OverLayerComponents = 0;
int32 MultiWeightmapComponents = 0;
int32 PeakLayersObserved = 0;
FJsonArray Violations;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Cast<ALandscapeProxy>(Proxies[ProxyIdx]);
	if (Proxy == nullptr)
	{
		continue;
	}

	ProxiesChecked += 1;
	int32 CompCount = LandscapeAudit::GetLandscapeComponentCount(Proxy);
	for (int32 CompIdx = 0; CompIdx < CompCount; ++CompIdx)
	{
		ComponentsChecked += 1;
		int32 ActiveLayers = 0;
		int32 WeightmapTexCount = 0;
		FString CompName;
		LandscapeAudit::GetComponentLayerStats(Proxy, CompIdx, CompName, ActiveLayers, WeightmapTexCount);

		if (ActiveLayers > PeakLayersObserved)
		{
			PeakLayersObserved = ActiveLayers;
		}

		bool bOverLayers = ActiveLayers > MaxMobileLayersPerComponent;
		bool bOverWeightmaps = WeightmapTexCount > MaxWeightmapTexturesPerComponent;

		if (bOverLayers)
		{
			OverLayerComponents += 1;
		}
		if (bOverWeightmaps)
		{
			MultiWeightmapComponents += 1;
		}

		if (bOverLayers || bOverWeightmaps)
		{
			FJsonObject Hit;
			Hit.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Hit.SetStringField("componentName", CompName);
			Hit.SetNumberField("activeLayerCount", ActiveLayers);
			Hit.SetNumberField("weightmapTextureCount", WeightmapTexCount);
			Violations.AddObject(Hit);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("landscapeProxiesChecked", ProxiesChecked);
Report.SetNumberField("componentsChecked", ComponentsChecked);
Report.SetNumberField("peakLayersObserved", PeakLayersObserved);
Report.SetNumberField("overLayerComponentCount", OverLayerComponents);
Report.SetNumberField("multiWeightmapComponentCount", MultiWeightmapComponents);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile landscape audit flagged {} components exceeding {} layers (peak {}).", OverLayerComponents, MaxMobileLayersPerComponent, PeakLayersObserved);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile landscape audit passed across {} components (peak {} layers).", ComponentsChecked, PeakLayersObserved);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
