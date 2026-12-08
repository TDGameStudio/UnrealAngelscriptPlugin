/**
 * @version v1
 * @summary Detects leaked or stuck USmartObjectSubsystem slot reservations held beyond timeout without transitioning to occupied.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjects
 *
 * detect-leaked-smart-object-reservations
 */
/**
 * @begin detect-leaked-smart-object-reservations
 * @summary Inspects active Claimed SmartObject slots and flags reservations exceeding maximum hold duration or lacking valid claimants.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for leaked SmartObject reservation audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not active in the current world.");
}

TArray<FSmartObjectClaimAuditEntry> Claims;
SmartObjectDebug::GetActiveClaims(SOSubsystem, Claims);

const float32 MaxClaimHoldSeconds = 45.0f;
FJsonArray LeakedClaims;

for (int32 Index = 0; Index < Claims.Num(); ++Index)
{
	FSmartObjectClaimAuditEntry Claim = Claims[Index];
	bool bTimedOut = Claim.StateName == "Claimed" && Claim.ElapsedSeconds > MaxClaimHoldSeconds;
	bool bDeadClaimant = !Claim.bHasValidUserActor;

	if (bTimedOut || bDeadClaimant)
	{
		FJsonObject Item;
		Item.SetStringField("smartObjectOwner", Claim.OwnerActorName);
		Item.SetNumberField("slotIndex", Claim.SlotIndex);
		Item.SetStringField("state", Claim.StateName);
		Item.SetNumberField("elapsedSeconds", Claim.ElapsedSeconds);
		Item.SetBoolField("hasValidUserActor", Claim.bHasValidUserActor);
		Item.SetStringField("claimantName", Claim.UserActorName);
		LeakedClaims.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "SmartObject {}[{}] stuck in {} for {}s.", Claim.OwnerActorName, Claim.SlotIndex, Claim.StateName, Claim.ElapsedSeconds);
	}
}

FJsonObject Report;
Report.SetNumberField("activeClaimCount", Claims.Num());
Report.SetNumberField("leakedClaimCount", LeakedClaims.Num());
Report.SetArrayField("leakedClaims", LeakedClaims);

UE_LOGFMT(LogAngelscript, Log, "SmartObject reservation audit: {} leaked/stuck claims out of {} active.", LeakedClaims.Num(), Claims.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
