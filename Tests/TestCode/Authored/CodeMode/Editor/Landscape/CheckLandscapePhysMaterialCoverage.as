/**
 * @version v1
 * @summary Verifies that every registered landscape paint layer info object assigns a valid physical material for surface audio and physics.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-phys-material-coverage
 */
/**
 * @begin check-landscape-phys-material-coverage
 * @summary Inspects ULandscapeInfo registered ULandscapeLayerInfoObject entries and flags paint layers with missing PhysMaterial references.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape physical material audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

TMap<FString, bool> SeenLayerPaths;
FJsonArray MissingPhysMatLayers;
int32 TotalLayersChecked = 0;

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

	TArray<ULandscapeLayerInfoObject> LayerInfos;
	LandscapeInfo.GetRegisteredLayerInfos(LayerInfos);

	for (int32 LayerIdx = 0; LayerIdx < LayerInfos.Num(); ++LayerIdx)
	{
		ULandscapeLayerInfoObject LayerInfo = LayerInfos[LayerIdx];
		if (LayerInfo == nullptr)
		{
			continue;
		}

		FString AssetPath = LayerInfo.GetPathName();
		bool bAlreadyChecked = false;
		if (SeenLayerPaths.Find(AssetPath, bAlreadyChecked))
		{
			continue;
		}
		SeenLayerPaths.Add(AssetPath, true);
		TotalLayersChecked += 1;

		UPhysicalMaterial PhysMat = LayerInfo.PhysMaterial;
		if (PhysMat == nullptr || PhysMat.GetName() == "DefaultPhysicalMaterial")
		{
			FJsonObject Entry;
			Entry.SetStringField("layerName", FString::Format("{}", LayerInfo.LayerName));
			Entry.SetStringField("assetPath", AssetPath);
			Entry.SetStringField("physMaterial", PhysMat != nullptr ? PhysMat.GetPathName() : "None");
			Entry.SetBoolField("noWeightBlend", LayerInfo.bNoWeightBlend);
			MissingPhysMatLayers.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("uniqueLayersChecked", TotalLayersChecked);
Report.SetNumberField("missingPhysMaterialCount", MissingPhysMatLayers.Num());
Report.SetArrayField("missingPhysMatLayers", MissingPhysMatLayers);

if (MissingPhysMatLayers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape layer info objects missing a custom PhysicalMaterial.", MissingPhysMatLayers.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified custom PhysicalMaterial assignments across {} landscape layer info assets.", TotalLayersChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
