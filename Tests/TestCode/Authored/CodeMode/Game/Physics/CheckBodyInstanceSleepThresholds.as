/**
 * @version v1
 * @summary Audits FBodyInstance sleep family settings, custom sleep multipliers, and bStartAwake flags on simulating props.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-body-instance-sleep-thresholds
 */
/**
 * @begin check-body-instance-sleep-thresholds
 * @summary Flags simulating FBodyInstance configurations with zero custom sleep thresholds or start-awake flags on quiescent level props.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FBodyInstance sleep family audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 DisabledSleepCount = 0;
int32 StartAwakeCount = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedBodies++;
		FBodyInstance Body = Prim.GetBodyInstance();
		bool bStartAwake = Body.bStartAwake;
		bool bCustomZeroSleep = Body.SleepFamily == ESleepFamily::Custom && Body.CustomSleepThresholdMultiplier <= 0.001f;

		if (bStartAwake)
		{
			StartAwakeCount++;
		}
		if (bCustomZeroSleep)
		{
			DisabledSleepCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("customSleepMultiplier", Body.CustomSleepThresholdMultiplier);
			Item.SetBoolField("startAwake", bStartAwake);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("startAwakeCount", StartAwakeCount);
Report.SetNumberField("disabledSleepCount", DisabledSleepCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Sleep family audit: {} start-awake bodies, {} effectively sleep-disabled.", StartAwakeCount, DisabledSleepCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
