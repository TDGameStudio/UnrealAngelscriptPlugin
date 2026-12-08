/**
 * @version v1
 * @summary Detects MassEntity chunk fragmentation by comparing allocated chunk capacity against live entity occupancy per archetype.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * detect-mass-chunk-fragmentation
 */
/**
 * @begin detect-mass-chunk-fragmentation
 * @summary Computes chunk fill ratios across FMassArchetypeData allocations and flags sparsely populated archetypes wasting memory.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for MassEntity chunk fragmentation audit.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not available in the current world.");
}

TArray<FMassChunkOccupancyInfo> ChunkInfos;
MassDebug::GetArchetypeChunkOccupancy(MassSubsystem, ChunkInfos);

const float32 MinHealthyFillRatio = 0.45f;
const int32 MinChunksToFlag = 4;

int32 TotalAllocatedChunks = 0;
int32 TotalWastedBytes = 0;
FJsonArray FragmentedArchetypes;

for (int32 Index = 0; Index < ChunkInfos.Num(); ++Index)
{
	FMassChunkOccupancyInfo Info = ChunkInfos[Index];
	TotalAllocatedChunks += Info.AllocatedChunks;

	int32 TotalCapacity = Info.AllocatedChunks * Info.EntitiesPerChunk;
	if (TotalCapacity <= 0 || Info.AllocatedChunks < MinChunksToFlag)
	{
		continue;
	}

	float32 FillRatio = float32(Info.LiveEntities) / float32(TotalCapacity);
	if (FillRatio < MinHealthyFillRatio)
	{
		int32 UnusedSlots = TotalCapacity - Info.LiveEntities;
		int32 EstimatedWastedBytes = UnusedSlots * Info.BytesPerEntity;
		TotalWastedBytes += EstimatedWastedBytes;

		FJsonObject Entry;
		Entry.SetStringField("archetypeLabel", Info.ArchetypeLabel);
		Entry.SetNumberField("allocatedChunks", Info.AllocatedChunks);
		Entry.SetNumberField("liveEntities", Info.LiveEntities);
		Entry.SetNumberField("totalCapacity", TotalCapacity);
		Entry.SetNumberField("fillRatio", FillRatio);
		Entry.SetNumberField("estimatedWastedBytes", EstimatedWastedBytes);
		FragmentedArchetypes.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Fragmented Mass archetype {}: fillRatio={}, chunks={}.", Info.ArchetypeLabel, FillRatio, Info.AllocatedChunks);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedArchetypes", ChunkInfos.Num());
Report.SetNumberField("totalAllocatedChunks", TotalAllocatedChunks);
Report.SetNumberField("fragmentedCount", FragmentedArchetypes.Num());
Report.SetNumberField("estimatedWastedBytes", TotalWastedBytes);
Report.SetArrayField("fragmentedArchetypes", FragmentedArchetypes);

UE_LOGFMT(LogAngelscript, Log, "Mass chunk fragmentation audit: {} fragmented archetypes across {} chunks.", FragmentedArchetypes.Num(), TotalAllocatedChunks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
