/**
 * @version v1
 * @summary Audits GAS client prediction keys, stale predicted GameplayEffects, and replicated-versus-local ability activation desyncs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:GAS
 *
 * check-gas-pred-key-and-server-client-desync
 */
/**
 * @begin check-gas-pred-key-and-server-client-desync
 * @summary Inspects UAbilitySystemComponent scoped prediction state, unconfirmed predicted GameplayEffects, and mismatched replicated ability flags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS prediction key audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray StalePredictedEffects;
FJsonArray AbilityDesyncs;
int32 InspectedASCs = 0;
float32 MaxUnconfirmedSeconds = 3.0f;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAbilitySystemComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 c = 0; c < Comps.Num(); ++c)
	{
		UAbilitySystemComponent ASC = Comps[c];
		if (ASC == nullptr)
		{
			continue;
		}

		InspectedASCs++;
		TArray<FString> PredictedEffectNames;
		TArray<float32> UnconfirmedAges;
		TArray<int32> PredictionKeys;
		GASDebug::DumpUnconfirmedPredictedEffects(ASC, PredictedEffectNames, UnconfirmedAges, PredictionKeys);

		for (int32 p = 0; p < PredictedEffectNames.Num(); ++p)
		{
			if (UnconfirmedAges[p] > MaxUnconfirmedSeconds)
			{
				FJsonObject Stale;
				Stale.SetStringField("actor", Actor.GetActorNameOrLabel());
				Stale.SetStringField("effectClass", PredictedEffectNames[p]);
				Stale.SetNumberField("predictionKey", PredictionKeys[p]);
				Stale.SetNumberField("unconfirmedAgeSeconds", UnconfirmedAges[p]);
				StalePredictedEffects.AddObject(Stale);
			}
		}

		TArray<FString> DesyncedAbilityClasses;
		TArray<FString> DesyncReasons;
		GASDebug::CheckAbilityReplicationDesync(ASC, DesyncedAbilityClasses, DesyncReasons);
		for (int32 d = 0; d < DesyncedAbilityClasses.Num(); ++d)
		{
			FJsonObject Desync;
			Desync.SetStringField("actor", Actor.GetActorNameOrLabel());
			Desync.SetStringField("abilityClass", DesyncedAbilityClasses[d]);
			Desync.SetStringField("reason", DesyncReasons[d]);
			AbilityDesyncs.AddObject(Desync);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("netMode", int32(World.GetNetMode()));
Report.SetNumberField("inspectedASCs", InspectedASCs);
Report.SetNumberField("stalePredictedEffectCount", StalePredictedEffects.Num());
Report.SetNumberField("abilityDesyncCount", AbilityDesyncs.Num());
Report.SetArrayField("stalePredictedEffects", StalePredictedEffects);
Report.SetArrayField("abilityDesyncs", AbilityDesyncs);

UE_LOGFMT(LogAngelscript, Log, "GAS prediction audit in {}: {} ASCs; {} stale predicted effects (>{}s), {} ability replication desyncs.", World.GetName(), InspectedASCs, StalePredictedEffects.Num(), MaxUnconfirmedSeconds, AbilityDesyncs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
