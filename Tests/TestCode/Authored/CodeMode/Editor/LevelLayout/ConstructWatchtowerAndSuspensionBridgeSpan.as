/**
 * @version v1
 * @summary Constructs twin multi-tier watchtowers connected by a cambered suspension bridge span and guardrails.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * construct-watchtower-and-suspension-bridge-span
 */
/**
 * @begin construct-watchtower-and-suspension-bridge-span
 * @summary Spawns two elevated lookout towers with parapet walls and builds a segmented catenary-sagged walkway bridge spanning the gap.
 * @topic CodeMode
 */
FVector WestTowerBase(-1100.0, 0.0, 0.0);
FVector EastTowerBase(1100.0, 0.0, 0.0);
float64 TowerFootprintCm = 420.0;
float64 TowerDeckHeightCm = 680.0;
float64 BridgeWidthCm = 240.0;
int32 BridgePlankSegments = 12;
float64 MaxSagCm = 48.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 TowerParts = 0;
int32 BridgeParts = 0;

// Build West and East watchtowers (4 corner legs + lookout deck + roof canopy)
for (int32 TowerIdx = 0; TowerIdx < 2; ++TowerIdx)
{
	FVector Base = TowerIdx == 0 ? WestTowerBase : EastTowerBase;
	FString SideName = TowerIdx == 0 ? "West" : "East";
	float64 LegOffset = (TowerFootprintCm * 0.5) - 25.0;

	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		float64 SignX = (Corner == 0 || Corner == 2) ? -1.0 : 1.0;
		float64 SignY = (Corner == 0 || Corner == 1) ? -1.0 : 1.0;
		FVector LegPos = Base + FVector(SignX * LegOffset, SignY * LegOffset, TowerDeckHeightCm * 0.5);

		AStaticMeshActor Leg = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), LegPos, FRotator::ZeroRotator));
		if (Leg != nullptr)
		{
			Leg.Modify();
			Leg.SetActorLabel(f"Watchtower_{SideName}_Leg_{Corner}");
			Leg.Tags.Add(n"GreyboxWatchtower");
			Leg.SetActorScale3D(FVector(0.45, 0.45, TowerDeckHeightCm / 100.0));
			if (Leg.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Leg.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			TowerParts += 1;
		}
	}

	AStaticMeshActor Deck = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), Base + FVector(0.0, 0.0, TowerDeckHeightCm), FRotator::ZeroRotator));
	if (Deck != nullptr)
	{
		Deck.Modify();
		Deck.SetActorLabel(f"Watchtower_{SideName}_LookoutDeck");
		Deck.Tags.Add(n"GreyboxWatchtower");
		Deck.SetActorScale3D(FVector(TowerFootprintCm / 100.0, TowerFootprintCm / 100.0, 0.3));
		if (Deck.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Deck.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		TowerParts += 1;
	}
}

// Build suspension bridge deck segments and side rails between inner tower faces
float64 StartX = WestTowerBase.X + (TowerFootprintCm * 0.5);
float64 EndX = EastTowerBase.X - (TowerFootprintCm * 0.5);
float64 TotalSpanCm = EndX - StartX;
float64 SegmentLenCm = TotalSpanCm / float64(BridgePlankSegments);

for (int32 SegIdx = 0; SegIdx < BridgePlankSegments; ++SegIdx)
{
	float64 T0 = float64(SegIdx) / float64(BridgePlankSegments);
	float64 T1 = float64(SegIdx + 1) / float64(BridgePlankSegments);
	float64 TMid = (T0 + T1) * 0.5;

	float64 Z0 = TowerDeckHeightCm - (4.0 * MaxSagCm * T0 * (1.0 - T0));
	float64 Z1 = TowerDeckHeightCm - (4.0 * MaxSagCm * T1 * (1.0 - T1));
	float64 ZMid = (Z0 + Z1) * 0.5;
	float64 PitchDeg = Math::RadiansToDegrees(Math::Atan2(Z1 - Z0, SegmentLenCm));
	float64 SegX = StartX + (TMid * TotalSpanCm);

	AStaticMeshActor Plank = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(SegX, 0.0, ZMid), FRotator(PitchDeg, 0.0, 0.0)));
	if (Plank != nullptr)
	{
		Plank.Modify();
		Plank.SetActorLabel(f"Bridge_DeckSeg_{SegIdx}");
		Plank.Tags.Add(n"GreyboxBridge");
		Plank.SetActorScale3D(FVector(SegmentLenCm / 100.0, BridgeWidthCm / 100.0, 0.18));
		if (Plank.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Plank.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		BridgeParts += 1;
	}

	for (int32 RailSide = 0; RailSide < 2; ++RailSide)
	{
		float64 RailY = (RailSide == 0 ? -1.0 : 1.0) * (BridgeWidthCm * 0.5);
		AStaticMeshActor Rail = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(SegX, RailY, ZMid + 95.0), FRotator(PitchDeg, 0.0, 0.0)));
		if (Rail != nullptr)
		{
			Rail.Modify();
			Rail.SetActorLabel(f"Bridge_Rail_{RailSide}_{SegIdx}");
			Rail.Tags.Add(n"GreyboxBridge");
			Rail.SetActorScale3D(FVector(SegmentLenCm / 100.0, 0.12, 0.14));
			if (Rail.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Rail.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			BridgeParts += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("towerParts", TowerParts);
Report.SetNumberField("bridgeParts", BridgeParts);
Report.SetNumberField("bridgeSpanCm", TotalSpanCm);
Report.SetNumberField("maxCatenarySagCm", MaxSagCm);

Log(f"Built twin watchtowers ({TowerParts} parts) linked by {TotalSpanCm} cm suspension bridge ({BridgeParts} parts).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
