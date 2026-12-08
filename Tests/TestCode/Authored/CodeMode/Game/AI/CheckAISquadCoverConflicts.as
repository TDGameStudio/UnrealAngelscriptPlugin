/**
 * @version v1
 * @summary Detects duplicate cover reservations and spatial overlap conflicts among tactical AI squad agents.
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
 * check-ai-squad-cover-conflicts
 */
/**
 * @begin check-ai-squad-cover-conflicts
 * @summary Inspects live AI squad cover claims to flag shared cover slot IDs, expired reservations still held by dead agents, and agents stacked inside cover exclusion radii.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI squad cover reservation audit.");
}

const float32 MinCoverSeparationCm = 110.0f;

TArray<FAICoverReservationSnapshot> Claims;
AISquadDebug::GetActiveCoverReservations(World, Claims);

TMap<FString, int32> SlotClaimCounts;
TMap<FString, FString> SlotFirstOwner;
FJsonArray Conflicts;
int32 DeadOwnerClaims = 0;

for (int32 i = 0; i < Claims.Num(); ++i)
{
	FAICoverReservationSnapshot Claim = Claims[i];
	if (!Claim.bOwnerAlive)
	{
		DeadOwnerClaims += 1;
		FJsonObject DeadEntry;
		DeadEntry.SetStringField("type", "DeadOwnerRetainsCover");
		DeadEntry.SetStringField("coverSlotId", Claim.CoverSlotId);
		DeadEntry.SetStringField("agent", Claim.AgentLabel);
		Conflicts.AddObject(DeadEntry);
	}

	if (SlotClaimCounts.Contains(Claim.CoverSlotId))
	{
		int32 Count = SlotClaimCounts[Claim.CoverSlotId] + 1;
		SlotClaimCounts.Add(Claim.CoverSlotId, Count);

		FJsonObject DupEntry;
		DupEntry.SetStringField("type", "DuplicateSlotClaim");
		DupEntry.SetStringField("coverSlotId", Claim.CoverSlotId);
		DupEntry.SetStringField("firstAgent", SlotFirstOwner[Claim.CoverSlotId]);
		DupEntry.SetStringField("conflictingAgent", Claim.AgentLabel);
		Conflicts.AddObject(DupEntry);
	}
	else
	{
		SlotClaimCounts.Add(Claim.CoverSlotId, 1);
		SlotFirstOwner.Add(Claim.CoverSlotId, Claim.AgentLabel);
	}
}

for (int32 a = 0; a < Claims.Num(); ++a)
{
	for (int32 b = a + 1; b < Claims.Num(); ++b)
	{
		if (Claims[a].CoverSlotId == Claims[b].CoverSlotId)
		{
			continue;
		}
		float32 DistCm = Claims[a].CoverLocation.Distance(Claims[b].CoverLocation);
		if (DistCm < MinCoverSeparationCm)
		{
			FJsonObject ProxEntry;
			ProxEntry.SetStringField("type", "ExclusionRadiusOverlap");
			ProxEntry.SetStringField("agentA", Claims[a].AgentLabel);
			ProxEntry.SetStringField("agentB", Claims[b].AgentLabel);
			ProxEntry.SetNumberField("distanceCm", DistCm);
			Conflicts.AddObject(ProxEntry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeCoverClaims", Claims.Num());
Report.SetNumberField("deadOwnerClaims", DeadOwnerClaims);
Report.SetNumberField("conflictCount", Conflicts.Num());
Report.SetArrayField("conflicts", Conflicts);

if (Conflicts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI cover reservation audit found {} conflicts across {} active claims.", Conflicts.Num(), Claims.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI cover reservation audit clean across {} active squad cover claims.", Claims.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
