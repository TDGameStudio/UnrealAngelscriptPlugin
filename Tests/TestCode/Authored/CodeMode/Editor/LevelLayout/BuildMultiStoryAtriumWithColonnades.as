/**
 * @version v1
 * @summary Builds a multi-story atrium greybox with perimeter mezzanine walkways, raised viewing platforms, and colonnade pillars.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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


int32 SlabCount = 0;
int32 PillarCount = 0;
int32 PlatformCount = 0;

// Ground floor base slab
AStaticMeshActor BaseFloor = SpawnActor(AStaticMeshActor::StaticClass(), AtriumOrigin + FVector(0.0, 0.0, -20.0), FRotator::ZeroRotator);
if (BaseFloor != nullptr)
{
	BaseFloor.Modify();
	BaseFloor.Tags.Add(FName("Atrium_GroundFloor"));
	BaseFloor.Tags.Add(FName("GreyboxAtrium"));
	BaseFloor.SetActorScale3D(FVector(OuterSpanCm / 100.0, OuterSpanCm / 100.0, 0.4));
	SlabCount += 1;
}

float64 HalfOuter = OuterSpanCm * 0.5;
float64 WalkwayOffset = HalfOuter - (WalkwayWidthCm * 0.5);
float64 InnerSpan = OuterSpanCm - (WalkwayWidthCm * 2.0);
float64 PillarRingOffset = HalfOuter - WalkwayWidthCm + (PillarWidthCm * 0.5);
int32 PillarsPerSide = FMath::FloorToInt(InnerSpan / PillarSpacingCm) + 1;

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
		AStaticMeshActor Deck = SpawnActor(AStaticMeshActor::StaticClass(), StripCenters[SideIdx], FRotator::ZeroRotator);
		if (Deck != nullptr)
		{
			Deck.Modify();
			Deck.Tags.Add(FName(FString::Format("Atrium_L{}_Walkway_{}", Story, SideIdx)));
			Deck.Tags.Add(FName("GreyboxAtrium"));
			Deck.SetActorScale3D(StripScales[SideIdx]);
			SlabCount += 1;
		}
	}

	// Colonnade pillars along North/South inner edges
	for (int32 BayIdx = 0; BayIdx < PillarsPerSide; ++BayIdx)
	{
		float64 PosX = -InnerSpan * 0.5 + (float64(BayIdx) * (InnerSpan / float64(FMath::Max(int32(1), int32(PillarsPerSide - 1)))));
		for (int32 Row = 0; Row < 2; ++Row)
		{
			float64 PosY = Row == 0 ? -PillarRingOffset : PillarRingOffset;
			AStaticMeshActor Pillar = SpawnActor(AStaticMeshActor::StaticClass(), AtriumOrigin + FVector(PosX, PosY, PillarCenterZ), FRotator::ZeroRotator);
			if (Pillar != nullptr)
			{
				Pillar.Modify();
				Pillar.Tags.Add(FName(FString::Format("Atrium_L{}_Pillar_{}_{}", Story, Row, BayIdx)));
				Pillar.Tags.Add(FName("GreyboxColonnade"));
				Pillar.SetActorScale3D(FVector(PillarWidthCm / 100.0, PillarWidthCm / 100.0, StoryHeightCm / 100.0));
				PillarCount += 1;
			}
		}
	}
}

// Raised central showcase platform
AStaticMeshActor CenterPlatform = SpawnActor(AStaticMeshActor::StaticClass(), AtriumOrigin + FVector(0.0, 0.0, 45.0), FRotator::ZeroRotator);
if (CenterPlatform != nullptr)
{
	CenterPlatform.Modify();
	CenterPlatform.Tags.Add(FName("Atrium_CenterShowcasePlatform"));
	CenterPlatform.Tags.Add(FName("GreyboxAtrium"));
	CenterPlatform.SetActorScale3D(FVector(5.0, 5.0, 0.9));
	PlatformCount += 1;
}

FJsonObject Report;
Report.SetNumberField("storyCount", StoryCount);
Report.SetNumberField("totalHeightCm", float64(StoryCount) * StoryHeightCm);
Report.SetNumberField("slabCount", SlabCount);
Report.SetNumberField("pillarCount", PillarCount);
Report.SetNumberField("raisedPlatforms", PlatformCount);

UE_LOGFMT(LogAngelscript, Log, "Constructed {}-story atrium greybox with {} slabs, {} colonnade pillars, and {} central platform.", StoryCount, SlabCount, PillarCount, PlatformCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
