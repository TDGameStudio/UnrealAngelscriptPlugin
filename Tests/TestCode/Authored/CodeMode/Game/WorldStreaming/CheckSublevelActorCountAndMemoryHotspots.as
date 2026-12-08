/**
 * @version v1
 * @summary Audits loaded runtime streaming sublevels for actor count spikes, tickable actor density, and resident package memory hotspots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LevelStreaming
 *
 * check-sublevel-actor-count-and-memory-hotspots
 */
/**
 * @begin check-sublevel-actor-count-and-memory-hotspots
 * @summary Queries ULevel internal actor arrays and memory budgets via LevelStreamingDebug to rank heaviest loaded runtime sublevels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for sublevel memory hotspot audit.");
}

const int32 ActorCountBudget = 1500;
const float32 MemoryBudgetMb = 128.0f;

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 AuditedLoadedCount = 0;
int32 HotspotCount = 0;
float32 TotalResidentMb = 0.0f;
FJsonArray Hotspots;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr || !Sublevel.IsLevelLoaded())
	{
		continue;
	}

	AuditedLoadedCount += 1;
	int32 ActorCount = 0;
	int32 TickableActorCount = 0;
	float32 ResidentMemoryMb = 0.0f;
	LevelStreamingDebug::GetLoadedLevelFootprint(Sublevel, ActorCount, TickableActorCount, ResidentMemoryMb);

	TotalResidentMb += ResidentMemoryMb;

	if (ActorCount > ActorCountBudget || ResidentMemoryMb > MemoryBudgetMb)
	{
		HotspotCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("packageName", FString::Format("{}", Sublevel.GetWorldAssetPackageFName()));
		Entry.SetNumberField("actorCount", ActorCount);
		Entry.SetNumberField("tickableActorCount", TickableActorCount);
		Entry.SetNumberField("residentMemoryMb", ResidentMemoryMb);
		Hotspots.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedLoadedSublevels", AuditedLoadedCount);
Report.SetNumberField("actorCountBudget", ActorCountBudget);
Report.SetNumberField("memoryBudgetMb", MemoryBudgetMb);
Report.SetNumberField("totalResidentMb", TotalResidentMb);
Report.SetNumberField("hotspotCount", HotspotCount);
Report.SetArrayField("hotspots", Hotspots);

UE_LOGFMT(LogAngelscript, Log, "Sublevel hotspot audit: {} of {} loaded sublevels exceed actor or memory budgets ({} MB total).", HotspotCount, AuditedLoadedCount, TotalResidentMb);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
