/**
 * @version v1
 * @summary Scans the active world for actors missing a RootComponent and categorizes them by class to spot misconfigured spatial actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actors-without-root-component
 */
/**
 * @begin check-actors-without-root-component
 * @summary Checks GetRootComponent() == nullptr on every world actor, separates AInfo managers from spatial actors, and emits a class breakdown.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ExpectedInfoCount = 0;
FJsonArray UnexpectedRootlessActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	if (Actor.GetRootComponent() != nullptr)
	{
		continue;
	}

	if (Cast<AInfo>(Actor) != nullptr)
	{
		ExpectedInfoCount += 1;
		continue;
	}

	FJsonObject Item;
	Item.SetStringField("actor", Actor.GetActorNameOrLabel());
	Item.SetStringField("class", FString::Format("{}", Actor.GetClass().GetName()));
	Item.SetBoolField("isHidden", Actor.IsHidden());
	UnexpectedRootlessActors.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("expectedRootlessInfoActors", ExpectedInfoCount);
Report.SetNumberField("unexpectedRootlessCount", UnexpectedRootlessActors.Num());
Report.SetArrayField("unexpectedRootlessActors", UnexpectedRootlessActors);

UE_LOGFMT(LogAngelscript, Log, "Root component audit: {} unexpected rootless actors ({} expected AInfo actors).", UnexpectedRootlessActors.Num(), ExpectedInfoCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
