/**
 * @version v1
 * @summary Builds stepped cliffside outpost terraces with deep retaining walls grounded to sloped terrain via downward line traces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * create-cliffside-outpost-terraces
 */
/**
 * @begin create-cliffside-outpost-terraces
 * @summary Samples cliff terrain elevations at progressive horizontal offsets and spawns anchored terrace decks with skirt foundations extending into the slope.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

FVector OutpostAnchor(0.0, 0.0, 1200.0);
int32 TerraceCount = 4;
float64 TerraceDepthXCm = 520.0;
float64 TerraceWidthYCm = 900.0;
float64 FoundationEmbedCm = 240.0;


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
	bool bHitCenter = World.LineTraceSingleByChannel(CenterHit, FVector(CenterX, OutpostAnchor.Y, TraceTopZ), FVector(CenterX, OutpostAnchor.Y, TraceBottomZ), ECollisionChannel::ECC_Visibility);

	// Fallback synthetic cliff grade if no landscape exists in empty map
	float64 DeckTopZ = bHitCenter ? (CenterHit.Location.Z + 60.0) : (OutpostAnchor.Z - float64(TIdx) * 260.0);

	// Probe downhill outer lip to compute required retaining wall depth
	float64 OuterLipX = CenterX + (TerraceDepthXCm * 0.48);
	FHitResult LipHit;
	bool bHitLip = World.LineTraceSingleByChannel(LipHit, FVector(OuterLipX, OutpostAnchor.Y, TraceTopZ), FVector(OuterLipX, OutpostAnchor.Y, TraceBottomZ), ECollisionChannel::ECC_Visibility);
	float64 LipGroundZ = bHitLip ? LipHit.Location.Z : (DeckTopZ - 320.0);
	float64 FoundationHeightCm = FMath::Max(160.0, (DeckTopZ - LipGroundZ) + FoundationEmbedCm);

	// Spawn terrace floor deck
	AStaticMeshActor Deck = SpawnActor(AStaticMeshActor::StaticClass(), FVector(CenterX, OutpostAnchor.Y, DeckTopZ - 18.0), FRotator::ZeroRotator);
	if (Deck != nullptr)
	{
		Deck.Modify();
		Deck.Tags.Add(FName(FString::Format("CliffOutpost_TerraceDeck_{}", TIdx)));
		Deck.Tags.Add(FName("GreyboxCliffOutpost"));
		Deck.SetActorScale3D(FVector(TerraceDepthXCm / 100.0, TerraceWidthYCm / 100.0, 0.36));
		TerracesBuilt += 1;
	}

	// Spawn downhill retaining wall extending below the terrain surface
	AStaticMeshActor RetainingWall = SpawnActor(AStaticMeshActor::StaticClass(), FVector(OuterLipX, OutpostAnchor.Y, DeckTopZ - (FoundationHeightCm * 0.5)), FRotator::ZeroRotator);
	if (RetainingWall != nullptr)
	{
		RetainingWall.Modify();
		RetainingWall.Tags.Add(FName(FString::Format("CliffOutpost_RetainingWall_{}", TIdx)));
		RetainingWall.Tags.Add(FName("GreyboxCliffOutpost"));
		RetainingWall.SetActorScale3D(FVector(0.65, TerraceWidthYCm / 100.0, FoundationHeightCm / 100.0));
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

UE_LOGFMT(LogAngelscript, Log, "Constructed {} cliffside outpost terraces with {} terrain-anchored retaining walls.", TerracesBuilt, RetainingWallsBuilt);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
