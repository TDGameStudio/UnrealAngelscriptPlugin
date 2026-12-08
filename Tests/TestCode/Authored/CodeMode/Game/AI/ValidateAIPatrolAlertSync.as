/**
 * @version v1
 * @summary Verifies alert-state propagation among nearby AI squadmates so idle patrolling units are not left unalerted beside active combat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:AI
 *
 * validate-ai-patrol-alert-sync
 */
/**
 * @begin validate-ai-patrol-alert-sync
 * @summary Compares spatial distances between CombatAlert-tagged and IdlePatrol-tagged AI pawns to detect broken squad callout propagation within radio radius.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI alert propagation audit.");
}

const float32 CalloutRadiusCm = 1800.0f;

TArray<AActor> AlertedUnits;
GetAllActorsOfClassWithTag(FName("AIState:CombatAlert"), AlertedUnits);

TArray<AActor> IdleUnits;
GetAllActorsOfClassWithTag(FName("AIState:IdlePatrol"), IdleUnits);

FJsonArray UnalertedNeighbors;

for (int32 i = 0; i < IdleUnits.Num(); ++i)
{
	AActor IdleUnit = IdleUnits[i];
	if (IdleUnit == nullptr)
	{
		continue;
	}

	FVector IdleLoc = IdleUnit.GetActorLocation();
	AActor ClosestAlerted = nullptr;
	float32 ClosestDistCm = CalloutRadiusCm + 1.0f;

	for (int32 a = 0; a < AlertedUnits.Num(); ++a)
	{
		AActor Alerted = AlertedUnits[a];
		if (Alerted == nullptr || Alerted == IdleUnit)
		{
			continue;
		}
		float32 DistCm = IdleLoc.Distance(Alerted.GetActorLocation());
		if (DistCm < ClosestDistCm)
		{
			ClosestDistCm = DistCm;
			ClosestAlerted = Alerted;
		}
	}

	if (ClosestAlerted != nullptr && ClosestDistCm <= CalloutRadiusCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("idleUnit", IdleUnit.GetActorNameOrLabel());
		Entry.SetStringField("nearbyAlertedUnit", ClosestAlerted.GetActorNameOrLabel());
		Entry.SetNumberField("distanceCm", ClosestDistCm);
		Entry.SetNumberField("calloutRadiusCm", CalloutRadiusCm);
		UnalertedNeighbors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("alertedUnitCount", AlertedUnits.Num());
Report.SetNumberField("idlePatrolUnitCount", IdleUnits.Num());
Report.SetNumberField("missedEscalationCount", UnalertedNeighbors.Num());
Report.SetArrayField("missedEscalations", UnalertedNeighbors);

if (UnalertedNeighbors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI alert escalation audit found {} idle units within {}cm of active combat.", UnalertedNeighbors.Num(), CalloutRadiusCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI alert escalation audit clean ({} alerted, {} idle patrol units).", AlertedUnits.Num(), IdleUnits.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
