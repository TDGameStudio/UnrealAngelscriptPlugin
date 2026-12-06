/**
 * @version v1
 * @summary Detects orphan FSmartObjectClaimHandle entries whose claiming AIController or Pawn is no longer alive in the world.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjects
 *
 * detect-orphan-smart-object-claim-handles
 */
/**
 * @begin detect-orphan-smart-object-claim-handles
 * @summary Cross-references USmartObjectSubsystem active claim handles against live world actors to identify unfreed orphan handles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for orphan SmartObject claim handle audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not active in the current world.");
}

TArray<APawn> LivePawns;
GetAllActorsOfClass(LivePawns);

TSet<FString> LivePawnNames;
for (int32 PawnIdx = 0; PawnIdx < LivePawns.Num(); ++PawnIdx)
{
	if (LivePawns[PawnIdx] != nullptr)
	{
		LivePawnNames.Add(LivePawns[PawnIdx].GetActorNameOrLabel());
	}
}

TArray<FSmartObjectClaimAuditEntry> Claims;
SmartObjectDebug::GetActiveClaims(SOSubsystem, Claims);

FJsonArray OrphanHandles;
for (int32 Index = 0; Index < Claims.Num(); ++Index)
{
	FSmartObjectClaimAuditEntry Claim = Claims[Index];
	bool bOwnerMissing = Claim.UserActorName.IsEmpty() || !LivePawnNames.Contains(Claim.UserActorName);
	if (bOwnerMissing && !Claim.bIsMassEntityClaimant)
	{
		FJsonObject Item;
		Item.SetStringField("claimHandleHex", Claim.ClaimHandleHex);
		Item.SetStringField("smartObjectOwner", Claim.OwnerActorName);
		Item.SetNumberField("slotIndex", Claim.SlotIndex);
		Item.SetStringField("recordedUser", Claim.UserActorName);
		Item.SetStringField("state", Claim.StateName);
		OrphanHandles.AddObject(Item);
		Warning(f"Orphan SmartObject claim handle {Claim.ClaimHandleHex} on {Claim.OwnerActorName}[{Claim.SlotIndex}] (user={Claim.UserActorName}).");
	}
}

FJsonObject Report;
Report.SetNumberField("livePawnCount", LivePawns.Num());
Report.SetNumberField("activeClaimCount", Claims.Num());
Report.SetNumberField("orphanHandleCount", OrphanHandles.Num());
Report.SetArrayField("orphanHandles", OrphanHandles);

Log(f"SmartObject orphan handle audit: {OrphanHandles.Num()} orphan handles across {Claims.Num()} active claims.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
