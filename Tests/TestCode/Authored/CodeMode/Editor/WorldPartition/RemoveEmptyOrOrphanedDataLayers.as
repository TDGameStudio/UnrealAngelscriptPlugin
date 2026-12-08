/**
 * @version v1
 * @summary Checks DataLayer tag occupancy and detaches actors from temporary Temp_ scratch DataLayer tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * remove-empty-or-orphaned-data-layer-assignments
 */
/**
 * @begin remove-empty-or-orphaned-data-layer-assignments
 * @summary Scans loaded actors for temporary Temp_ DataLayer tags and removes scratch assignments under transaction safety.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 CleanedActors = 0;
int32 RemovedTags = 0;
FJsonArray CleanedLabels;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<FName> KeptTags;
	int32 ActorRemoved = 0;
	for (int32 TagIdx = 0; TagIdx < Actor.Tags.Num(); ++TagIdx)
	{
		FString TagStr = Actor.Tags[TagIdx].ToString();
		if (TagStr.StartsWith("DataLayer:Temp_") || TagStr.StartsWith("Temp_"))
		{
			ActorRemoved += 1;
		}
		else
		{
			KeptTags.Add(Actor.Tags[TagIdx]);
		}
	}

	if (ActorRemoved > 0)
	{
		CodeMode::Editor::Modify(Actor);
		Actor.Tags = KeptTags;
		CleanedActors += 1;
		RemovedTags += ActorRemoved;
		CleanedLabels.AddString(Actor.GetActorNameOrLabel());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("cleanedActorCount", CleanedActors);
Report.SetNumberField("removedTempTagCount", RemovedTags);
Report.SetArrayField("cleanedActors", CleanedLabels);

UE_LOGFMT(LogAngelscript, Log, "Cleaned {} temporary DataLayer tags across {} actors.", RemovedTags, CleanedActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
