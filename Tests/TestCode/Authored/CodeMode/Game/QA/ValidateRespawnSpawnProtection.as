/**
 * @version v1
 * @summary Audit respawn invulnerability and spawn protection windows across live characters to verify grace-period activation and timely expiration.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-respawn-spawn-protection
 */
/**
 * @begin validate-respawn-spawn-protection
 * @summary Compares each character's life span since spawn against State.SpawnProtected tag presence to detect unprotected fresh spawns or expired-shield leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for respawn invulnerability audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

const double SpawnProtectionSeconds = 3.0;
const double GraceMargin = 0.25;
FJsonArray Violations;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	double AgeSeconds = World.GetTimeSeconds() - CharActor.CreationTime;
	bool bHasSpawnShield = GASDebug::HasGameplayTag(CharActor, FName("State.SpawnProtected"));

	bool bMissingEarlyShield = (AgeSeconds >= 0.0 && AgeSeconds < (SpawnProtectionSeconds - GraceMargin) && !bHasSpawnShield);
	bool bLeakedLateShield = (AgeSeconds > (SpawnProtectionSeconds + GraceMargin) && bHasSpawnShield);

	if (bMissingEarlyShield || bLeakedLateShield)
	{
		FJsonObject Item;
		Item.SetStringField("character", CharActor.GetActorNameOrLabel());
		Item.SetNumberField("ageSeconds", AgeSeconds);
		Item.SetBoolField("hasSpawnProtectedTag", bHasSpawnShield);
		Item.SetStringField("issue", bMissingEarlyShield ? "MissingRespawnProtection" : "SpawnProtectionFailedToExpire");
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("violationCount", Violations.Num());
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Respawn protection audit inspected {} characters ({} timing violations).", Characters.Num(), Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
