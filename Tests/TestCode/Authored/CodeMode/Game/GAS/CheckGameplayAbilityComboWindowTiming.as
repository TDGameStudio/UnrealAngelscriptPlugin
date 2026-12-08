/**
 * @version v1
 * @summary Audits active gameplay ability combo windows and montage notify states for expired or unreachable chain-input windows.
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
 * check-gameplay-ability-combo-window-timing
 */
/**
 * @begin check-gameplay-ability-combo-window-timing
 * @summary Inspects live combo-capable UGameplayAbility instances and their active montage combo windows to detect zero-duration, inverted, or stale input buffers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS combo window timing audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

const float32 MinPlayableWindowSec = 0.08f;
const float32 MaxWindowAgeSec = 3.0f;
int32 AuditedActors = 0;
int32 ActiveComboAbilities = 0;
FJsonArray Anomalies;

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

	AuditedActors += 1;
	TArray<FGASComboWindowSnapshot> Windows;
	GASDebug::GetActiveComboWindows(ASC, Windows);

	for (int32 w = 0; w < Windows.Num(); ++w)
	{
		FGASComboWindowSnapshot Win = Windows[w];
		ActiveComboAbilities += 1;

		float32 WindowDuration = Win.WindowEndSec - Win.WindowStartSec;
		bool bInvertedWindow = (Win.WindowEndSec <= Win.WindowStartSec);
		bool bTooShortToReact = (!bInvertedWindow && WindowDuration < MinPlayableWindowSec);
		bool bExpiredStillOpen = (Win.bInputBufferOpen && Win.CurrentMontagePosSec > Win.WindowEndSec + 0.05f);
		bool bStaleBuffer = (Win.TimeSinceWindowOpenedSec > MaxWindowAgeSec);

		if (bInvertedWindow || bTooShortToReact || bExpiredStillOpen || bStaleBuffer)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("abilityClass", Win.AbilityClassName);
			Entry.SetStringField("montage", Win.MontageName);
			Entry.SetNumberField("windowStartSec", Win.WindowStartSec);
			Entry.SetNumberField("windowEndSec", Win.WindowEndSec);
			Entry.SetNumberField("montagePosSec", Win.CurrentMontagePosSec);
			Entry.SetBoolField("invertedWindow", bInvertedWindow);
			Entry.SetBoolField("tooShortToReact", bTooShortToReact);
			Entry.SetBoolField("expiredStillOpen", bExpiredStillOpen);
			Entry.SetBoolField("staleBuffer", bStaleBuffer);
			Anomalies.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedAscActors", AuditedActors);
Report.SetNumberField("activeComboAbilities", ActiveComboAbilities);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS combo window audit found {} timing anomalies across {} active combo abilities.", Anomalies.Num(), ActiveComboAbilities);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS combo window audit passed across {} ASC actors ({} active combo windows).", AuditedActors, ActiveComboAbilities);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
