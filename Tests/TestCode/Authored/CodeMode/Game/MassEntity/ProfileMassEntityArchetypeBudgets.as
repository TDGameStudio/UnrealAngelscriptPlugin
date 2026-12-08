/**
 * @version v1
 * @summary Audits UMassEntitySubsystem archetype counts and entity distributions to flag archetypes exceeding memory or composition budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * profile-mass-entity-archetype-budgets
 */
/**
 * @begin profile-mass-entity-archetype-budgets
 * @summary Inspects FMassEntityManager archetypes and reports total entities, fragment counts, and over-budget archetypes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for MassEntity archetype budget audit.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not initialized in the current world.");
}

TArray<FMassArchetypeAuditInfo> Archetypes;
MassDebug::GetArchetypeAuditInfos(MassSubsystem, Archetypes);

const int32 MaxEntitiesPerArchetype = 8192;
const int32 MaxFragmentsPerArchetype = 24;

int32 TotalEntities = 0;
int32 EmptyArchetypes = 0;
FJsonArray OverBudgetArchetypes;

for (int32 Index = 0; Index < Archetypes.Num(); ++Index)
{
	FMassArchetypeAuditInfo Info = Archetypes[Index];
	TotalEntities += Info.EntityCount;

	if (Info.EntityCount == 0)
	{
		EmptyArchetypes += 1;
		continue;
	}

	bool bTooManyEntities = Info.EntityCount > MaxEntitiesPerArchetype;
	bool bTooManyFragments = Info.FragmentCount > MaxFragmentsPerArchetype;
	if (bTooManyEntities || bTooManyFragments)
	{
		FJsonObject Entry;
		Entry.SetStringField("archetypeHash", Info.ArchetypeHashHex);
		Entry.SetNumberField("entityCount", Info.EntityCount);
		Entry.SetNumberField("fragmentCount", Info.FragmentCount);
		Entry.SetNumberField("tagCount", Info.TagCount);
		Entry.SetNumberField("chunkCount", Info.ChunkCount);
		Entry.SetBoolField("exceedsEntityBudget", bTooManyEntities);
		Entry.SetBoolField("exceedsFragmentBudget", bTooManyFragments);
		OverBudgetArchetypes.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Mass archetype {} exceeds budget: entities={}, fragments={}.", Info.ArchetypeHashHex, Info.EntityCount, Info.FragmentCount);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("archetypeCount", Archetypes.Num());
Report.SetNumberField("emptyArchetypeCount", EmptyArchetypes);
Report.SetNumberField("totalEntities", TotalEntities);
Report.SetNumberField("overBudgetCount", OverBudgetArchetypes.Num());
Report.SetArrayField("overBudgetArchetypes", OverBudgetArchetypes);

UE_LOGFMT(LogAngelscript, Log, "MassEntity archetype audit: {} archetypes, {} entities, {} over budget.", Archetypes.Num(), TotalEntities, OverBudgetArchetypes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
