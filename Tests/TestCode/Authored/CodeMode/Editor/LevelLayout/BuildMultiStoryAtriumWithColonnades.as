/**
 * @version v1
 * @summary Builds a multi-story atrium greybox with perimeter mezzanine walkways, raised viewing platforms, and colonnade pillars.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * build-multi-story-atrium-with-colonnades
 */
/**
 * @begin build-multi-story-atrium-with-colonnades
 * @summary Spawns stacked atrium mezzanine slabs around an open central lightwell and aligns structural colonnade pillars along each bay.
 * @topic CodeMode
 */
FVector AtriumOrigin(0.0, 0.0, 0.0);
int32 StoryCount = 3;
float64 StoryHeightCm = 450.0;
float64 OuterSpanCm = 2400.0;
float64 WalkwayWidthCm = 420.0;
float64 PillarSpacingCm = 400.0;
float64 PillarWidthCm = 70.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

int32 SlabCount = 0;
int32 PillarCount = 0;
int32 PlatformCount = 0;

// Ground floor base slab
AStaticMeshActor BaseFloor = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), AtriumOrigin + FVector(0.0, 0.0, -20.0), FRotator::ZeroRotator));
if (BaseFloor != nullptr)
{
	BaseFloor.Modify();
	BaseFloor.SetActorLabel("Atrium_GroundFloor");
	BaseFloor.Tags.Add(n"GreyboxAtrium");
	BaseFloor.SetActorScale3D(FVector(OuterSpanCm / 100.0, OuterSpanCm / 100.0, 0.4));
	if (BaseFloor.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		BaseFloor.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	SlabCount += 1;
}

float64 HalfOuter = OuterSpanCm * 0.5;
float64 WalkwayOffset = HalfOuter - (WalkwayWidthCm * 0.5);
float64 InnerSpan = OuterSpanCm - (WalkwayWidthCm * 2.0);
float64 PillarRingOffset = HalfOuter - WalkwayWidthCm + (PillarWidthCm * 0.5);
int32 PillarsPerSide = int32(Math::Floor(InnerSpan / PillarSpacingCm)) + 1;

for (int32 Story = 1; Story < StoryCount; ++Story)
{
	float64 DeckZ = float64(Story) * StoryHeightCm;
	float64 PillarCenterZ = DeckZ - (StoryHeightCm * 0.5);

	// Four perimeter mezzanine deck strips framing the open atrium well
	TArray<FVector> StripCenters;
	TArray<FVector> StripScales;
	StripCenters.Add(AtriumOrigin + FVector(0.0, -WalkwayOffset, DeckZ));
	StripScales.Add(FVector(OuterSpanCm / 100.0, WalkwayWidthCm / 100.0, 0.35));
	StripCenters.Add(AtriumOrigin + FVector(0.0, WalkwayOffset, DeckZ));
	StripScales.Add(FVector(OuterSpanCm / 100.0, WalkwayWidthCm / 100.0, 0.35));
	StripCenters.Add(AtriumOrigin + FVector(-WalkwayOffset, 0.0, DeckZ));
	StripScales.Add(FVector(WalkwayWidthCm / 100.0, InnerSpan / 100.0, 0.35));
	StripCenters.Add(AtriumOrigin + FVector(WalkwayOffset, 0.0, DeckZ));
	StripScales.Add(FVector(WalkwayWidthCm / 100.0, InnerSpan / 100.0, 0.35));

	for (int32 SideIdx = 0; SideIdx < StripCenters.Num(); ++SideIdx)
	{
		AStaticMeshActor Deck = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StripCenters[SideIdx], FRotator::ZeroRotator));
		if (Deck != nullptr)
		{
			Deck.Modify();
			Deck.SetActorLabel(f"Atrium_L{Story}_Walkway_{SideIdx}");
			Deck.Tags.Add(n"GreyboxAtrium");
			Deck.SetActorScale3D(StripScales[SideIdx]);
			if (Deck.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Deck.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			SlabCount += 1;
		}
	}

	// Colonnade pillars along North/South inner edges
	for (int32 BayIdx = 0; BayIdx < PillarsPerSide; ++BayIdx)
	{
		float64 PosX = -InnerSpan * 0.5 + (float64(BayIdx) * (InnerSpan / float64(Math::Max(1, PillarsPerSide - 1))));
		for (int32 Row = 0; Row < 2; ++Row)
		{
			float64 PosY = Row == 0 ? -PillarRingOffset : PillarRingOffset;
			AStaticMeshActor Pillar = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), AtriumOrigin + FVector(PosX, PosY, PillarCenterZ), FRotator::ZeroRotator));
			if (Pillar != nullptr)
			{
				Pillar.Modify();
				Pillar.SetActorLabel(f"Atrium_L{Story}_Pillar_{Row}_{BayIdx}");
				Pillar.Tags.Add(n"GreyboxColonnade");
				Pillar.SetActorScale3D(FVector(PillarWidthCm / 100.0, PillarWidthCm / 100.0, StoryHeightCm / 100.0));
				if (Pillar.StaticMeshComponent != nullptr && CylinderMesh != nullptr)
				{
					Pillar.StaticMeshComponent.SetStaticMesh(CylinderMesh);
				}
				PillarCount += 1;
			}
		}
	}
}

// Raised central showcase platform
AStaticMeshActor CenterPlatform = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), AtriumOrigin + FVector(0.0, 0.0, 45.0), FRotator::ZeroRotator));
if (CenterPlatform != nullptr)
{
	CenterPlatform.Modify();
	CenterPlatform.SetActorLabel("Atrium_CenterShowcasePlatform");
	CenterPlatform.Tags.Add(n"GreyboxAtrium");
	CenterPlatform.SetActorScale3D(FVector(5.0, 5.0, 0.9));
	if (CenterPlatform.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		CenterPlatform.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
	PlatformCount += 1;
}

FJsonObject Report;
Report.SetNumberField("storyCount", StoryCount);
Report.SetNumberField("totalHeightCm", float64(StoryCount) * StoryHeightCm);
Report.SetNumberField("slabCount", SlabCount);
Report.SetNumberField("pillarCount", PillarCount);
Report.SetNumberField("raisedPlatforms", PlatformCount);

Log(f"Constructed {StoryCount}-story atrium greybox with {SlabCount} slabs, {PillarCount} colonnade pillars, and {PlatformCount} central platform.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
