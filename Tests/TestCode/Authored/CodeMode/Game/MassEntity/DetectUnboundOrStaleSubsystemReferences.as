/**
 * @version v1
 * @summary Detects stale or leaked subsystem outer references across PIE world teardown boundaries.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Subsystems
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-unbound-or-stale-subsystem-references
 */
/**
 * @begin detect-unbound-or-stale-subsystem-references
 * @summary Scans UWorldSubsystem and UGameInstanceSubsystem registries for lingering PIE world references and uncleaned delegates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stale subsystem reference audit.");
}

TArray<FSubsystemLeakCandidate> Candidates;
SubsystemDebug::ScanForStaleSubsystemReferences(World, Candidates);

int32 StaleWorldRefCount = 0;
int32 DanglingDelegateCount = 0;
FJsonArray LeakEntries;

for (int32 Index = 0; Index < Candidates.Num(); ++Index)
{
	FSubsystemLeakCandidate Cand = Candidates[Index];
	if (Cand.bHoldsStaleWorldPointer)
	{
		StaleWorldRefCount += 1;
	}
	if (Cand.StaleDelegateBindingCount > 0)
	{
		DanglingDelegateCount += Cand.StaleDelegateBindingCount;
	}

	if (Cand.bHoldsStaleWorldPointer || Cand.StaleDelegateBindingCount > 0 || Cand.bDuplicateInstanceDetected)
	{
		FJsonObject Item;
		Item.SetStringField("subsystemClass", Cand.SubsystemClassName);
		Item.SetStringField("subsystemScope", Cand.ScopeLabel);
		Item.SetBoolField("holdsStaleWorldPointer", Cand.bHoldsStaleWorldPointer);
		Item.SetNumberField("staleDelegateBindings", Cand.StaleDelegateBindingCount);
		Item.SetBoolField("duplicateInstance", Cand.bDuplicateInstanceDetected);
		LeakEntries.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Subsystem {} ({}) has stale world/delegate leak.", Cand.SubsystemClassName, Cand.ScopeLabel);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedSubsystems", Candidates.Num());
Report.SetNumberField("staleWorldRefCount", StaleWorldRefCount);
Report.SetNumberField("danglingDelegateCount", DanglingDelegateCount);
Report.SetNumberField("leakEntryCount", LeakEntries.Num());
Report.SetArrayField("leakEntries", LeakEntries);

UE_LOGFMT(LogAngelscript, Log, "Stale subsystem audit: {} leaky subsystems ({} stale worlds, {} stale delegates).", LeakEntries.Num(), StaleWorldRefCount, DanglingDelegateCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
