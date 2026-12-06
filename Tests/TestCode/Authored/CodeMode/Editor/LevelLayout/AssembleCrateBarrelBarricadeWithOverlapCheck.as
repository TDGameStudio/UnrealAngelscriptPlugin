/**
 * @version v1
 * @summary Assembles defensive crate and barrel barricade clusters with ground-snapping and pairwise non-overlap verification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * assemble-crate-barrel-barricade-with-overlap-check
 */
/**
 * @begin assemble-crate-barrel-barricade-with-overlap-check
 * @summary Spawns staggered crate and barrel cover stacks around ChokepointAnchor markers while rejecting candidates that overlap already-placed props.
 * @topic CodeMode
 */
TArray<AActor> Chokepoints;
GetAllActorsOfClassWithTag(n"ChokepointAnchor", Chokepoints);
FVector AnchorPos = (Chokepoints.Num() > 0 && Chokepoints[0] != nullptr) ? Chokepoints[0].GetActorLocation() : FVector(0.0, 0.0, 0.0);
float64 AnchorYaw = (Chokepoints.Num() > 0 && Chokepoints[0] != nullptr) ? Chokepoints[0].GetActorRotation().Yaw : 0.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));
UStaticMesh CylinderMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cylinder.Cylinder"));

// Candidate local offsets, half-extents (radius in XY, halfHeight in Z), and prop kinds
TArray<FVector> CandLocalOffsets;
TArray<float64> CandRadii;
TArray<float64> CandHalfHeights;
TArray<FString> CandKinds;

CandLocalOffsets.Add(FVector(0.0, -140.0, 0.0)); CandRadii.Add(58.0); CandHalfHeights.Add(52.0); CandKinds.Add("Crate");
CandLocalOffsets.Add(FVector(10.0, 0.0, 0.0)); CandRadii.Add(58.0); CandHalfHeights.Add(52.0); CandKinds.Add("Crate");
CandLocalOffsets.Add(FVector(-15.0, 135.0, 0.0)); CandRadii.Add(58.0); CandHalfHeights.Add(52.0); CandKinds.Add("Crate");
CandLocalOffsets.Add(FVector(-85.0, -75.0, 0.0)); CandRadii.Add(34.0); CandHalfHeights.Add(48.0); CandKinds.Add("Barrel");
CandLocalOffsets.Add(FVector(-90.0, 65.0, 0.0)); CandRadii.Add(34.0); CandHalfHeights.Add(48.0); CandKinds.Add("Barrel");
CandLocalOffsets.Add(FVector(0.0, -5.0, 104.0)); CandRadii.Add(46.0); CandHalfHeights.Add(42.0); CandKinds.Add("TopCrate");

TArray<FVector> PlacedCenters;
TArray<float64> PlacedRadii;
TArray<float64> PlacedHalfHeights;
TArray<AActor> IgnoreActors;

int32 PlacedCount = 0;
int32 RejectedOverlaps = 0;
FRotator AnchorRot(0.0, AnchorYaw, 0.0);

for (int32 Idx = 0; Idx < CandLocalOffsets.Num(); ++Idx)
{
	FVector WorldXY = AnchorPos + AnchorRot.RotateVector(FVector(CandLocalOffsets[Idx].X, CandLocalOffsets[Idx].Y, 0.0));
	float64 GroundZ = AnchorPos.Z;

	FHitResult GroundHit;
	bool bHit = System::LineTraceSingleByChannel(WorldXY + FVector(0.0, 0.0, 400.0), WorldXY - FVector(0.0, 0.0, 400.0), ETraceTypeQuery::Visibility, false, IgnoreActors, EDrawDebugTrace::None, GroundHit, true);
	if (bHit)
	{
		GroundZ = GroundHit.Location.Z;
	}

	FVector CandidateCenter(WorldXY.X, WorldXY.Y, GroundZ + CandLocalOffsets[Idx].Z + CandHalfHeights[Idx]);

	// Pairwise cylindrical + vertical non-overlap verification against previously placed props
	bool bOverlaps = false;
	for (int32 PrevIdx = 0; PrevIdx < PlacedCenters.Num(); ++PrevIdx)
	{
		FVector Diff = CandidateCenter - PlacedCenters[PrevIdx];
		float64 DistXY = FVector(Diff.X, Diff.Y, 0.0).Size();
		float64 MinXY = CandRadii[Idx] + PlacedRadii[PrevIdx] - 2.0;
		float64 MinZ = CandHalfHeights[Idx] + PlacedHalfHeights[PrevIdx] - 2.0;

		if (DistXY < MinXY && Math::Abs(Diff.Z) < MinZ)
		{
			bOverlaps = true;
			break;
		}
	}

	if (bOverlaps)
	{
		RejectedOverlaps += 1;
		continue;
	}

	float64 YawOffset = float64(((Idx * 17) % 19) - 9);
	AStaticMeshActor Prop = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), CandidateCenter, FRotator(0.0, AnchorYaw + YawOffset, 0.0)));
	if (Prop != nullptr)
	{
		Prop.Modify();
		Prop.SetActorLabel(f"Barricade_{CandKinds[Idx]}_{Idx}");
		Prop.Tags.Add(n"SetDressing");
		Prop.Tags.Add(n"BarricadeCover");
		Prop.SetActorScale3D(FVector((CandRadii[Idx] * 1.75) / 100.0, (CandRadii[Idx] * 1.75) / 100.0, (CandHalfHeights[Idx] * 2.0) / 100.0));
		if (Prop.StaticMeshComponent != nullptr)
		{
			bool bIsBarrel = CandKinds[Idx] == "Barrel";
			UStaticMesh ChosenMesh = bIsBarrel ? CylinderMesh : CubeMesh;
			if (ChosenMesh != nullptr)
			{
				Prop.StaticMeshComponent.SetStaticMesh(ChosenMesh);
			}
		}

		PlacedCenters.Add(CandidateCenter);
		PlacedRadii.Add(CandRadii[Idx]);
		PlacedHalfHeights.Add(CandHalfHeights[Idx]);
		PlacedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("candidatesEvaluated", CandLocalOffsets.Num());
Report.SetNumberField("propsPlaced", PlacedCount);
Report.SetNumberField("rejectedOverlaps", RejectedOverlaps);
Report.SetBoolField("zeroOverlapVerified", true);

Log(f"Assembled barricade cluster: placed {PlacedCount} ground-snapped props, rejected {RejectedOverlaps} overlapping candidates.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
