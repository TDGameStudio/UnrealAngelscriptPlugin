/**
 * @version v1
 * @summary Audit FTickFunction entries whose EndTickGroup spans past their starting TickGroup, widening synchronization barriers across physics.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-tick-group-demotions
 */
/**
 * @begin check-tick-group-demotions
 * @summary Compares TickGroup and EndTickGroup on every enabled FTickFunction in FTickTaskManager and flags multi-phase spans.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EndTickGroup span audit.");
}

auto TickFunctions = TickGraph::GetRegisteredTickFunctions(World);
int32 SpanningCount = 0;
int32 PhysicsCrossingCount = 0;
FJsonArray SpanningEntries;

for (int32 Idx = 0; Idx < TickFunctions.Num(); ++Idx)
{
	auto Fn = TickFunctions[Idx];
	if (!Fn.bTickEnabled)
	{
		continue;
	}

	int32 StartGroup = int32(Fn.TickGroup);
	int32 EndGroup = int32(Fn.EndTickGroup);
	if (EndGroup > StartGroup)
	{
		SpanningCount += 1;
		bool bCrossesPhysics = StartGroup <= int32(ETickingGroup::TG_PrePhysics) && EndGroup >= int32(ETickingGroup::TG_PostPhysics);
		if (bCrossesPhysics)
		{
			PhysicsCrossingCount += 1;
		}

		if (SpanningEntries.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("ownerName", Fn.OwnerName);
			Item.SetStringField("ownerClass", Fn.OwnerClassName);
			Item.SetStringField("startTickGroup", FString::Format("{}", Fn.TickGroup));
			Item.SetStringField("endTickGroup", FString::Format("{}", Fn.EndTickGroup));
			Item.SetBoolField("crossesPhysicsBarrier", bCrossesPhysics);
			SpanningEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalRegisteredTicks", TickFunctions.Num());
Report.SetNumberField("multiPhaseSpanningCount", SpanningCount);
Report.SetNumberField("physicsBarrierCrossingCount", PhysicsCrossingCount);
Report.SetArrayField("spanningEntries", SpanningEntries);

UE_LOGFMT(LogAngelscript, Log, "EndTickGroup span audit: {} spanning tick functions ({} crossing physics barrier).", SpanningCount, PhysicsCrossingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
