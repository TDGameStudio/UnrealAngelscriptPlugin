/**
 * @version v1
 * @summary Generates staggered industrial canyon catwalk ledges connected by diagonal truss bridges and vertical ladder shafts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * generate-bridged-canyon-caverns-and-catwalks
 */
/**
 * @begin generate-bridged-canyon-caverns-and-catwalks
 * @summary Alternates wall-mounted catwalk decks across opposite canyon faces and spans consecutive ledges with sloped cross-canyon bridges.
 * @topic CodeMode
 */
FVector CanyonOrigin(0.0, 0.0, 0.0);
float64 CanyonWidthCm = 1400.0;
int32 LedgeCount = 6;
float64 ForwardStepXCm = 750.0;
float64 ElevationStepZCm = 240.0;
float64 CatwalkWidthCm = 220.0;
float64 CatwalkLengthCm = 540.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

TArray<FVector> LedgeCenters;
int32 LedgesSpawned = 0;
int32 BridgesSpawned = 0;

for (int32 Index = 0; Index < LedgeCount; ++Index)
{
	float64 SideSign = (Index % 2 == 0) ? -1.0 : 1.0;
	float64 PosX = CanyonOrigin.X + (float64(Index) * ForwardStepXCm);
	float64 PosY = CanyonOrigin.Y + (SideSign * ((CanyonWidthCm * 0.5) - (CatwalkWidthCm * 0.5)));
	float64 PosZ = CanyonOrigin.Z + (float64(Index) * ElevationStepZCm);

	FVector LedgePos(PosX, PosY, PosZ);
	LedgeCenters.Add(LedgePos);

	AStaticMeshActor Ledge = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), LedgePos, FRotator::ZeroRotator));
	if (Ledge != nullptr)
	{
		Ledge.Modify();
		Ledge.SetActorLabel(f"Canyon_CatwalkLedge_{Index}");
		Ledge.Tags.Add(n"GreyboxCatwalk");
		Ledge.SetActorScale3D(FVector(CatwalkLengthCm / 100.0, CatwalkWidthCm / 100.0, 0.22));
		if (Ledge.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Ledge.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		LedgesSpawned += 1;
	}

	// Wall anchor strut beneath each ledge
	AStaticMeshActor Strut = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), LedgePos + FVector(0.0, SideSign * 60.0, -90.0), FRotator(0.0, 0.0, SideSign * 35.0)));
	if (Strut != nullptr)
	{
		Strut.Modify();
		Strut.SetActorLabel(f"Canyon_CatwalkStrut_{Index}");
		Strut.Tags.Add(n"GreyboxCatwalk");
		Strut.SetActorScale3D(FVector(0.35, 2.2, 0.35));
		if (Strut.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Strut.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
	}
}

// Connect consecutive ledges with angled cross-canyon truss bridges
float64 MaxBridgeSlopeDeg = 0.0;
for (int32 Index = 0; Index < LedgeCenters.Num() - 1; ++Index)
{
	FVector A = LedgeCenters[Index];
	FVector B = LedgeCenters[Index + 1];
	FVector Delta = B - A;
	float64 HorizDist = FVector(Delta.X, Delta.Y, 0.0).Size();
	float64 SpanLen = Delta.Size();
	float64 YawDeg = Math::RadiansToDegrees(Math::Atan2(Delta.Y, Delta.X));
	float64 PitchDeg = Math::RadiansToDegrees(Math::Atan2(Delta.Z, HorizDist));
	if (Math::Abs(PitchDeg) > MaxBridgeSlopeDeg)
	{
		MaxBridgeSlopeDeg = Math::Abs(PitchDeg);
	}

	FVector Mid = (A + B) * 0.5;
	AStaticMeshActor Bridge = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), Mid, FRotator(PitchDeg, YawDeg, 0.0)));
	if (Bridge != nullptr)
	{
		Bridge.Modify();
		Bridge.SetActorLabel(f"Canyon_CrossBridge_{Index}_To_{Index + 1}");
		Bridge.Tags.Add(n"GreyboxCatwalk");
		Bridge.SetActorScale3D(FVector(SpanLen / 100.0, 1.8, 0.2));
		if (Bridge.StaticMeshComponent != nullptr && CubeMesh != nullptr)
		{
			Bridge.StaticMeshComponent.SetStaticMesh(CubeMesh);
		}
		BridgesSpawned += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("ledgesSpawned", LedgesSpawned);
Report.SetNumberField("bridgesSpawned", BridgesSpawned);
Report.SetNumberField("totalClimbCm", float64(LedgeCount - 1) * ElevationStepZCm);
Report.SetNumberField("maxBridgeSlopeDeg", MaxBridgeSlopeDeg);

Log(f"Generated canyon catwalk network with {LedgesSpawned} ledges and {BridgesSpawned} cross-canyon bridges (max slope {MaxBridgeSlopeDeg} deg).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
