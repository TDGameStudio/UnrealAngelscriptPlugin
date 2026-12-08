/**
 * @version v1
 * @summary Duplicates selected level actors into a linear array with fixed step offset to rapidly construct fences or colonnades.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * duplicate-and-linear-offset-array
 */
/**
 * @begin duplicate-and-linear-offset-array
 * @summary Calls UEditorActorSubsystem::DuplicateActors across four steps, shifting each duplicated batch by a cumulative 300 cm X offset.
 * @topic CodeMode
 */

TArray<AActor> SourceSelection = CodeMode::Editor::GetSelectedActors();
int32 CopyCount = 4;
FVector StepOffset(300.0, 0.0, 0.0);
int32 TotalCreated = 0;
FJsonArray CreatedLabels;

if (SourceSelection.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No level actors are currently selected for linear array duplication.");
}
else
{
	for (int32 Step = 1; Step <= CopyCount; ++Step)
	{
		FVector CumulativeOffset = StepOffset * float64(Step);

		for (int32 Index = 0; Index < SourceSelection.Num(); ++Index)
		{
			AActor Source = SourceSelection[Index];
			if (Source == nullptr)
			{
				continue;
			}

			AActor Copy = SpawnActor(Source.GetClass(), Source.GetActorLocation() + CumulativeOffset, Source.GetActorRotation());
			if (Copy == nullptr)
			{
				continue;
			}

			Copy.Modify();
			Copy.SetActorScale3D(Source.GetActorScale3D());
			TotalCreated += 1;
			CreatedLabels.AddString(Copy.GetActorNameOrLabel());
		}
	}
}

FJsonObject Report;
Report.SetNumberField("sourceCount", SourceSelection.Num());
Report.SetNumberField("copySteps", CopyCount);
Report.SetNumberField("totalCreated", TotalCreated);
Report.SetArrayField("createdActors", CreatedLabels);

UE_LOGFMT(LogAngelscript, Log, "Created {} duplicated actors across {} linear offset steps.", TotalCreated, CopyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
