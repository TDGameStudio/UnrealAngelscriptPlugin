/**
 * @version v1
 * @summary Audits landscape visibility mask holes and hole-material assignments to catch missing hole shaders or wasted masked materials.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-visibility-hole-coverage
 */
/**
 * @begin check-landscape-visibility-hole-coverage
 * @summary Samples the landscape VisibilityLayer per component and flags components with painted holes lacking a hole material or vice versa.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape hole-material coverage audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 ComponentsChecked = 0;
FJsonArray MissingHoleMaterial;
FJsonArray UnneededHoleMaterial;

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

	ULandscapeLayerInfoObject VisibilityLayer = LandscapeInfo.GetVisibilityLayerInfo();
	FLandscapeEditDataInterface EditInterface(LandscapeInfo);
	UMaterialInterface ProxyHoleMat = Proxy.LandscapeHoleMaterial;

	TArray<ULandscapeComponent> Components;
	Proxy.GetComponentsByClass(Components);

	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		ULandscapeComponent Comp = Components[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		ComponentsChecked += 1;
		int32 HolePixelCount = 0;

		if (VisibilityLayer != nullptr)
		{
			TArray<uint8> MaskData;
			EditInterface.GetWeightDataFast(
				VisibilityLayer,
				Comp.SectionBaseX,
				Comp.SectionBaseY,
				Comp.SectionBaseX + Comp.ComponentSizeQuads,
				Comp.SectionBaseY + Comp.ComponentSizeQuads,
				MaskData);

			for (int32 PixelIdx = 0; PixelIdx < MaskData.Num(); ++PixelIdx)
			{
				if (MaskData[PixelIdx] >= 128)
				{
					HolePixelCount += 1;
				}
			}
		}

		UMaterialInterface EffectiveHoleMat = Comp.OverrideHoleMaterial != nullptr ? Comp.OverrideHoleMaterial : ProxyHoleMat;
		bool bHasHoleMaterial = EffectiveHoleMat != nullptr;

		if (HolePixelCount > 0 && !bHasHoleMaterial)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("componentName", Comp.GetName());
			Issue.SetNumberField("holePixelCount", HolePixelCount);
			MissingHoleMaterial.AddObject(Issue);
		}
		else if (HolePixelCount == 0 && Comp.OverrideHoleMaterial != nullptr)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("componentName", Comp.GetName());
			Issue.SetStringField("overrideHoleMaterial", Comp.OverrideHoleMaterial.GetPathName());
			UnneededHoleMaterial.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("componentsChecked", ComponentsChecked);
Report.SetNumberField("missingHoleMaterialCount", MissingHoleMaterial.Num());
Report.SetNumberField("unneededOverrideCount", UnneededHoleMaterial.Num());
Report.SetArrayField("missingHoleMaterial", MissingHoleMaterial);
Report.SetArrayField("unneededHoleMaterial", UnneededHoleMaterial);

if (MissingHoleMaterial.Num() > 0 || UnneededHoleMaterial.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Landscape hole audit found {} components missing hole materials and {} unneeded overrides.", MissingHoleMaterial.Num(), UnneededHoleMaterial.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} landscape components; visibility holes and hole materials are aligned.", ComponentsChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
