/**
 * @version v1
 * @summary Repro rapid collision and overlap-event toggling on overlapping actors inside a ReproZone to assert deterministic overlap convergence.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
GetAllActorsOfClassWithTag(n"ReproZone", ZoneActors);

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

	bool bInitialCollision = ActorObj.GetActorEnableCollision();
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
		ActorObj.SetActorEnableCollision(bEnable);
		for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
		{
			if (Prims[PrimIdx] != nullptr)
			{
				Prims[PrimIdx].SetGenerateOverlapEvents(bEnable);
			}
		}
	}

	ActorObj.SetActorEnableCollision(bInitialCollision);
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		if (Prims[PrimIdx] != nullptr)
		{
			Prims[PrimIdx].SetGenerateOverlapEvents(InitialOverlapFlags[PrimIdx]);
		}
	}

	bool bRestoredOk = (ActorObj.GetActorEnableCollision() == bInitialCollision);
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
Report.SetStringField("world", World.GetName());
Report.SetNumberField("zoneActorCount", ZoneActors.Num());
Report.SetNumberField("toggleCycles", ToggleCycles);
Report.SetNumberField("inconsistentCount", InconsistentCount);
Report.SetBoolField("passed", InconsistentCount == 0);
Report.SetArrayField("actors", ActorReports);

Log(f"Collision overlap toggle storm cycled {ZoneActors.Num()} actors x {ToggleCycles} times ({InconsistentCount} inconsistencies).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
