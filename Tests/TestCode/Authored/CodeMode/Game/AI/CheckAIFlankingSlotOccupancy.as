/**
 * @version v1
 * @summary Audits tactical flanking ring slot occupancy around combat targets for duplicate claims, off-navmesh slots, and melee starvation.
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
 * check-ai-flanking-slot-occupancy
 */
/**
 * @begin check-ai-flanking-slot-occupancy
 * @summary Evaluates per-target flanking rings via AISquadDebug to catch multiple agents assigned to one flanking sector or attackers waiting beyond starvation thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI flanking slot occupancy audit.");
}

const float32 MaxStarvationWaitSec = 8.0f;
const float32 MaxSlotNavOffsetCm = 75.0f;

TArray<FAIFlankingRingSnapshot> Rings;
AISquadDebug::GetActiveFlankingRings(World, Rings);

int32 TotalSlotsAudited = 0;
int32 StarvedAgentCount = 0;
FJsonArray Anomalies;

for (int32 r = 0; r < Rings.Num(); ++r)
{
	FAIFlankingRingSnapshot Ring = Rings[r];
	TArray<FAIFlankingSlotState> Slots;
	AISquadDebug::GetFlankingRingSlots(Ring.TargetActor, Slots);
	TotalSlotsAudited += Slots.Num();

	TMap<FString, int32> AgentSlotCount;
	for (int32 s = 0; s < Slots.Num(); ++s)
	{
		FAIFlankingSlotState Slot = Slots[s];
		if (!Slot.bIsOccupied)
		{
			continue;
		}

		bool bNavProjectionBroken = (!Slot.bOnNavMesh || Slot.NavProjectionErrorCm > MaxSlotNavOffsetCm);
		bool bOccupantTooFar = (Slot.OccupantDistanceToSlotCm > 1500.0f && Slot.ClaimAgeSec > 5.0f);

		int32 PriorClaims = 0;
		if (AgentSlotCount.Contains(Slot.OccupantLabel))
		{
			PriorClaims = AgentSlotCount[Slot.OccupantLabel];
		}
		AgentSlotCount.Add(Slot.OccupantLabel, PriorClaims + 1);
		bool bMultiSlotHoarder = (PriorClaims >= 1);

		if (bNavProjectionBroken || bOccupantTooFar || bMultiSlotHoarder)
		{
			FJsonObject Entry;
			Entry.SetStringField("target", Ring.TargetActorLabel);
			Entry.SetNumberField("slotIndex", Slot.SlotIndex);
			Entry.SetStringField("occupant", Slot.OccupantLabel);
			Entry.SetBoolField("navProjectionBroken", bNavProjectionBroken);
			Entry.SetBoolField("occupantTooFar", bOccupantTooFar);
			Entry.SetBoolField("multiSlotHoarder", bMultiSlotHoarder);
			Anomalies.AddObject(Entry);
		}
	}

	if (Ring.WaitingUnassignedAttackers > 0 && Ring.LongestWaitTimeSec > MaxStarvationWaitSec)
	{
		StarvedAgentCount += Ring.WaitingUnassignedAttackers;
		FJsonObject StarveEntry;
		StarveEntry.SetStringField("target", Ring.TargetActorLabel);
		StarveEntry.SetNumberField("waitingAttackers", Ring.WaitingUnassignedAttackers);
		StarveEntry.SetNumberField("longestWaitSec", Ring.LongestWaitTimeSec);
		StarveEntry.SetBoolField("flankingStarvation", true);
		Anomalies.AddObject(StarveEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("flankingRingsAudited", Rings.Num());
Report.SetNumberField("totalSlotsAudited", TotalSlotsAudited);
Report.SetNumberField("starvedAgentCount", StarvedAgentCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI flanking slot audit found {} issues across {} active combat rings.", Anomalies.Num(), Rings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI flanking slot audit passed across {} flanking rings ({} slots).", Rings.Num(), TotalSlotsAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
