/**
 * @version v1
 * @summary Audits AI combat attack-token pools for tokens leaked by dead, stunned, or out-of-range holders.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AI
 * @topic Cap:RuntimeDeepDebug
 *
 * check-ai-combat-token-leakage
 */
/**
 * @begin check-ai-combat-token-leakage
 * @summary Inspects live attack-token reservations across all combat targets to detect dead holders, expired leases, or over-allocated token budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI combat token leakage audit.");
}

const float32 MaxTokenHoldDurationSec = 10.0f;
const float32 MaxAttackRangeCm = 3500.0f;

TArray<FAICombatTokenSnapshot> Tokens;
AISquadDebug::GetActiveCombatTokens(World, Tokens);

int32 DeadHolderLeaks = 0;
int32 ExpiredLeaseLeaks = 0;
FJsonArray LeakedTokens;

for (int32 i = 0; i < Tokens.Num(); ++i)
{
	FAICombatTokenSnapshot Tok = Tokens[i];
	bool bDeadOrInvalidHolder = (!Tok.bHolderAlive || !Tok.bHolderValid);
	bool bStunnedWithToken = (Tok.bHolderStunnedOrDisabled);
	bool bExpiredLease = (Tok.HoldDurationSec > MaxTokenHoldDurationSec);
	bool bOutOfRangeHolder = (Tok.DistanceToTargetCm > MaxAttackRangeCm && Tok.HoldDurationSec > 4.0f);

	if (bDeadOrInvalidHolder)
	{
		DeadHolderLeaks += 1;
	}
	if (bExpiredLease)
	{
		ExpiredLeaseLeaks += 1;
	}

	if (bDeadOrInvalidHolder || bStunnedWithToken || bExpiredLease || bOutOfRangeHolder)
	{
		FJsonObject Entry;
		Entry.SetStringField("tokenPool", Tok.PoolName);
		Entry.SetStringField("holder", Tok.HolderActorLabel);
		Entry.SetStringField("target", Tok.TargetActorLabel);
		Entry.SetNumberField("holdDurationSec", Tok.HoldDurationSec);
		Entry.SetNumberField("distanceToTargetCm", Tok.DistanceToTargetCm);
		Entry.SetBoolField("deadOrInvalidHolder", bDeadOrInvalidHolder);
		Entry.SetBoolField("stunnedWithToken", bStunnedWithToken);
		Entry.SetBoolField("expiredLease", bExpiredLease);
		Entry.SetBoolField("outOfRangeHolder", bOutOfRangeHolder);
		LeakedTokens.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeTokensAudited", Tokens.Num());
Report.SetNumberField("deadHolderLeaks", DeadHolderLeaks);
Report.SetNumberField("expiredLeaseLeaks", ExpiredLeaseLeaks);
Report.SetNumberField("leakedTokenCount", LeakedTokens.Num());
Report.SetArrayField("leakedTokens", LeakedTokens);

if (LeakedTokens.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI combat token audit found {} leaked or invalid tokens across {} active leases.", LeakedTokens.Num(), Tokens.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI combat token audit passed across {} active attack tokens.", Tokens.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
