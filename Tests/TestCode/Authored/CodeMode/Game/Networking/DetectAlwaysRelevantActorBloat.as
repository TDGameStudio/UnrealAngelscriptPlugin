/**
 * @version v1
 * @summary Detect bAlwaysRelevant actor bloat by grouping always-relevant actors by class and flagging unexpected world props.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-always-relevant-actor-bloat
 */
/**
 * @begin detect-always-relevant-actor-bloat
 * @summary Count actors marked bAlwaysRelevant and bOnlyRelevantToOwner across the world to catch accidental always-relevant bloat.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for relevance flag audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AlwaysRelevantTotal = 0;
int32 OwnerOnlyTotal = 0;
TMap<FString, int32> AlwaysRelevantByClass;
FJsonArray SuspiciousAlwaysRelevant;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	if (Actor.GetOwner() != nullptr)
	{
		OwnerOnlyTotal += 1;
	}

	if (Actor.GetNetCullDistanceSquared() > 0.0f)
	{
		continue;
	}

	AlwaysRelevantTotal += 1;
	FString ClassName = Actor.GetClass().GetName().ToString();
	int32 Existing = 0;
	if (AlwaysRelevantByClass.Find(ClassName, Existing))
	{
		AlwaysRelevantByClass[ClassName] = Existing + 1;
	}
	else
	{
		AlwaysRelevantByClass.Add(ClassName, 1);
	}

	bool bExpectedAlwaysRelevant = (Cast<AGameStateBase>(Actor) != nullptr || Cast<APlayerState>(Actor) != nullptr || Cast<AInfo>(Actor) != nullptr);
	if (!bExpectedAlwaysRelevant)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", ClassName);
		Item.SetNumberField("netUpdateFrequency", Actor.GetNetUpdateFrequency());
		SuspiciousAlwaysRelevant.AddObject(Item);
	}
}

FJsonObject ClassHistogram;
TArray<FString> ClassKeys;
AlwaysRelevantByClass.GetKeys(ClassKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassKeys.Num(); ++KeyIdx)
{
	FString ClassName = ClassKeys[KeyIdx];
	ClassHistogram.SetNumberField(ClassName, AlwaysRelevantByClass[ClassName]);
}

FJsonObject Report;
Report.SetNumberField("alwaysRelevantTotal", AlwaysRelevantTotal);
Report.SetNumberField("onlyRelevantToOwnerTotal", OwnerOnlyTotal);
Report.SetNumberField("suspiciousCount", SuspiciousAlwaysRelevant.Num());
Report.SetObjectField("alwaysRelevantByClass", ClassHistogram);
Report.SetArrayField("suspiciousActors", SuspiciousAlwaysRelevant);

if (SuspiciousAlwaysRelevant.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} non-Info actors with bAlwaysRelevant=true.", SuspiciousAlwaysRelevant.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Always-relevant audit clean: {} always-relevant actors, all expected types.", AlwaysRelevantTotal);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
