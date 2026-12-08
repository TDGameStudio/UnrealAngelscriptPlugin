/**
 * @version v1
 * @summary Audits IGenericTeamAgentInterface team IDs and ETeamAttitude resolution for asymmetric hostility or unassigned combatants.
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
 * validate-ai-team-attitude-symmetry
 */
/**
 * @begin validate-ai-team-attitude-symmetry
 * @summary Evaluates pairwise FGenericTeamId attitude matrices across all AI controllers and player pawns to catch one-way hostility or NoTeam defaults.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI team attitude symmetry audit.");
}

const uint8 NoTeamId = 255;

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

TArray<APawn> CombatPawns;
TArray<uint8> TeamIds;
int32 UnassignedTeamCount = 0;
FJsonArray Anomalies;

for (int32 i = 0; i < Pawns.Num(); ++i)
{
	APawn Pawn = Pawns[i];
	if (Pawn == nullptr)
	{
		continue;
	}

	uint8 TeamId = PerceptionDebug::GetGenericTeamId(Pawn);
	CombatPawns.Add(Pawn);
	TeamIds.Add(TeamId);

	if (TeamId == NoTeamId)
	{
		UnassignedTeamCount += 1;
		FJsonObject UnassignedEntry;
		UnassignedEntry.SetStringField("type", "UnassignedNoTeam");
		UnassignedEntry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		UnassignedEntry.SetStringField("class", Pawn.GetClass().GetName());
		Anomalies.AddObject(UnassignedEntry);
	}
}

int32 AsymmetricPairCount = 0;
for (int32 a = 0; a < CombatPawns.Num(); ++a)
{
	for (int32 b = a + 1; b < CombatPawns.Num(); ++b)
	{
		FString AttitudeAB = PerceptionDebug::GetTeamAttitudeName(CombatPawns[a], CombatPawns[b]);
		FString AttitudeBA = PerceptionDebug::GetTeamAttitudeName(CombatPawns[b], CombatPawns[a]);
		if (AttitudeAB != AttitudeBA)
		{
			AsymmetricPairCount += 1;
			if (Anomalies.Num() < 64)
			{
				FJsonObject PairEntry;
				PairEntry.SetStringField("type", "AsymmetricAttitude");
				PairEntry.SetStringField("pawnA", CombatPawns[a].GetActorNameOrLabel());
				PairEntry.SetStringField("pawnB", CombatPawns[b].GetActorNameOrLabel());
				PairEntry.SetNumberField("teamA", int32(TeamIds[a]));
				PairEntry.SetNumberField("teamB", int32(TeamIds[b]));
				PairEntry.SetStringField("attitudeAB", AttitudeAB);
				PairEntry.SetStringField("attitudeBA", AttitudeBA);
				Anomalies.AddObject(PairEntry);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("pawnsAudited", CombatPawns.Num());
Report.SetNumberField("unassignedNoTeamCount", UnassignedTeamCount);
Report.SetNumberField("asymmetricPairCount", AsymmetricPairCount);
Report.SetArrayField("anomalies", Anomalies);

if (UnassignedTeamCount > 0 || AsymmetricPairCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI team attitude audit found {} NoTeam pawns and {} asymmetric attitude pairs.", UnassignedTeamCount, AsymmetricPairCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI team attitude symmetry audit passed across {} pawns.", CombatPawns.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
