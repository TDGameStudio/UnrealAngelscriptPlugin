/**
 * @version v1
 * @summary Builds a multi-deck parking garage greybox with structural column bays, perimeter barriers, and inter-deck vehicle ramps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * build-multi-deck-parking-garage-pillars-and-ramps
 */
/**
 * @begin build-multi-deck-parking-garage-pillars-and-ramps
 * @summary Spawns stacked concrete parking decks with grid-aligned support columns, perimeter curbs, and sloped vehicle access ramps between levels.
 * @topic CodeMode
 */
FVector GarageOrigin(0.0, 0.0, 0.0);
int32 DeckCount = 3;
float64 DeckHeightCm = 340.0;
float64 DeckLengthXCm = 3200.0;
float64 DeckWidthYCm = 2000.0;
int32 PillarColsX = 5;
int32 PillarRowsY = 3;
float64 RampWidthCm = 460.0;
float64 RampRunCm = 1350.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 DeckSlabs = 0;
int32 PillarsSpawned = 0;
int32 RampsSpawned = 0;
int32 BarriersSpawned = 0;

for (int32 DeckIdx = 0; DeckIdx < DeckCount; ++DeckIdx)
{
	float64 DeckZ = float64(DeckIdx) * DeckHeightCm;

	// Deck floor slab
	AStaticMeshActor FloorSlab = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), GarageOrigin + FVector(0.0, 0.0, DeckZ - 15.0), FRotator::ZeroRotator));
	if (FloorSlab != nullptr)
	{
		FloorSlab.Modify();
		FloorSlab.SetActorLabel(f"ParkingGarage_Deck_{DeckIdx}");
		FloorSlab.Tags.Add(n"GreyboxParkingGarage");
		FloorSlab.SetActorScale3D(FVector(DeckLengthXCm / 100.0, DeckWidthYCm / 100.0, 0.3));
		if (FloorSlab.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			FloorSlab.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		DeckSlabs += 1;
	}

	// Perimeter low safety concrete barriers on North and South edges
	for (int32 Side = 0; Side < 2; ++Side)
	{
		float64 EdgeY = (Side == 0 ? -1.0 : 1.0) * (DeckWidthYCm * 0.5 - 20.0);
		AStaticMeshActor Barrier = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), GarageOrigin + FVector(0.0, EdgeY, DeckZ + 55.0), FRotator::ZeroRotator));
		if (Barrier != nullptr)
		{
			Barrier.Modify();
			Barrier.SetActorLabel(f"ParkingGarage_Deck{DeckIdx}_Barrier_{Side}");
			Barrier.Tags.Add(n"GreyboxParkingGarage");
			Barrier.SetActorScale3D(FVector(DeckLengthXCm / 100.0, 0.35, 1.1));
			if (Barrier.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Barrier.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
			BarriersSpawned += 1;
		}
	}

	if (DeckIdx + 1 >= DeckCount)
	{
		continue;
	}

	// Structural column grid supporting the deck above
	float64 UsableX = DeckLengthXCm - 400.0;
	float64 UsableY = DeckWidthYCm - 400.0;
	for (int32 CX = 0; CX < PillarColsX; ++CX)
	{
		float64 PosX = (-UsableX * 0.5) + (float64(CX) * (UsableX / float64(PillarColsX - 1)));
		for (int32 RY = 0; RY < PillarRowsY; ++RY)
		{
			float64 PosY = (-UsableY * 0.5) + (float64(RY) * (UsableY / float64(PillarRowsY - 1)));
			AStaticMeshActor Col = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), GarageOrigin + FVector(PosX, PosY, DeckZ + DeckHeightCm * 0.5), FRotator::ZeroRotator));
			if (Col != nullptr)
			{
				Col.Modify();
				Col.SetActorLabel(f"ParkingGarage_Deck{DeckIdx}_Col_{CX}_{RY}");
				Col.Tags.Add(n"GreyboxParkingGarage");
				Col.SetActorScale3D(FVector(0.65, 0.65, DeckHeightCm / 100.0));
				if (Col.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Col.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				PillarsSpawned += 1;
			}
		}
	}

	// Switchback vehicle ramp connecting DeckIdx to DeckIdx + 1
	float64 RampPitchDeg = Math::RadiansToDegrees(Math::Atan2(DeckHeightCm, RampRunCm));
	float64 RampLenCm = Math::Sqrt((DeckHeightCm * DeckHeightCm) + (RampRunCm * RampRunCm));
	float64 RampSideY = (DeckIdx % 2 == 0) ? (DeckWidthYCm * 0.5 + RampWidthCm * 0.55) : -(DeckWidthYCm * 0.5 + RampWidthCm * 0.55);
	float64 RampYawDeg = (DeckIdx % 2 == 0) ? 0.0 : 180.0;

	AStaticMeshActor Ramp = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), GarageOrigin + FVector(0.0, RampSideY, DeckZ + DeckHeightCm * 0.5), FRotator(RampPitchDeg, RampYawDeg, 0.0)));
	if (Ramp != nullptr)
	{
		Ramp.Modify();
		Ramp.SetActorLabel(f"ParkingGarage_Ramp_{DeckIdx}_To_{DeckIdx + 1}");
		Ramp.Tags.Add(n"GreyboxParkingGarage");
		Ramp.SetActorScale3D(FVector(RampLenCm / 100.0, RampWidthCm / 100.0, 0.28));
		if (Ramp.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Ramp.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		RampsSpawned += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("deckCount", DeckSlabs);
Report.SetNumberField("pillarsSpawned", PillarsSpawned);
Report.SetNumberField("rampsSpawned", RampsSpawned);
Report.SetNumberField("barriersSpawned", BarriersSpawned);
Report.SetNumberField("rampSlopeDeg", Math::RadiansToDegrees(Math::Atan2(DeckHeightCm, RampRunCm)));

Log(f"Built {DeckSlabs}-deck parking garage with {PillarsSpawned} pillars, {RampsSpawned} vehicle ramps, and {BarriersSpawned} barriers.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
