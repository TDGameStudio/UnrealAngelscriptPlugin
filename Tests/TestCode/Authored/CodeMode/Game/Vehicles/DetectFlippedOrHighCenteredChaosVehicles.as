/**
 * @version v1
 * @summary Detects overturned, rolled, or high-centered Chaos Vehicles whose chassis up-vector or wheel contact state prevents normal driving recovery.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * detect-flipped-or-high-centered-chaos-vehicles
 */
/**
 * @begin detect-flipped-or-high-centered-chaos-vehicles
 * @summary Evaluates chassis up-vector dot product, ground wheel contacts, and linear speed on Chaos Vehicles to flag immobilized flipped vehicles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for flipped Chaos Vehicle detection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 FlippedCount = 0;
int32 HighCenteredCount = 0;
FJsonArray Immobilized;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UChaosWheeledVehicleMovementComponent> VehicleComps;
	Actor.GetComponentsByClass(VehicleComps);
	for (int32 CompIdx = 0; CompIdx < VehicleComps.Num(); ++CompIdx)
	{
		UChaosWheeledVehicleMovementComponent Veh = VehicleComps[CompIdx];
		if (Veh == nullptr)
		{
			continue;
		}

		AuditedVehicles++;
		FVector UpVec = Actor.GetActorUpVector();
		float32 UpDotZ = UpVec.Z;
		FChaosVehicleOrientationHealth Health = ChaosVehicleDebug::GetOrientationHealth(Veh);

		bool bFlipped = UpDotZ < 0.25f;
		bool bHighCentered = !bFlipped && Health.GroundedWheelCount == 0 && Health.ChassisSpeedCmPerSec < 25.0f;

		if (bFlipped)
		{
			FlippedCount++;
		}
		if (bHighCentered)
		{
			HighCenteredCount++;
		}

		if (bFlipped || bHighCentered)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("upDotWorldZ", UpDotZ);
			Item.SetNumberField("groundedWheels", Health.GroundedWheelCount);
			Item.SetNumberField("chassisSpeedCmPerSec", Health.ChassisSpeedCmPerSec);
			Item.SetBoolField("flipped", bFlipped);
			Item.SetBoolField("highCentered", bHighCentered);
			Immobilized.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("flippedCount", FlippedCount);
Report.SetNumberField("highCenteredCount", HighCenteredCount);
Report.SetArrayField("immobilizedVehicles", Immobilized);

if (Immobilized.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} immobilized Chaos Vehicles (flipped={}, highCentered={}).", Immobilized.Num(), FlippedCount, HighCenteredCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Chaos Vehicles are upright and grounded cleanly.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
