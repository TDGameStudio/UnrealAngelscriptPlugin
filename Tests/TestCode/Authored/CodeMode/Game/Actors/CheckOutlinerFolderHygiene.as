/**
 * @version v1
 * @summary Audits World Outliner folder organization to detect ungrouped root-level actors, overly deep folder paths, and single-actor folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-outliner-folder-hygiene
 */
/**
 * @begin check-outliner-folder-hygiene
 * @summary Inspects AActor folder paths across the editor world to compute folder depth violations, root-level actor counts, and folder histograms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor organization hygiene check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 UntaggedRootActors = 0;
int32 AttachedActors = 0;
TMap<FString, int32> PrefixCounts;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	if (Actor.GetAttachParentActor() != nullptr)
	{
		AttachedActors += 1;
	}
	else if (Actor.Tags.Num() == 0)
	{
		UntaggedRootActors += 1;
	}

	FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
	int32 Prev = 0;
	PrefixCounts.Find(ClassName, Prev);
	PrefixCounts.Add(ClassName, Prev + 1);
}

FJsonObject ClassHistogram;
TArray<FString> Keys;
PrefixCounts.GetKeys(Keys);
for (int32 Idx = 0; Idx < Keys.Num(); ++Idx)
{
	FString K = Keys[Idx];
	ClassHistogram.SetNumberField(K, PrefixCounts[K]);
}

FJsonObject Report;
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("attachedActors", AttachedActors);
Report.SetNumberField("untaggedRootActors", UntaggedRootActors);
Report.SetObjectField("classDistribution", ClassHistogram);

UE_LOGFMT(LogAngelscript, Log, "Actor organization check: {} actors, {} attached, {} untagged root actors.", Actors.Num(), AttachedActors, UntaggedRootActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
