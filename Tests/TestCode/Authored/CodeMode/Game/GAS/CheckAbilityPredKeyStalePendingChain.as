/**
 * @version v1
 * @summary Audits FPredictionKey scoped prediction windows and unacknowledged client keys on active AbilitySystemComponents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:RuntimeDeepDebug
 *
 * check-ability-pred-key-stale-pending-chain
 */
/**
 * @begin check-ability-pred-key-stale-pending-chain
 * @summary Inspects ScopedPredictionKey depth, pending rejected/caught-up delegates, and oldest unacknowledged prediction key age on networked ASCs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS prediction key audit.");
}

const float32 MaxPendingKeyAgeSec = 2.0f;
const int32 MaxPendingKeyQueue = 16;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedAscs = 0;
FJsonArray StaleAscs;

for (int32 i = 0; i < Actors.Num(); ++i)
{
	AActor Actor = Actors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	UAbilitySystemComponent ASC = GASDebug::GetAbilitySystemComponent(Actor);
	if (ASC == nullptr)
	{
		continue;
	}

	AuditedAscs += 1;
	FGASPredictionKeyDiagnostics Diag = GASDebug::GetPredictionKeyDiagnostics(ASC);
	bool bStaleKey = (Diag.OldestPendingKeyAgeSec > MaxPendingKeyAgeSec);
	bool bQueueOverflow = (Diag.PendingPredictionKeyCount > MaxPendingKeyQueue);
	bool bUnbalancedScope = (Diag.ActiveScopedPredictionDepth > 0);
	bool bReplicateKeyZeroed = (Diag.bHasActivePredictedAbilities && Diag.LastReplicatedPredictionKey == 0);

	if (bStaleKey || bQueueOverflow || bUnbalancedScope || bReplicateKeyZeroed)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("pendingKeyCount", Diag.PendingPredictionKeyCount);
		Entry.SetNumberField("oldestPendingAgeSec", Diag.OldestPendingKeyAgeSec);
		Entry.SetNumberField("scopedDepth", Diag.ActiveScopedPredictionDepth);
		Entry.SetNumberField("lastReplicatedKey", Diag.LastReplicatedPredictionKey);
		Entry.SetBoolField("staleKey", bStaleKey);
		Entry.SetBoolField("queueOverflow", bQueueOverflow);
		Entry.SetBoolField("unbalancedScope", bUnbalancedScope);
		StaleAscs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("netMode", int32(World.GetNetMode()));
Report.SetNumberField("auditedAscs", AuditedAscs);
Report.SetNumberField("flaggedAscCount", StaleAscs.Num());
Report.SetArrayField("flaggedAscs", StaleAscs);

if (StaleAscs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS prediction key audit flagged {} ASCs with stale or unbalanced prediction chains.", StaleAscs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS prediction key audit passed across {} ASCs.", AuditedAscs);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
