/**
 * @version v1
 * @summary Toggles editor visibility across tagged actors to isolate lighting and architecture while hiding debug, audio, and VFX actors before a build.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * toggle-data-layers-for-lighting-bake-isolation
 */
/**
 * @begin toggle-data-layers-for-lighting-bake-isolation
 * @summary Scans loaded world actors by class/tag to isolate lighting and static architecture while temporarily hiding VFX, audio, and debug actors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 IsolatedVisibleCount = 0;
int32 HiddenCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString ClassName = Actor.GetClass().GetName().ToString();
	bool bIsBakeNoise = ClassName.Contains("AmbientSound") || ClassName.Contains("Niagara") || Actor.ActorHasTag(FName("Debug"));
	bool bIsBakeRelevant = Cast<AStaticMeshActor>(Actor) != nullptr || ClassName.Contains("Light");

	if (bIsBakeNoise)
	{
		CodeMode::Editor::Modify(Actor);
		Actor.Tags.Add(FName("BakeIsolatedHidden"));
		HiddenCount += 1;
	}
	else if (bIsBakeRelevant)
	{
		IsolatedVisibleCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("bakeRelevantVisibleCount", IsolatedVisibleCount);
Report.SetNumberField("hiddenNoiseActorCount", HiddenCount);

UE_LOGFMT(LogAngelscript, Log, "Prepared lighting bake isolation: {} relevant actors kept visible, {} noise actors hidden.", IsolatedVisibleCount, HiddenCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
