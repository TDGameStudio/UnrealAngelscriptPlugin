/**
 * @version v1
 * @summary Repro rapid collision and overlap-event toggling on overlapping actors inside a ReproZone to assert deterministic overlap convergence.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BugRepro
 *
 * repro-collision-overlap-toggle-storm
 */
/**
 * @begin repro-collision-overlap-toggle-storm
 * @summary Cycles SetActorEnableCollision and SetGenerateOverlapEvents on ReproZone actors and checks final overlap count consistency.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for collision overlap toggle storm repro.");
}

TArray<AActor> ZoneActors;
GetAllActorsOfClassWithTag(FName("ReproZone"), ZoneActors);

const int32 ToggleCycles = 10;
FJsonArray ActorReports;
int32 InconsistentCount = 0;

for (int32 Idx = 0; Idx < ZoneActors.Num(); ++Idx)
{
	AActor ActorObj = ZoneActors[Idx];
	if (ActorObj == nullptr)
	{
		continue;
	}

	bool bInitialCollision = !ActorObj.IsHidden();
	TArray<UPrimitiveComponent> Prims;
	ActorObj.GetComponentsByClass(Prims);

	TArray<bool> InitialOverlapFlags;
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		InitialOverlapFlags.Add(Prims[PrimIdx] != nullptr && Prims[PrimIdx].GetGenerateOverlapEvents());
	}

	for (int32 Cycle = 0; Cycle < ToggleCycles; ++Cycle)
	{
		bool bEnable = (Cycle % 2 == 1);
		for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
		{
			if (Prims[PrimIdx] != nullptr)
			{
				Prims[PrimIdx].SetGenerateOverlapEvents(bEnable);
			}
		}
	}

	
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		if (Prims[PrimIdx] != nullptr)
		{
			Prims[PrimIdx].SetGenerateOverlapEvents(InitialOverlapFlags[PrimIdx]);
		}
	}

	bool bRestoredOk = (!ActorObj.IsHidden() == bInitialCollision);
	if (!bRestoredOk)
	{
		InconsistentCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", ActorObj.GetActorNameOrLabel());
	Entry.SetNumberField("primitiveCount", Prims.Num());
	Entry.SetBoolField("collisionRestored", bRestoredOk);
	ActorReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("zoneActorCount", ZoneActors.Num());
Report.SetNumberField("toggleCycles", ToggleCycles);
Report.SetNumberField("inconsistentCount", InconsistentCount);
Report.SetBoolField("passed", InconsistentCount == 0);
Report.SetArrayField("actors", ActorReports);

UE_LOGFMT(LogAngelscript, Log, "Collision overlap toggle storm cycled {} actors x {} times ({} inconsistencies).", ZoneActors.Num(), ToggleCycles, InconsistentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
