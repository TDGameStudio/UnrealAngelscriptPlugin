/**
 * @version v1
 * @summary Compares shared border vertices between adjacent landscape components to detect height seam cracks across streaming proxy boundaries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-proxy-height-seams
 */
/**
 * @begin check-landscape-proxy-height-seams
 * @summary Samples edge height vertices of neighboring ULandscapeComponent tiles via FLandscapeEditDataInterface and flags discontinuities exceeding 2 cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape height seam audit.");
}

const float64 MaxSeamDeltaCm = 2.0;
const float64 HeightScaleFactor = 1.0 / 128.0;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 BordersChecked = 0;
float64 WorstDeltaCm = 0.0;
FJsonArray SeamCracks;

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

	float64 ZScale = FMath::Abs(Proxy.GetActorScale3D().Z) * HeightScaleFactor;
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
		int32 MinX = Comp.SectionBaseX;
		int32 MinY = Comp.SectionBaseY;

		ULandscapeComponent EastNeighbor = LandscapeInfo.GetComponentAtKey(FIntPoint(MinX + Quads, MinY));
		if (EastNeighbor != nullptr && EastNeighbor.GetLandscapeProxy() != Proxy)
		{
			BordersChecked += 1;
			TArray<uint16> LeftEdge;
			TArray<uint16> RightEdge;
			EditInterface.GetHeightDataFast(MinX + Quads, MinY, MinX + Quads, MinY + Quads, LeftEdge);
			EditInterface.GetHeightDataFast(EastNeighbor.SectionBaseX, EastNeighbor.SectionBaseY, EastNeighbor.SectionBaseX, EastNeighbor.SectionBaseY + Quads, RightEdge);

			int32 SampleCount = FMath::Min(LeftEdge.Num(), RightEdge.Num());
			float64 MaxEdgeGap = 0.0;
			for (int32 SampleIdx = 0; SampleIdx < SampleCount; ++SampleIdx)
			{
				float64 GapCm = FMath::Abs(float64(LeftEdge[SampleIdx]) - float64(RightEdge[SampleIdx])) * ZScale;
				if (GapCm > MaxEdgeGap)
				{
					MaxEdgeGap = GapCm;
				}
			}

			if (MaxEdgeGap > WorstDeltaCm)
			{
				WorstDeltaCm = MaxEdgeGap;
			}
			if (MaxEdgeGap > MaxSeamDeltaCm)
			{
				FJsonObject Entry;
				Entry.SetStringField("westProxy", Proxy.GetActorNameOrLabel());
				Entry.SetStringField("eastProxy", EastNeighbor.GetLandscapeProxy().GetActorNameOrLabel());
				Entry.SetNumberField("sectionBaseX", MinX + Quads);
				Entry.SetNumberField("sectionBaseY", MinY);
				Entry.SetNumberField("maxGapCm", MaxEdgeGap);
				SeamCracks.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxSeamDeltaCm", MaxSeamDeltaCm);
Report.SetNumberField("crossProxyBordersChecked", BordersChecked);
Report.SetNumberField("worstDeltaCm", WorstDeltaCm);
Report.SetNumberField("seamCrackCount", SeamCracks.Num());
Report.SetArrayField("seamCracks", SeamCracks);

if (SeamCracks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} cross-proxy landscape height seams exceeding {} cm (worst {} cm).", SeamCracks.Num(), MaxSeamDeltaCm, WorstDeltaCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} cross-proxy landscape borders with zero height seams.", BordersChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
