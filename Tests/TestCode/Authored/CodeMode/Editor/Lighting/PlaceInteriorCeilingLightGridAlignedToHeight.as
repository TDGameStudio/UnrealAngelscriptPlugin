/**
 * @version v1
 * @summary Traces room ceiling height and places a flush interior grid of recessed ceiling light fixtures and rect lights.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * place-interior-ceiling-light-grid-aligned-to-height
 */
/**
 * @begin place-interior-ceiling-light-grid-aligned-to-height
 * @summary Measures ceiling elevation above a RoomFloorBounds actor via upward line traces and spawns a uniform grid of flush panel fixtures and downward rect lights.
 * @topic CodeMode
 */
TArray<AActor> RoomFloors;
GetAllActorsOfClassWithTag(n"RoomFloorBounds", RoomFloors);

FVector FloorCenter(0.0, 0.0, 0.0);
FVector FloorExtent(600.0, 800.0, 15.0);
if (RoomFloors.Num() > 0 && RoomFloors[0] != nullptr)
{
	RoomFloors[0].GetActorBounds(true, FloorCenter, FloorExtent);
}

float64 GridSpacingCm = 420.0;
float64 WallMarginCm = 160.0;
float64 FallbackCeilingHeightCm = 380.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

float64 UsableX = Math::Max(100.0, (FloorExtent.X * 2.0) - (WallMarginCm * 2.0));
float64 UsableY = Math::Max(100.0, (FloorExtent.Y * 2.0) - (WallMarginCm * 2.0));
int32 ColsX = Math::Max(1, int32(Math::Floor(UsableX / GridSpacingCm)) + 1);
int32 RowsY = Math::Max(1, int32(Math::Floor(UsableY / GridSpacingCm)) + 1);

int32 FixturesSpawned = 0;
int32 TraceMeasuredCount = 0;
float64 SumCeilingZ = 0.0;
TArray<AActor> IgnoreActors;

for (int32 CX = 0; CX < ColsX; ++CX)
{
	float64 FracX = ColsX == 1 ? 0.5 : (float64(CX) / float64(ColsX - 1));
	float64 PosX = (FloorCenter.X - (UsableX * 0.5)) + (FracX * UsableX);

	for (int32 RY = 0; RY < RowsY; ++RY)
	{
		float64 FracY = RowsY == 1 ? 0.5 : (float64(RY) / float64(RowsY - 1));
		float64 PosY = (FloorCenter.Y - (UsableY * 0.5)) + (FracY * UsableY);

		FVector TraceStart(PosX, PosY, FloorCenter.Z + FloorExtent.Z + 30.0);
		FVector TraceEnd = TraceStart + FVector(0.0, 0.0, 1200.0);

		FHitResult CeilHit;
		bool bHitCeil = System::LineTraceSingleByChannel(TraceStart, TraceEnd, ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, CeilHit, true);
		float64 CeilingZ = bHitCeil ? CeilHit.Location.Z : (FloorCenter.Z + FallbackCeilingHeightCm);
		if (bHitCeil) TraceMeasuredCount += 1;
		SumCeilingZ += CeilingZ;

		// Flush recessed light panel housing
		AStaticMeshActor Housing = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(PosX, PosY, CeilingZ - 5.0), FRotator::ZeroRotator));
		if (Housing != nullptr)
		{
			Housing.Modify();
			Housing.SetActorLabel(f"CeilingGrid_Fixture_{CX}_{RY}");
			Housing.Tags.Add(n"SetDressing");
			Housing.Tags.Add(n"InteriorCeilingLight");
			Housing.SetActorScale3D(FVector(1.2, 0.45, 0.08));
			if (Housing.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Housing.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
		}

		// Downward-facing RectLight mounted just below the housing
		ARectLight PanelLight = Cast<ARectLight>(Actor::SpawnActor(ARectLight::StaticClass(), FVector(PosX, PosY, CeilingZ - 14.0), FRotator(-90.0, 0.0, 0.0)));
		if (PanelLight != nullptr)
		{
			PanelLight.Modify();
			PanelLight.SetActorLabel(f"CeilingGrid_RectLight_{CX}_{RY}");
			PanelLight.Tags.Add(n"InteriorCeilingLight");
			if (PanelLight.RectLightComponent != nullptr)
			{
				PanelLight.RectLightComponent.SetIntensity(2200.0);
				PanelLight.RectLightComponent.SetSourceWidth(115.0);
				PanelLight.RectLightComponent.SetSourceHeight(40.0);
				PanelLight.RectLightComponent.SetAttenuationRadius(750.0);
				PanelLight.RectLightComponent.SetLightColor(FLinearColor(0.95, 0.97, 1.0, 1.0));
			}
			FixturesSpawned += 1;
		}
	}
}

float64 AvgCeilingZ = FixturesSpawned > 0 ? (SumCeilingZ / float64(FixturesSpawned)) : FallbackCeilingHeightCm;

FJsonObject Report;
Report.SetNumberField("gridCols", ColsX);
Report.SetNumberField("gridRows", RowsY);
Report.SetNumberField("fixturesSpawned", FixturesSpawned);
Report.SetNumberField("traceMeasuredCeilings", TraceMeasuredCount);
Report.SetNumberField("averageCeilingZ", AvgCeilingZ);

Log(f"Placed {ColsX}x{RowsY} ceiling light grid ({FixturesSpawned} fixtures) aligned to avg ceiling Z={AvgCeilingZ} cm.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
