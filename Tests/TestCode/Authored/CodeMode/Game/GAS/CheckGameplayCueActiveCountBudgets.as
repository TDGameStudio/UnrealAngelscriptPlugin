/**
 * @version v1
 * @summary Audits active looping GameplayCue counts per actor and world-wide against VFX and SFX runtime budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:RuntimeDeepDebug
 *
 * check-gameplay-cue-active-count-budgets
 */
/**
 * @begin check-gameplay-cue-active-count-budgets
 * @summary Inspects UAbilitySystemComponent active GameplayCue containers and UGameplayCueManager instanced cue actors to enforce per-actor and global cue budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameplayCue budget audit.");
}

const int32 MaxActiveCuesPerActor = 12;
const int32 MaxWorldActiveCues = 128;
const int32 MaxDuplicateCueTagPerActor = 2;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 WorldTotalCues = 0;
int32 OverBudgetActors = 0;
TMap<FString, int32> GlobalCueTagCounts;
FJsonArray FlaggedActors;

for (int32 i = 0; i < Actors.Num(); ++i)
{
	AActor Actor = Actors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	UAbilitySystemComponent ASC = GASDebug::GetAbilitySystemComponent(Actor);
	if (ASC == nullptr)
	{
		continue;
	}

	TArray<FName> ActiveCueTags;
	GASDebug::GetActiveGameplayCueTags(ASC, ActiveCueTags);
	WorldTotalCues += ActiveCueTags.Num();

	TMap<FString, int32> PerActorTagCounts;
	int32 MaxDuplicateCount = 0;
	for (int32 c = 0; c < ActiveCueTags.Num(); ++c)
	{
		FString TagStr = ActiveCueTags[c].ToString();
		int32 LocalCount = 1;
		if (PerActorTagCounts.Contains(TagStr))
		{
			LocalCount = PerActorTagCounts[TagStr] + 1;
		}
		PerActorTagCounts.Add(TagStr, LocalCount);
		if (LocalCount > MaxDuplicateCount)
		{
			MaxDuplicateCount = LocalCount;
		}

		int32 GlobalCount = 1;
		if (GlobalCueTagCounts.Contains(TagStr))
		{
			GlobalCount = GlobalCueTagCounts[TagStr] + 1;
		}
		GlobalCueTagCounts.Add(TagStr, GlobalCount);
	}

	if (ActiveCueTags.Num() > MaxActiveCuesPerActor || MaxDuplicateCount > MaxDuplicateCueTagPerActor)
	{
		OverBudgetActors += 1;
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("activeCueCount", ActiveCueTags.Num());
		Entry.SetNumberField("maxDuplicateTagCount", MaxDuplicateCount);
		Entry.SetBoolField("exceedsPerActorBudget", ActiveCueTags.Num() > MaxActiveCuesPerActor);
		FlaggedActors.AddObject(Entry);
	}
}

FJsonObject TopTags;
for (auto& __Pair : GlobalCueTagCounts)
{
	auto TagKey = __Pair.Key;
	auto TagCount = __Pair.Value;
	if (TagCount >= 4)
	{
		TopTags.SetNumberField(TagKey, TagCount);
	}
}

bool bWorldBudgetExceeded = (WorldTotalCues > MaxWorldActiveCues);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("worldTotalActiveCues", WorldTotalCues);
Report.SetNumberField("worldCueBudget", MaxWorldActiveCues);
Report.SetBoolField("worldBudgetExceeded", bWorldBudgetExceeded);
Report.SetNumberField("overBudgetActorCount", OverBudgetActors);
Report.SetObjectField("highFrequencyCueTags", TopTags);
Report.SetArrayField("flaggedActors", FlaggedActors);

if (bWorldBudgetExceeded || OverBudgetActors > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GameplayCue budget audit flagged {} actors and {}/{} total active cues.", OverBudgetActors, WorldTotalCues, MaxWorldActiveCues);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GameplayCue budget audit passed with {}/{} active cues across world.", WorldTotalCues, MaxWorldActiveCues);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
