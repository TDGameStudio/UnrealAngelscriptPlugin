/**
 * @version v1
 * @summary Sweeps left, right, and rear dismount offsets around active vehicles to detect blocked exit positions that would trap players in geometry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:CollisionTrace
 *
 * verify-vehicle-exit-clearance-safety
 */
/**
 * @begin verify-vehicle-exit-clearance-safety
 * @summary Runs capsule clearance sweeps at candidate dismount spots around every Vehicle-tagged actor to flag vehicles with zero unobstructed exit points.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle exit clearance sweep audit.");
}

const float32 SideExitOffsetCm = 180.0f;
const float32 RearExitOffsetCm = 240.0f;
const float32 ExitCapsuleRadiusCm = 34.0f;
const float32 ExitCapsuleHalfHeightCm = 88.0f;

TArray<AActor> Vehicles;
GetAllActorsOfClassWithTag(FName("Vehicle"), Vehicles);

FJsonArray TrappedVehicles;
int32 AuditedVehicles = 0;

for (int32 i = 0; i < Vehicles.Num(); ++i)
{
	AActor Vehicle = Vehicles[i];
	if (Vehicle == nullptr)
	{
		continue;
	}

	AuditedVehicles += 1;
	FVector Origin = Vehicle.GetActorLocation() + FVector(0.0, 0.0, ExitCapsuleHalfHeightCm + 15.0);
	FRotator VehicleRot = Vehicle.GetActorRotation();
	FVector ForwardVec = VehicleRot.GetForwardVector();
	FVector RightVec = VehicleRot.GetRightVector();

	TArray<FVector> ExitCandidates;
	ExitCandidates.Add(Origin - RightVec * SideExitOffsetCm);
	ExitCandidates.Add(Origin + RightVec * SideExitOffsetCm);
	ExitCandidates.Add(Origin - ForwardVec * RearExitOffsetCm);

	int32 ClearExitCount = 0;
	FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(ExitCapsuleRadiusCm, ExitCapsuleHalfHeightCm);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Vehicle);

	for (int32 e = 0; e < ExitCandidates.Num(); ++e)
	{
		FHitResult Hit;
		FVector StartPt = ExitCandidates[e] + FVector(0.0, 0.0, 20.0);
		FVector EndPt = ExitCandidates[e] - FVector(0.0, 0.0, 10.0);
		bool bBlocked = World.SweepSingleByChannel(Hit, StartPt, EndPt, FQuat::Identity, ECollisionChannel::ECC_Pawn, CapsuleShape, Params);
		if (!bBlocked)
		{
			ClearExitCount += 1;
		}
	}

	if (ClearExitCount == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("vehicle", Vehicle.GetActorNameOrLabel());
		Entry.SetNumberField("candidateExitsTested", ExitCandidates.Num());
		Entry.SetNumberField("clearExitCount", ClearExitCount);
		Entry.SetNumberField("locX", Origin.X);
		Entry.SetNumberField("locY", Origin.Y);
		Entry.SetNumberField("locZ", Origin.Z);
		TrappedVehicles.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("trappedVehicleCount", TrappedVehicles.Num());
Report.SetArrayField("trappedVehicles", TrappedVehicles);

if (TrappedVehicles.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle exit clearance audit found {} vehicles with all candidate dismount spots obstructed.", TrappedVehicles.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle exit clearance sweep audit passed across {} vehicles.", AuditedVehicles);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
