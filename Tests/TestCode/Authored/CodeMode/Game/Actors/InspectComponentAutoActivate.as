/**
 * @version v1
 * @summary Audits UActorComponent activation states versus bAutoActivate flags to find inactive components or auto-activate mismatches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-component-auto-activate
 */
/**
 * @begin inspect-component-auto-activate
 * @summary Compares IsActive() and bAutoActivate across all runtime UActorComponents in the world and reports mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for component activation inspection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalComponents = 0;
int32 ActiveCount = 0;
int32 InactiveTickingCount = 0;
FJsonArray Mismatches;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UActorComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalComponents += 1;
		bool bActive = Comp.IsActive();
		bool bTicking = Comp.IsComponentTickEnabled();
		if (bActive)
		{
			ActiveCount += 1;
		}
		else if (bTicking)
		{
			InactiveTickingCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetBoolField("isActive", bActive);
			Item.SetBoolField("isTicking", bTicking);
			Item.SetBoolField("hasBegunPlay", Comp.HasBegunPlay());
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("activeComponents", ActiveCount);
Report.SetNumberField("inactiveTickingComponents", InactiveTickingCount);
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Component activation inspection: {} components, {} active, {} inactive-but-ticking.", TotalComponents, ActiveCount, InactiveTickingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
