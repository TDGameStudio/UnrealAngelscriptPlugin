/**
 * @version v1
 * @summary Audits the persistent level for actor bloat, primitive component counts, and tick-enabled actors that stay permanently resident across streaming transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-stream-bounds-always-loaded-level-budget
 */
/**
 * @begin check-stream-bounds-always-loaded-level-budget
 * @summary Isolates actors owned by World.GetPersistentLevel() and measures actor count, primitive component count, and ticking actor count against persistent-level budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for persistent level budget audit.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
if (PersistentLevel == nullptr)
{
	Throw("World.GetPersistentLevel() returned nullptr.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 PersistentActorCount = 0;
int32 PersistentPrimitiveCount = 0;
int32 PersistentTickingCount = 0;
FJsonArray TickingPersistentActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetOuter() != PersistentLevel)
	{
		continue;
	}

	PersistentActorCount += 1;

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	PersistentPrimitiveCount += Prims.Num();

	if (Actor.IsActorTickEnabled())
	{
		PersistentTickingCount += 1;
		TickingPersistentActors.AddString(Actor.GetActorNameOrLabel());
	}
}

const int32 MaxPersistentActors = 500;
const int32 MaxPersistentTickers = 50;
bool bOverBudget = (PersistentActorCount > MaxPersistentActors) || (PersistentTickingCount > MaxPersistentTickers);

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetStringField("persistentLevelPath", PersistentLevel.GetPathName());
Report.SetNumberField("persistentActorCount", PersistentActorCount);
Report.SetNumberField("persistentPrimitiveCount", PersistentPrimitiveCount);
Report.SetNumberField("persistentTickingCount", PersistentTickingCount);
Report.SetBoolField("overBudget", bOverBudget);
Report.SetArrayField("tickingPersistentActors", TickingPersistentActors);

if (bOverBudget)
{
	Warning(f"Persistent level over budget: {PersistentActorCount} actors ({PersistentTickingCount} ticking, {PersistentPrimitiveCount} primitives).");
}
else
{
	Log(f"Persistent level within budget: {PersistentActorCount} actors, {PersistentPrimitiveCount} primitives, {PersistentTickingCount} ticking.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
