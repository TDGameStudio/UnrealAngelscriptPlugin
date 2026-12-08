/**
 * @version v1
 * @summary Detects unstable Water Buoyancy bobbing oscillation caused by under-damped drag coefficients or excessive buoyant force-to-mass ratios.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterBuoyancy
 *
 * detect-buoyancy-oscillation-and-drag-damping-instability
 */
/**
 * @begin detect-buoyancy-oscillation-and-drag-damping-instability
 * @summary Evaluates UBuoyancyComponent damping, buoyancy coefficient, and vertical velocity oscillation amplitude on floating physics bodies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for buoyancy oscillation stability audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 FloatingCount = 0;
int32 UnstableCount = 0;
FJsonArray UnstableActors;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UBuoyancyComponent> BuoyComps;
	Actor.GetComponentsByClass(BuoyComps);
	for (int32 CompIdx = 0; CompIdx < BuoyComps.Num(); ++CompIdx)
	{
		UBuoyancyComponent Buoy = BuoyComps[CompIdx];
		if (Buoy == nullptr)
		{
			continue;
		}

		FWaterBuoyancyStabilityMetrics Metrics = WaterBuoyancyDebug::GetStabilityMetrics(Buoy);
		if (!Metrics.bIsInWaterBody)
		{
			continue;
		}

		FloatingCount++;
		bool bUnderDamped = Metrics.BuoyancyDamp < 100.0f || Metrics.AngularDragCoefficient < 0.05f;
		bool bViolentBobbing = FMath::Abs(Metrics.VerticalVelocityCmPerSec) > 400.0f;
		bool bExtremeForceCoeff = Metrics.BuoyancyCoefficient > 2.5f;

		if (bUnderDamped || bViolentBobbing || bExtremeForceCoeff)
		{
			UnstableCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("buoyancyCoefficient", Metrics.BuoyancyCoefficient);
			Item.SetNumberField("buoyancyDamp", Metrics.BuoyancyDamp);
			Item.SetNumberField("angularDrag", Metrics.AngularDragCoefficient);
			Item.SetNumberField("verticalVelocityCmPerSec", Metrics.VerticalVelocityCmPerSec);
			UnstableActors.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("floatingActors", FloatingCount);
Report.SetNumberField("unstableBuoyancyCount", UnstableCount);
Report.SetArrayField("unstableActors", UnstableActors);

if (UnstableCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} floating actors with under-damped buoyancy or violent vertical bobbing.", UnstableCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} floating buoyant actors exhibit stable damping and vertical velocity.", FloatingCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
