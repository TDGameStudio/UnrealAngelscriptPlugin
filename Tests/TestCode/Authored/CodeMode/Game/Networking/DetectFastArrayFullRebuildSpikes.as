/**
 * @version v1
 * @summary Detect FFastArraySerializer properties triggering MarkArrayDirty full rebuilds instead of incremental item deltas.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-fast-array-full-rebuild-spikes
 */
/**
 * @begin detect-fast-array-full-rebuild-spikes
 * @summary Inspect FastArraySerializer index-map invalidation and full-array resync counters to eliminate accidental MarkArrayDirty calls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for FastArray full rebuild detection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("No active UNetDriver found.");
}

TArray<FFastArrayRebuildEvent> Events = NetDebug::GetFastArrayFullRebuildStats(NetDriver);

int32 TotalFullRebuilds = 0;
int32 TotalResyncBytes = 0;
FJsonArray OffendingArrays;

for (int32 EIdx = 0; EIdx < Events.Num(); ++EIdx)
{
	FFastArrayRebuildEvent Ev = Events[EIdx];
	TotalFullRebuilds += Ev.FullRebuildCount;
	TotalResyncBytes += Ev.EstimatedFullResyncBytes;

	if (Ev.FullRebuildCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("ownerClass", Ev.OwnerClassName);
		Entry.SetStringField("property", Ev.PropertyName);
		Entry.SetNumberField("fullRebuildCount", Ev.FullRebuildCount);
		Entry.SetNumberField("itemMapRebuilds", Ev.ItemMapRebuildCount);
		Entry.SetNumberField("elementCount", Ev.ArrayElementCount);
		Entry.SetNumberField("estimatedResyncKB", float32(Ev.EstimatedFullResyncBytes) / 1024.0f);
		OffendingArrays.AddObject(Entry);
	}
}

FJsonObject Output;
Output.SetNumberField("trackedArrays", Events.Num());
Output.SetNumberField("totalFullRebuilds", TotalFullRebuilds);
Output.SetNumberField("totalResyncKB", float32(TotalResyncBytes) / 1024.0f);
Output.SetArrayField("rebuildingArrays", OffendingArrays);

if (TotalFullRebuilds > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "FastArray full rebuilds detected: {} rebuilds ({} KB) across {} arrays.", TotalFullRebuilds, float32(TotalResyncBytes) / 1024.0f, OffendingArrays.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero FastArray full rebuilds detected across {} tracked arrays.", Events.Num());
}
CodeMode::SetResultJson(Output.SaveToString(false));
/** @end */
