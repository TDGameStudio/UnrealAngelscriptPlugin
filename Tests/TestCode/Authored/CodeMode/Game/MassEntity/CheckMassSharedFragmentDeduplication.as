/**
 * @version v1
 * @summary Audits FMassEntityManager shared fragment registries to detect excessive unique instances splitting archetypes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * check-mass-shared-fragment-deduplication
 */
/**
 * @begin check-mass-shared-fragment-deduplication
 * @summary Measures unique shared and const-shared fragment entries per struct type and flags explosion in variant counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass shared fragment audit.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not active in this world.");
}

TArray<FMassSharedFragmentStats> SharedStats;
MassDebug::GetSharedFragmentStats(MassSubsystem, SharedStats);

const int32 MaxUniqueVariants = 64;
int32 TotalUniqueEntries = 0;
FJsonArray BloatedTypes;

for (int32 Index = 0; Index < SharedStats.Num(); ++Index)
{
	FMassSharedFragmentStats Entry = SharedStats[Index];
	TotalUniqueEntries += Entry.UniqueInstanceCount;

	if (Entry.UniqueInstanceCount > MaxUniqueVariants || Entry.UnreferencedInstanceCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("structName", Entry.FragmentStructName);
		Item.SetBoolField("isConstShared", Entry.bIsConstShared);
		Item.SetNumberField("uniqueInstances", Entry.UniqueInstanceCount);
		Item.SetNumberField("unreferencedInstances", Entry.UnreferencedInstanceCount);
		Item.SetNumberField("referencingArchetypes", Entry.ReferencingArchetypeCount);
		BloatedTypes.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Shared fragment {} has {} variants ({} unreferenced).", Entry.FragmentStructName, Entry.UniqueInstanceCount, Entry.UnreferencedInstanceCount);
	}
}

FJsonObject Report;
Report.SetNumberField("sharedFragmentTypeCount", SharedStats.Num());
Report.SetNumberField("totalUniqueEntries", TotalUniqueEntries);
Report.SetNumberField("flaggedTypeCount", BloatedTypes.Num());
Report.SetArrayField("flaggedTypes", BloatedTypes);

UE_LOGFMT(LogAngelscript, Log, "Mass shared fragment audit: {} types, {} unique entries, {} flagged.", SharedStats.Num(), TotalUniqueEntries, BloatedTypes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
