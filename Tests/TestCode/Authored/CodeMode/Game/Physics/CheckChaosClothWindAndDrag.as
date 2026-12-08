/**
 * @version v1
 * @summary Audits Chaos Cloth aerodynamic wind velocity, drag, and lift coefficients to detect extreme cloth whipping or zero-drag solver jitter.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * check-chaos-cloth-wind-and-drag
 */
/**
 * @begin check-chaos-cloth-wind-and-drag
 * @summary Inspects Chaos Cloth aerodynamic model parameters across skeletal meshes to flag extreme wind speeds or unstable drag-lift ratios.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth wind and drag force audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCloth = 0;
int32 AnomalyCount = 0;
float32 MaxSafeWindSpeed = 3000.0f;
FJsonArray Anomalies;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		FChaosClothAerodynamicsConfig Aero = ChaosClothDebug::GetAerodynamicsConfig(Skel);
		if (!Aero.bHasActiveCloth)
		{
			continue;
		}

		AuditedCloth++;
		float32 WindSpeed = Aero.WindVelocity.Size();
		bool bExtremeWind = WindSpeed > MaxSafeWindSpeed;
		bool bInvalidDrag = Aero.DragCoefficient < 0.0f || Aero.DragCoefficient > 1.0f;
		bool bInvalidLift = Aero.LiftCoefficient < 0.0f || Aero.LiftCoefficient > 1.0f;
		bool bZeroAirDensity = Aero.AirDensity <= 0.0f;

		if (bExtremeWind || bInvalidDrag || bInvalidLift || bZeroAirDensity)
		{
			AnomalyCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("windSpeedCmPerSec", WindSpeed);
			Item.SetNumberField("dragCoefficient", Aero.DragCoefficient);
			Item.SetNumberField("liftCoefficient", Aero.LiftCoefficient);
			Item.SetNumberField("airDensity", Aero.AirDensity);
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedClothMeshes", AuditedCloth);
Report.SetNumberField("aeroAnomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

if (AnomalyCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth components with extreme wind velocity or invalid drag and lift coefficients.", AnomalyCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited aerodynamic wind and drag parameters across {} active Chaos Cloth meshes.", AuditedCloth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
