/**
 * @version v1
 * @summary Audit NetDormancy settings across replicated actors and flag static actors left on DORM_Never.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-net-dormancy-configuration-by-class
 */
/**
 * @begin audit-net-dormancy-configuration-by-class
 * @summary Tally NetDormancy modes across all replicated actors and report non-moving actors that never go dormant.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for NetDormancy audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 DormNeverCount = 0;
int32 DormAwakeCount = 0;
int32 DormAllCount = 0;
int32 DormPartialCount = 0;
int32 DormInitialCount = 0;
FJsonArray DormancyCandidates;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !Actor.GetIsReplicated())
	{
		continue;
	}

	ENetDormancy Mode = Actor.NetDormancy;
	if (Mode == ENetDormancy::DORM_Never)
	{
		DormNeverCount += 1;
	}
	else if (Mode == ENetDormancy::DORM_Awake)
	{
		DormAwakeCount += 1;
	}
	else if (Mode == ENetDormancy::DORM_DormantAll)
	{
		DormAllCount += 1;
	}
	else if (Mode == ENetDormancy::DORM_DormantPartial)
	{
		DormPartialCount += 1;
	}
	else if (Mode == ENetDormancy::DORM_Initial)
	{
		DormInitialCount += 1;
	}

	if (Mode == ENetDormancy::DORM_Never && !Actor.bReplicateMovement && Cast<APawn>(Actor) == nullptr && Cast<AInfo>(Actor) == nullptr && !Actor.IsActorTickEnabled())
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("netUpdateFrequency", Actor.GetNetUpdateFrequency());
		DormancyCandidates.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("dormNever", DormNeverCount);
Report.SetNumberField("dormAwake", DormAwakeCount);
Report.SetNumberField("dormAll", DormAllCount);
Report.SetNumberField("dormPartial", DormPartialCount);
Report.SetNumberField("dormInitial", DormInitialCount);
Report.SetNumberField("dormancyCandidateCount", DormancyCandidates.Num());
Report.SetArrayField("dormancyCandidates", DormancyCandidates);

Log(f"NetDormancy audit: Never={DormNeverCount}, Awake={DormAwakeCount}, All={DormAllCount}, Partial={DormPartialCount}, Initial={DormInitialCount}, StaticCandidates={DormancyCandidates.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
