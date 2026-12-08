/**
 * @version v1
 * @summary Assembles defensive crate and barrel barricade clusters with ground-snapping and pairwise non-overlap verification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * create-crate-barrel-barricade-checked
 */
/**
 * @begin create-crate-barrel-barricade-checked
 * @summary Spawns staggered crate and barrel cover stacks around ChokepointAnchor markers while rejecting candidates that overlap already-placed props.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> Chokepoints;
GetAllActorsOfClassWithTag(FName("ChokepointAnchor"), Chokepoints);
FVector AnchorPos = (Chokepoints.Num() > 0 && Chokepoints[0] != nullptr) ? Chokepoints[0].GetActorLocation() : FVector(0.0, 0.0, 0.0);
float64 AnchorYaw = (Chokepoints.Num() > 0 && Chokepoints[0] != nullptr) ? Chokepoints[0].GetActorRotation().Yaw : 0.0;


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
	bool bHit = World.LineTraceSingleByChannel(GroundHit, WorldXY + FVector(0.0, 0.0, 400.0), WorldXY - FVector(0.0, 0.0, 400.0), ECollisionChannel::ECC_Visibility);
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

		if (DistXY < MinXY && FMath::Abs(Diff.Z) < MinZ)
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
	AStaticMeshActor Prop = SpawnActor(AStaticMeshActor::StaticClass(), CandidateCenter, FRotator(0.0, AnchorYaw + YawOffset, 0.0));
	if (Prop != nullptr)
	{
		Prop.Modify();
		Prop.Tags.Add(FName(FString::Format("Barricade_{}_{}", CandKinds[Idx], Idx)));
		Prop.Tags.Add(FName("SetDressing"));
		Prop.Tags.Add(FName("BarricadeCover"));
		Prop.SetActorScale3D(FVector((CandRadii[Idx] * 1.75) / 100.0, (CandRadii[Idx] * 1.75) / 100.0, (CandHalfHeights[Idx] * 2.0) / 100.0));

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

UE_LOGFMT(LogAngelscript, Log, "Assembled barricade cluster: placed {} ground-snapped props, rejected {} overlapping candidates.", PlacedCount, RejectedOverlaps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
