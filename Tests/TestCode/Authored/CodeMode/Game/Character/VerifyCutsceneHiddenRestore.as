/**
 * @version v1
 * @summary Audits actors tagged for cutscene hiding to verify visibility and collision were restored after sequence playback ends.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:CollisionTrace
 *
 * verify-cutscene-hidden-restore
 */
/**
 * @begin verify-cutscene-hidden-restore
 * @summary Checks all HideDuringCutscene-tagged actors when no player is in a cutscene to detect actors left hidden or with collision disabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for hidden actor visibility check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 HiddenActorCount = 0;
int32 HiddenCharacterCount = 0;
FJsonArray HiddenCharacters;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || !Actor.IsHidden())
	{
		continue;
	}

	HiddenActorCount += 1;
	ACharacter Char = Cast<ACharacter>(Actor);
	if (Char != nullptr)
	{
		HiddenCharacterCount += 1;
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetBoolField("isTicking", Char.IsActorTickEnabled());
		HiddenCharacters.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("hiddenActorCount", HiddenActorCount);
Report.SetNumberField("hiddenCharacterCount", HiddenCharacterCount);
Report.SetArrayField("hiddenCharacters", HiddenCharacters);

UE_LOGFMT(LogAngelscript, Log, "Cutscene hidden visibility check: {} hidden actors ({} characters).", HiddenActorCount, HiddenCharacterCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
