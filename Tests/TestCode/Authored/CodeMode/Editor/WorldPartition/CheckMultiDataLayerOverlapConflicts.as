/**
 * @version v1
 * @summary Detects actors assigned to mutually exclusive DataLayers such as conflicting day/night lighting or multiple quest phases.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-multi-data-layer-conflicts
 */
/**
 * @begin check-multi-data-layer-conflicts
 * @summary Scans all loaded actors for mutually exclusive Day/Night or multiple QuestPhase DataLayer tags.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for DataLayer overlap conflict check.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Conflicts;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	bool bHasDay = false;
	bool bHasNight = false;
	int32 QuestPhaseCount = 0;

	for (int32 TagIdx = 0; TagIdx < Actor.Tags.Num(); ++TagIdx)
	{
		FString TagStr = Actor.Tags[TagIdx].ToString();
		if (TagStr.Contains("Day"))
		{
			bHasDay = true;
		}
		if (TagStr.Contains("Night"))
		{
			bHasNight = true;
		}
		if (TagStr.Contains("QuestPhase"))
		{
			QuestPhaseCount += 1;
		}
	}

	if ((bHasDay && bHasNight) || QuestPhaseCount > 1)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetBoolField("dayNightConflict", bHasDay && bHasNight);
		Entry.SetNumberField("questPhaseCount", QuestPhaseCount);
		Conflicts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("conflictCount", Conflicts.Num());
Report.SetArrayField("conflicts", Conflicts);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} actors for DataLayer conflicts: {} found.", AllActors.Num(), Conflicts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
