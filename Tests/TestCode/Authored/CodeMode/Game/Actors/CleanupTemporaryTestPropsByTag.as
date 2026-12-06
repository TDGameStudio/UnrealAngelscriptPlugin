/**
 * @version v1
 * @summary Cleans up temporary QA and test-rig actors matching known disposable tags while skipping actors tagged as protected.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * cleanup-temporary-test-props-by-tag
 */
/**
 * @begin cleanup-temporary-test-props-by-tag
 * @summary Destroys actors carrying TempProp, QAPlaceholder, or TestRig tags unless they also carry KeepInLevel, and logs every removed actor.
 * @topic CodeMode
 */
TArray<FName> DisposableTags;
DisposableTags.Add(n"TempProp");
DisposableTags.Add(n"QAPlaceholder");
DisposableTags.Add(n"TestRig");

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 DestroyedCount = 0;
int32 ProtectedSkipCount = 0;
FJsonArray RemovedActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Candidate = AllActors[Index];
	if (Candidate == nullptr || (Candidate.GetRootComponent() != nullptr && Candidate.GetRootComponent().IsBeingDestroyed()))
	{
		continue;
	}

	bool bIsDisposable = false;
	for (int32 TagIdx = 0; TagIdx < DisposableTags.Num(); ++TagIdx)
	{
		if (Candidate.ActorHasTag(DisposableTags[TagIdx]))
		{
			bIsDisposable = true;
			break;
		}
	}

	if (!bIsDisposable)
	{
		continue;
	}

	if (Candidate.ActorHasTag(n"KeepInLevel"))
	{
		ProtectedSkipCount += 1;
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Candidate.GetActorNameOrLabel());
	Entry.SetStringField("class", f"{Candidate.GetClass().GetName()}");
	RemovedActors.AddObject(Entry);

	Candidate.DestroyActor();
	DestroyedCount += 1;
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("destroyedCount", DestroyedCount);
Report.SetNumberField("protectedSkipCount", ProtectedSkipCount);
Report.SetArrayField("removedActors", RemovedActors);

Log(f"Destroyed {DestroyedCount} temporary test props ({ProtectedSkipCount} protected actors preserved).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
