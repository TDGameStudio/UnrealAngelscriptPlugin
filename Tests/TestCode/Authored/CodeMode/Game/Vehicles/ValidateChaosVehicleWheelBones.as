/**
 * @version v1
 * @summary Audits Chaos Vehicle wheel radii and suspension drop limits against wheel bone heights to detect floating tires or sunken hubs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * validate-chaos-vehicle-wheel-bones
 */
/**
 * @begin validate-chaos-vehicle-wheel-bones
 * @summary Compares UChaosVehicleWheel radius, suspension max drop/raise, and skeletal wheel bone Z-offsets to flag geometry mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle wheel radius and bone alignment audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 MismatchedWheels = 0;
float32 ToleranceCm = 12.0f;
FJsonArray Mismatches;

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
		TArray<FChaosWheelGeometryAudit> WheelAudits;
		ChaosVehicleDebug::AuditWheelBoneAlignment(Veh, WheelAudits);

		for (int32 W = 0; W < WheelAudits.Num(); ++W)
		{
			FChaosWheelGeometryAudit Audit = WheelAudits[W];
			float32 RadiusDelta = FMath::Abs(Audit.ConfiguredWheelRadius - Audit.BoneHeightAboveGroundRef);
			bool bInvalidRadius = Audit.ConfiguredWheelRadius <= 1.0f;
			bool bInvalidDrop = Audit.SuspensionMaxDrop < 0.0f || Audit.SuspensionMaxRaise < 0.0f;

			if (bInvalidRadius || bInvalidDrop || RadiusDelta > ToleranceCm)
			{
				MismatchedWheels++;
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("boneName", Audit.WheelBoneName);
				Item.SetNumberField("configuredRadiusCm", Audit.ConfiguredWheelRadius);
				Item.SetNumberField("boneHeightRefCm", Audit.BoneHeightAboveGroundRef);
				Item.SetNumberField("radiusDeltaCm", RadiusDelta);
				Mismatches.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("mismatchedWheels", MismatchedWheels);
Report.SetArrayField("mismatches", Mismatches);

if (MismatchedWheels > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Vehicle wheels with radius-to-bone alignment deltas exceeding {} cm.", MismatchedWheels, ToleranceCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified wheel radius and bone alignment cleanly across {} Chaos Vehicles.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
