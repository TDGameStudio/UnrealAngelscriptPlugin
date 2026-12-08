/**
 * @version v1
 * @summary Audits Enhanced Input Mapping Context stacks to verify temporary dialogue or cutscene contexts are removed on exit.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Input
 * @topic Cap:RuntimeDeepDebug
 *
 * check-enhanced-input-post-dialogue
 */
/**
 * @begin check-enhanced-input-post-dialogue
 * @summary Inspects UEnhancedInputLocalPlayerSubsystem applied UInputMappingContexts and priorities per local player to catch leaked dialogue contexts or missing gameplay mappings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Enhanced Input context stack audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 AuditedPlayers = 0;
FJsonArray StackIssues;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	APlayerController PC = Controllers[i];
	if (PC == nullptr)
	{
		continue;
	}

	AuditedPlayers += 1;
	bool bInDialogueOrCutscene = PC.ActorHasTag(FName("State:InDialogue")) || PC.ActorHasTag(FName("State:InCutscene"));

	TArray<FEnhancedInputContextEntry> ActiveContexts;
	InputDebug::GetActiveInputMappingContexts(PC, ActiveContexts);

	bool bHasCoreGameplayContext = false;
	FJsonArray LeakedTransientContexts;
	for (int32 c = 0; c < ActiveContexts.Num(); ++c)
	{
		FString Name = ActiveContexts[c].ContextAssetName;
		if (Name.Contains("Gameplay") || Name.Contains("Locomotion") || Name.Contains("Default"))
		{
			bHasCoreGameplayContext = true;
		}
		if (!bInDialogueOrCutscene && (Name.Contains("Dialogue") || Name.Contains("Cutscene") || Name.Contains("Cinematic")))
		{
			LeakedTransientContexts.AddString(Name);
		}
	}

	if (!bInDialogueOrCutscene && (!bHasCoreGameplayContext || LeakedTransientContexts.Num() > 0))
	{
		FJsonObject Entry;
		Entry.SetStringField("playerController", PC.GetActorNameOrLabel());
		Entry.SetNumberField("activeContextCount", ActiveContexts.Num());
		Entry.SetBoolField("hasCoreGameplayContext", bHasCoreGameplayContext);
		Entry.SetArrayField("leakedTransientContexts", LeakedTransientContexts);
		StackIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedPlayers", AuditedPlayers);
Report.SetNumberField("issueCount", StackIssues.Num());
Report.SetArrayField("stackIssues", StackIssues);

if (StackIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Enhanced Input context audit detected {} players with leaked dialogue/cutscene contexts or missing gameplay mappings.", StackIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Enhanced Input context stack audit clean across {} local players.", AuditedPlayers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
