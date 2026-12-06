/**
 * @version v1
 * @summary Duplicates selected level actors into a linear array with fixed step offset to rapidly construct fences or colonnades.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * duplicate-and-linear-offset-array
 */
/**
 * @begin duplicate-and-linear-offset-array
 * @summary Calls UEditorActorSubsystem::DuplicateActors across four steps, shifting each duplicated batch by a cumulative 300 cm X offset.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> SourceSelection = ActorSubsystem.GetSelectedLevelActors();
int32 CopyCount = 4;
FVector StepOffset(300.0, 0.0, 0.0);
int32 TotalCreated = 0;
FJsonArray CreatedLabels;

if (SourceSelection.Num() == 0)
{
	Warning("No level actors are currently selected for linear array duplication.");
}
else
{
	for (int32 Step = 1; Step <= CopyCount; ++Step)
	{
		TArray<AActor> Copies = ActorSubsystem.DuplicateActors(SourceSelection);
		FVector CumulativeOffset = StepOffset * float64(Step);

		for (int32 Index = 0; Index < Copies.Num(); ++Index)
		{
			AActor Copy = Copies[Index];
			if (Copy == nullptr)
			{
				continue;
			}

			Copy.Modify();
			Copy.SetActorLocation(Copy.GetActorLocation() + CumulativeOffset);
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

Log(f"Created {TotalCreated} duplicated actors across {CopyCount} linear offset steps.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
