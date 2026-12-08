/**
 * @version v1
 * @summary Analyzes landscape heightmap quads to detect extreme cliff slopes that cause severe texture stretching or traversal dead-ends.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-extreme-landscape-cliff-slopes
 */
/**
 * @begin detect-extreme-landscape-cliff-slopes
 * @summary Reads 16-bit landscape height samples via FLandscapeEditDataInterface and flags quads whose slope angle exceeds 65 degrees.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape cliff slope analysis.");
}

const float64 MaxAllowedSlopeDegrees = 65.0;
const float64 HeightValueScale = 1.0 / 128.0;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 QuadsEvaluated = 0;
int32 ExtremeSlopeQuads = 0;
float64 PeakSlopeDegrees = 0.0;
FJsonArray HotspotComponents;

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

	FVector ProxyScale = Proxy.GetActorScale3D();
	float64 QuadStepX = FMath::Max(1.0, FMath::Abs(ProxyScale.X));
	float64 QuadStepY = FMath::Max(1.0, FMath::Abs(ProxyScale.Y));
	float64 ZScale = FMath::Abs(ProxyScale.Z) * HeightValueScale;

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

		int32 Quads = Comp.ComponentSizeQuads;
		int32 Stride = Quads + 1;
		int32 MinX = Comp.SectionBaseX;
		int32 MinY = Comp.SectionBaseY;

		TArray<uint16> Heights;
		EditInterface.GetHeightDataFast(MinX, MinY, MinX + Quads, MinY + Quads, Heights);
		if (Heights.Num() < Stride * Stride)
		{
			continue;
		}

		int32 CompExtremeQuads = 0;
		float64 CompPeakSlope = 0.0;

		for (int32 Y = 0; Y < Quads; ++Y)
		{
			for (int32 X = 0; X < Quads; ++X)
			{
				QuadsEvaluated += 1;
				int32 Idx00 = Y * Stride + X;
				float64 H00 = (float64(Heights[Idx00]) - 32768.0) * ZScale;
				float64 H10 = (float64(Heights[Idx00 + 1]) - 32768.0) * ZScale;
				float64 H01 = (float64(Heights[Idx00 + Stride]) - 32768.0) * ZScale;

				float64 dZdX = (H10 - H00) / QuadStepX;
				float64 dZdY = (H01 - H00) / QuadStepY;
				float64 Gradient = FMath::Sqrt(dZdX * dZdX + dZdY * dZdY);
				float64 SlopeDeg = FMath::RadiansToDegrees(FMath::Atan(Gradient));

				if (SlopeDeg > CompPeakSlope)
				{
					CompPeakSlope = SlopeDeg;
				}
				if (SlopeDeg > PeakSlopeDegrees)
				{
					PeakSlopeDegrees = SlopeDeg;
				}
				if (SlopeDeg > MaxAllowedSlopeDegrees)
				{
					CompExtremeQuads += 1;
					ExtremeSlopeQuads += 1;
				}
			}
		}

		if (CompExtremeQuads > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Comp.GetName());
			Entry.SetNumberField("extremeQuadCount", CompExtremeQuads);
			Entry.SetNumberField("peakSlopeDegrees", CompPeakSlope);
			HotspotComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxAllowedSlopeDegrees", MaxAllowedSlopeDegrees);
Report.SetNumberField("quadsEvaluated", QuadsEvaluated);
Report.SetNumberField("extremeSlopeQuads", ExtremeSlopeQuads);
Report.SetNumberField("peakSlopeDegrees", PeakSlopeDegrees);
Report.SetArrayField("hotspotComponents", HotspotComponents);

if (ExtremeSlopeQuads > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape quads exceeding {} degrees (peak {} deg).", ExtremeSlopeQuads, MaxAllowedSlopeDegrees, PeakSlopeDegrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Evaluated {} landscape quads; peak slope {} degrees is within limit.", QuadsEvaluated, PeakSlopeDegrees);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
