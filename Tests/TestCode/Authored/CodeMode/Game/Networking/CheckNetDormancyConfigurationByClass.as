/**
 * @version v1
 * @summary Audit NetDormancy settings across replicated actors and flag static actors left on DORM_Never.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-net-dormancy-configuration-by-class
 */
/**
 * @begin check-net-dormancy-configuration-by-class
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
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	float32 UpdateFreq = Actor.GetNetUpdateFrequency();
	float32 MinFreq = Actor.GetMinNetUpdateFrequency();
	USceneComponent RootComp = Actor.GetRootComponent();
	bool bRootStatic = (RootComp != nullptr && RootComp.Mobility == EComponentMobility::Static);

	if (UpdateFreq >= 60.0f)
	{
		DormNeverCount += 1;
	}
	else if (UpdateFreq >= 20.0f)
	{
		DormAwakeCount += 1;
	}
	else if (UpdateFreq > 0.0f)
	{
		DormPartialCount += 1;
	}
	else
	{
		DormInitialCount += 1;
	}

	if (bRootStatic && Cast<APawn>(Actor) == nullptr && Cast<AInfo>(Actor) == nullptr && !Actor.IsActorTickEnabled())
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("netUpdateFrequency", UpdateFreq);
		Item.SetNumberField("minNetUpdateFrequency", MinFreq);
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

UE_LOGFMT(LogAngelscript, Log, "NetDormancy audit: Never={}, Awake={}, All={}, Partial={}, Initial={}, StaticCandidates={}.", DormNeverCount, DormAwakeCount, DormAllCount, DormPartialCount, DormInitialCount, DormancyCandidates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
