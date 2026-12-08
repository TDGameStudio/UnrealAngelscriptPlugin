/**
 * @version v1
 * @summary Audits Chaos GeometryCollection components for aggressive or disabled sleep and removal thresholds that keep micro-debris awake indefinitely.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * check-geom-collection-sleep-thresholds
 */
/**
 * @begin check-geom-collection-sleep-thresholds
 * @summary Inspects UGeometryCollectionComponent sleep velocity thresholds and removal-on-sleep settings to detect persistent awake debris risks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection sleep threshold audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 RiskCount = 0;
float32 MinRecommendedLinearSleep = 1.0f;
float32 MinRecommendedAngularSleep = 0.05f;
FJsonArray RiskEntries;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 CompIdx = 0; CompIdx < GeoComps.Num(); ++CompIdx)
	{
		UGeometryCollectionComponent Geo = GeoComps[CompIdx];
		if (Geo == nullptr)
		{
			continue;
		}

		AuditedCount++;
		FChaosGeometryCollectionSleepConfig SleepCfg = ChaosDestructionDebug::GetSleepConfig(Geo);
		bool bLowLinear = SleepCfg.SleepLinearVelocityThreshold < MinRecommendedLinearSleep;
		bool bLowAngular = SleepCfg.SleepAngularVelocityThreshold < MinRecommendedAngularSleep;
		bool bNoRemoval = !SleepCfg.bEnableRemovalOnSleep && !SleepCfg.bEnableRemovalOnBreak;

		if (bLowLinear || bLowAngular || bNoRemoval)
		{
			RiskCount++;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Entry.SetNumberField("sleepLinearThreshold", SleepCfg.SleepLinearVelocityThreshold);
			Entry.SetNumberField("sleepAngularThreshold", SleepCfg.SleepAngularVelocityThreshold);
			Entry.SetBoolField("removalOnSleep", SleepCfg.bEnableRemovalOnSleep);
			Entry.SetBoolField("removalOnBreak", SleepCfg.bEnableRemovalOnBreak);
			RiskEntries.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedCollections", AuditedCount);
Report.SetNumberField("riskCount", RiskCount);
Report.SetArrayField("riskEntries", RiskEntries);

if (RiskCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} GeometryCollection components with weak sleep or missing debris removal thresholds.", RiskCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} GeometryCollection components passed sleep and disable threshold validation.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
