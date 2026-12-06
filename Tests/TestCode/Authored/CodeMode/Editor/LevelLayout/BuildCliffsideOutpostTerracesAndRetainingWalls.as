/**
 * @version v1
 * @summary Builds stepped cliffside outpost terraces with deep retaining walls grounded to sloped terrain via downward line traces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * build-cliffside-outpost-terraces-and-retaining-walls
 */
/**
 * @begin build-cliffside-outpost-terraces-and-retaining-walls
 * @summary Samples cliff terrain elevations at progressive horizontal offsets and spawns anchored terrace decks with skirt foundations extending into the slope.
 * @topic CodeMode
 */
FVector OutpostAnchor(0.0, 0.0, 1200.0);
int32 TerraceCount = 4;
float64 TerraceDepthXCm = 520.0;
float64 TerraceWidthYCm = 900.0;
float64 FoundationEmbedCm = 240.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 TerracesBuilt = 0;
int32 RetainingWallsBuilt = 0;
FJsonArray TerraceMetrics;
TArray<AActor> IgnoreActors;

for (int32 TIdx = 0; TIdx < TerraceCount; ++TIdx)
{
	float64 CenterX = OutpostAnchor.X + (float64(TIdx) * (TerraceDepthXCm * 0.92));
	float64 TraceTopZ = OutpostAnchor.Z + 1500.0;
	float64 TraceBottomZ = OutpostAnchor.Z - 3500.0;

	FHitResult CenterHit;
	bool bHitCenter = System::LineTraceSingleByChannel(
		FVector(CenterX, OutpostAnchor.Y, TraceTopZ),
		FVector(CenterX, OutpostAnchor.Y, TraceBottomZ),
		ETraceTypeQuery::Visibility,
		false,
		IgnoreActors,
		EDrawDebugTrace::None,
		CenterHit,
		true
	);

	// Fallback synthetic cliff grade if no landscape exists in empty map
	float64 DeckTopZ = bHitCenter ? (CenterHit.Location.Z + 60.0) : (OutpostAnchor.Z - float64(TIdx) * 260.0);

	// Probe downhill outer lip to compute required retaining wall depth
	float64 OuterLipX = CenterX + (TerraceDepthXCm * 0.48);
	FHitResult LipHit;
	bool bHitLip = System::LineTraceSingleByChannel(
		FVector(OuterLipX, OutpostAnchor.Y, TraceTopZ),
		FVector(OuterLipX, OutpostAnchor.Y, TraceBottomZ),
		ETraceTypeQuery::Visibility,
		false,
		IgnoreActors,
		EDrawDebugTrace::None,
		LipHit,
		true
	);
	float64 LipGroundZ = bHitLip ? LipHit.Location.Z : (DeckTopZ - 320.0);
	float64 FoundationHeightCm = Math::Max(160.0, (DeckTopZ - LipGroundZ) + FoundationEmbedCm);

	// Spawn terrace floor deck
	AStaticMeshActor Deck = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(CenterX, OutpostAnchor.Y, DeckTopZ - 18.0), FRotator::ZeroRotator));
	if (Deck != nullptr)
	{
		Deck.Modify();
		Deck.SetActorLabel(f"CliffOutpost_TerraceDeck_{TIdx}");
		Deck.Tags.Add(n"GreyboxCliffOutpost");
		Deck.SetActorScale3D(FVector(TerraceDepthXCm / 100.0, TerraceWidthYCm / 100.0, 0.36));
		if (Deck.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Deck.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		TerracesBuilt += 1;
	}

	// Spawn downhill retaining wall extending below the terrain surface
	AStaticMeshActor RetainingWall = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(OuterLipX, OutpostAnchor.Y, DeckTopZ - (FoundationHeightCm * 0.5)), FRotator::ZeroRotator));
	if (RetainingWall != nullptr)
	{
		RetainingWall.Modify();
		RetainingWall.SetActorLabel(f"CliffOutpost_RetainingWall_{TIdx}");
		RetainingWall.Tags.Add(n"GreyboxCliffOutpost");
		RetainingWall.SetActorScale3D(FVector(0.65, TerraceWidthYCm / 100.0, FoundationHeightCm / 100.0));
		if (RetainingWall.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			RetainingWall.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		RetainingWallsBuilt += 1;
	}

	FJsonObject Entry;
	Entry.SetNumberField("terraceIndex", TIdx);
	Entry.SetNumberField("deckTopZ", DeckTopZ);
	Entry.SetNumberField("retainingHeightCm", FoundationHeightCm);
	Entry.SetBoolField("groundedByTrace", bHitCenter);
	TerraceMetrics.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("terracesBuilt", TerracesBuilt);
Report.SetNumberField("retainingWallsBuilt", RetainingWallsBuilt);
Report.SetArrayField("terraces", TerraceMetrics);

Log(f"Constructed {TerracesBuilt} cliffside outpost terraces with {RetainingWallsBuilt} terrain-anchored retaining walls.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
