/**
 * @version v1
 * @summary Detects 8-bit heightmap quantization terracing artifacts in 16-bit landscape height data.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-heightmap-terracing
 */
/**
 * @begin check-landscape-heightmap-terracing
 * @summary Inspects low-byte distribution of 16-bit FLandscapeEditDataInterface height samples to detect quantized 8-bit imports.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape heightmap quantization audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 ComponentsInspected = 0;
FJsonArray QuantizedComponents;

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

		ComponentsInspected += 1;
		int32 Quads = Comp.ComponentSizeQuads;
		TArray<uint16> Heights;
		EditInterface.GetHeightDataFast(
			Comp.SectionBaseX,
			Comp.SectionBaseY,
			Comp.SectionBaseX + Quads,
			Comp.SectionBaseY + Quads,
			Heights);

		int32 NonFlatDeltas = 0;
		int32 Step256Deltas = 0;

		for (int32 SampleIdx = 1; SampleIdx < Heights.Num(); ++SampleIdx)
		{
			int32 Delta = FMath::Abs(int32(Heights[SampleIdx]) - int32(Heights[SampleIdx - 1]));
			if (Delta == 0)
			{
				continue;
			}

			NonFlatDeltas += 1;
			if ((Delta % 256) == 0 || (Delta % 257) == 0)
			{
				Step256Deltas += 1;
			}
		}

		if (NonFlatDeltas >= 64)
		{
			float64 QuantizedRatio = float64(Step256Deltas) / float64(NonFlatDeltas);
			if (QuantizedRatio > 0.70)
			{
				FJsonObject Entry;
				Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
				Entry.SetStringField("componentName", Comp.GetName());
				Entry.SetNumberField("nonFlatDeltas", NonFlatDeltas);
				Entry.SetNumberField("quantizedStepRatio", QuantizedRatio);
				QuantizedComponents.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("componentsInspected", ComponentsInspected);
Report.SetNumberField("quantizedComponentCount", QuantizedComponents.Num());
Report.SetArrayField("quantizedComponents", QuantizedComponents);

if (QuantizedComponents.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} landscape components showing 8-bit heightmap quantization terracing.", QuantizedComponents.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape components with full 16-bit heightmap precision.", ComponentsInspected);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
