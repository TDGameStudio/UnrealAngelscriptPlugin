/**
 * @version v1
 * @summary Blocks out warehouse pallet shelving aisles with forklift turning clearance and a raised rear loading bay.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * blockout-warehouse-shelving-aisles-and-loading-bay
 */
/**
 * @begin blockout-warehouse-shelving-aisles-and-loading-bay
 * @summary Lays out parallel multi-tier warehouse racking rows split by a central cross-aisle and appends an elevated loading dock platform.
 * @topic CodeMode
 */
FVector WarehouseOrigin(0.0, 0.0, 0.0);
int32 AisleRowCount = 4;
int32 BaysPerHalfRow = 4;
float64 RackDepthCm = 120.0;
float64 BayLengthCm = 280.0;
float64 ForkliftAisleWidthCm = 360.0;
float64 CrossAisleWidthCm = 420.0;
float64 RackHeightCm = 480.0;
int32 ShelfTiers = 3;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 RackUnitsSpawned = 0;
int32 ShelfSlabsSpawned = 0;
float64 RowPitchY = RackDepthCm + ForkliftAisleWidthCm;
float64 TotalRowSpanY = float64(AisleRowCount - 1) * RowPitchY;

for (int32 RowIdx = 0; RowIdx < AisleRowCount; ++RowIdx)
{
	float64 RowY = (-TotalRowSpanY * 0.5) + (float64(RowIdx) * RowPitchY);

	for (int32 HalfSide = 0; HalfSide < 2; ++HalfSide)
	{
		float64 SignX = HalfSide == 0 ? -1.0 : 1.0;
		for (int32 BayIdx = 0; BayIdx < BaysPerHalfRow; ++BayIdx)
		{
			float64 BayCenterX = SignX * ((CrossAisleWidthCm * 0.5) + ((float64(BayIdx) + 0.5) * BayLengthCm));

			// Spawn shelf tiers for this bay
			for (int32 Tier = 0; Tier < ShelfTiers; ++Tier)
			{
				float64 ShelfZ = 110.0 + (float64(Tier) * ((RackHeightCm - 140.0) / float64(Math::Max(1, ShelfTiers - 1))));
				FVector ShelfPos = WarehouseOrigin + FVector(BayCenterX, RowY, ShelfZ);
				AStaticMeshActor Shelf = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), ShelfPos, FRotator::ZeroRotator));
				if (Shelf != nullptr)
				{
					Shelf.Modify();
					Shelf.SetActorLabel(f"Warehouse_RackR{RowIdx}_S{HalfSide}_B{BayIdx}_T{Tier}");
					Shelf.Tags.Add(n"GreyboxWarehouseRack");
					Shelf.SetActorScale3D(FVector((BayLengthCm - 16.0) / 100.0, RackDepthCm / 100.0, 0.14));
					if (Shelf.StaticMeshComponent != nullptr && CubeMesh != nullptr)
					{
						Shelf.StaticMeshComponent.SetStaticMesh(CubeMesh);
					}
					ShelfSlabsSpawned += 1;
				}
			}

			// Spawn upright frame at outer edge of bay
			FVector UprightPos = WarehouseOrigin + FVector(BayCenterX + (SignX * BayLengthCm * 0.48), RowY, RackHeightCm * 0.5);
			AStaticMeshActor Upright = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), UprightPos, FRotator::ZeroRotator));
			if (Upright != nullptr)
			{
				Upright.Modify();
				Upright.SetActorLabel(f"Warehouse_Upright_R{RowIdx}_S{HalfSide}_B{BayIdx}");
				Upright.Tags.Add(n"GreyboxWarehouseRack");
				Upright.SetActorScale3D(FVector(0.16, RackDepthCm / 100.0, RackHeightCm / 100.0));
				if (Upright.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Upright.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				RackUnitsSpawned += 1;
			}
		}
	}
}

// Raised rear loading bay dock apron
float64 DockOffsetY = (TotalRowSpanY * 0.5) + ForkliftAisleWidthCm + 320.0;
float64 DockWidthX = (float64(BaysPerHalfRow) * BayLengthCm * 2.0) + CrossAisleWidthCm;
AStaticMeshActor LoadingDock = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), WarehouseOrigin + FVector(0.0, DockOffsetY, 60.0), FRotator::ZeroRotator));
if (LoadingDock != nullptr)
{
	LoadingDock.Modify();
	LoadingDock.SetActorLabel("Warehouse_LoadingBayPlatform");
	LoadingDock.Tags.Add(n"GreyboxLoadingBay");
	LoadingDock.SetActorScale3D(FVector(DockWidthX / 100.0, 5.4, 1.2));
	if (LoadingDock.StaticMeshComponent != nullptr && CubeMesh != nullptr)
	{
		LoadingDock.StaticMeshComponent.SetStaticMesh(CubeMesh);
	}
}

FJsonObject Report;
Report.SetNumberField("aisleRowCount", AisleRowCount);
Report.SetNumberField("forkliftAisleWidthCm", ForkliftAisleWidthCm);
Report.SetNumberField("rackUprightsSpawned", RackUnitsSpawned);
Report.SetNumberField("shelfSlabsSpawned", ShelfSlabsSpawned);
Report.SetBoolField("loadingDockSpawned", LoadingDock != nullptr);

Log(f"Blocked out warehouse with {AisleRowCount} racking rows ({ShelfSlabsSpawned} shelves, {RackUnitsSpawned} uprights) and raised loading bay.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
