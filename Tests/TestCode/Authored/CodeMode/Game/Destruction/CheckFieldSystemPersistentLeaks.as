/**
 * @version v1
 * @summary Audits Chaos FieldSystem persistent solver command queues to detect stale strain or disable fields that were never cleaned up.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosFieldSystem
 *
 * check-field-system-persistent-leaks
 */
/**
 * @begin check-field-system-persistent-leaks
 * @summary Inspects persistent Chaos field commands registered in the world physics solver to flag commands alive longer than expected durations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FieldSystem persistent command leak audit.");
}

float32 MaxPersistentAgeSec = 120.0f;
TArray<FChaosPersistentFieldCommandInfo> PersistentCommands;
ChaosFieldDebug::GetSolverPersistentFieldCommands(World, PersistentCommands);

int32 StaleCount = 0;
int32 OrphanOwnerCount = 0;
FJsonArray StaleCommands;

for (int32 Idx = 0; Idx < PersistentCommands.Num(); ++Idx)
{
	FChaosPersistentFieldCommandInfo Cmd = PersistentCommands[Idx];
	bool bStale = Cmd.AgeSeconds > MaxPersistentAgeSec;
	bool bOrphan = !Cmd.bOwnerActorValid;

	if (bStale)
	{
		StaleCount++;
	}
	if (bOrphan)
	{
		OrphanOwnerCount++;
	}

	if (bStale || bOrphan)
	{
		FJsonObject Item;
		Item.SetStringField("commandName", Cmd.CommandName);
		Item.SetStringField("targetAttribute", Cmd.TargetAttributeName);
		Item.SetNumberField("ageSeconds", Cmd.AgeSeconds);
		Item.SetBoolField("ownerValid", Cmd.bOwnerActorValid);
		StaleCommands.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("totalPersistentCommands", PersistentCommands.Num());
Report.SetNumberField("staleCommandCount", StaleCount);
Report.SetNumberField("orphanOwnerCount", OrphanOwnerCount);
Report.SetArrayField("staleCommands", StaleCommands);

if (StaleCommands.Num() > 0)
{
	Warning(f"Found {StaleCommands.Num()} leaked or orphaned persistent Chaos field commands (stale={StaleCount}, orphan={OrphanOwnerCount}).");
}
else
{
	Log(f"Verified {PersistentCommands.Num()} persistent Chaos field commands with no detected leaks.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
