/**
 * @version v1
 * @summary Batch toggles editor viewport visibility and in-game hidden state on tagged greybox helper actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-toggle-actor-editor-visibility-by-tag
 */
/**
 * @begin batch-toggle-actor-editor-visibility-by-tag
 * @summary Inverts the current hidden state of GreyboxHelper actors in both editor viewport and runtime game view.
 * @topic CodeMode
 */
TArray<AActor> HelperActors;
GetAllActorsOfClassWithTag(FName("GreyboxHelper"), HelperActors);

int32 HiddenCount = 0;
int32 ShownCount = 0;
FJsonArray ToggledActors;

for (int32 Index = 0; Index < HelperActors.Num(); ++Index)
{
	AActor Helper = HelperActors[Index];
	if (Helper == nullptr)
	{
		continue;
	}

	bool bWasHidden = Helper.IsHidden();
	bool bNewHiddenState = !bWasHidden;

	Helper.Modify();
	{ USceneComponent _Root = Helper.GetRootComponent(); if (_Root != nullptr) { _Root.SetHiddenInGame(bNewHiddenState, true); _Root.SetVisibility(!bNewHiddenState, true); } }

	if (bNewHiddenState)
	{
		HiddenCount += 1;
	}
	else
	{
		ShownCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Helper.GetActorNameOrLabel());
	Entry.SetBoolField("wasHidden", bWasHidden);
	Entry.SetBoolField("isNowHidden", bNewHiddenState);
	ToggledActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("helperCount", HelperActors.Num());
Report.SetNumberField("nowHiddenCount", HiddenCount);
Report.SetNumberField("nowShownCount", ShownCount);
Report.SetArrayField("toggledActors", ToggledActors);

UE_LOGFMT(LogAngelscript, Log, "Toggled visibility on {} GreyboxHelper actors ({} hidden, {} shown).", HelperActors.Num(), HiddenCount, ShownCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
