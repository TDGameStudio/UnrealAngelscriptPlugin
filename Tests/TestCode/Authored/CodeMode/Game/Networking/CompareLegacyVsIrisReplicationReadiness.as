/**
 * @version v1
 * @summary Audit replicated actors in the active world for Iris migration readiness including RegisteredSubObjectList and spatial cull bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * compare-legacy-vs-iris-replication-readiness
 */
/**
 * @begin compare-legacy-vs-iris-replication-readiness
 * @summary Evaluate every replicated actor for Iris compatibility by checking bReplicateUsingRegisteredSubObjectList, legacy ReplicateSubobjects overrides, and cull radii.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris migration readiness audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ReplicatedActors = 0;
int32 ReadyCount = 0;
int32 LegacySubobjectOverrideCount = 0;
int32 MissingRegisteredListCount = 0;
FJsonArray Blockers;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !Actor.GetIsReplicated())
	{
		continue;
	}

	ReplicatedActors += 1;
	FIrisReadinessCheck Check = IrisDebug::EvaluateActorIrisReadiness(Actor);

	if (Check.bOverridesLegacyReplicateSubobjects)
	{
		LegacySubobjectOverrideCount += 1;
	}
	if (Check.bHasReplicatedSubobjects && !Check.bUsesRegisteredSubObjectList)
	{
		MissingRegisteredListCount += 1;
	}

	if (!Check.bOverridesLegacyReplicateSubobjects && (!Check.bHasReplicatedSubobjects || Check.bUsesRegisteredSubObjectList))
	{
		ReadyCount += 1;
	}
	else if (Blockers.Num() < 64)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetBoolField("overridesLegacyReplicateSubobjects", Check.bOverridesLegacyReplicateSubobjects);
		Item.SetBoolField("usesRegisteredSubObjectList", Check.bUsesRegisteredSubObjectList);
		Item.SetNumberField("netCullDistanceSq", Actor.GetNetCullDistanceSquared());
		Blockers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("replicatedActors", ReplicatedActors);
Report.SetNumberField("irisReadyActors", ReadyCount);
Report.SetNumberField("legacySubobjectOverrideCount", LegacySubobjectOverrideCount);
Report.SetNumberField("missingRegisteredSubObjectListCount", MissingRegisteredListCount);
Report.SetArrayField("migrationBlockers", Blockers);

UE_LOGFMT(LogAngelscript, Log, "Iris migration readiness: {}/{} replicated actors ready ({} legacy ReplicateSubobjects overrides, {} missing RegisteredSubObjectList).", ReadyCount, ReplicatedActors, LegacySubobjectOverrideCount, MissingRegisteredListCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
