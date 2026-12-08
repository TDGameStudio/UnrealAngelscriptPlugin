/**
 * @version v1
 * @summary Cross-checks live UEnhancedInputComponent action bindings against active UEnhancedInputLocalPlayerSubsystem contexts to find orphaned bindings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EnhancedInput
 * @topic Cap:RuntimeDeepDebug
 *
 * check-enhanced-input-comp-orphaned-bindings
 */
/**
 * @begin check-enhanced-input-comp-orphaned-bindings
 * @summary Collects bound UInputAction references from runtime UEnhancedInputComponent instances and flags actions absent from active mapping contexts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for EnhancedInput component binding audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray OrphanedBindings;
int32 InspectedComponents = 0;
int32 TotalActionBindings = 0;

for (int32 c = 0; c < Controllers.Num(); ++c)
{
	APlayerController PC = Controllers[c];
	if (PC == nullptr || !PC.IsLocalController())
	{
		continue;
	}

	TSet<FString> ActiveMappedActions;
	EnhancedInputDebug::GetActiveMappedActionPaths(PC, ActiveMappedActions);

	TArray<UEnhancedInputComponent> InputComps;
	PC.GetComponentsByClass(InputComps);
	APawn Pawn = PC.GetControlledPawn();
	if (Pawn != nullptr)
	{
		TArray<UEnhancedInputComponent> PawnComps;
		Pawn.GetComponentsByClass(PawnComps);
		for (int32 p = 0; p < PawnComps.Num(); ++p)
		{
			InputComps.Add(PawnComps[p]);
		}
	}

	for (int32 ic = 0; ic < InputComps.Num(); ++ic)
	{
		UEnhancedInputComponent Comp = InputComps[ic];
		if (Comp == nullptr)
		{
			continue;
		}

		InspectedComponents++;
		TArray<FString> BoundActionPaths;
		EnhancedInputDebug::GetBoundActionPaths(Comp, BoundActionPaths);

		for (int32 b = 0; b < BoundActionPaths.Num(); ++b)
		{
			TotalActionBindings++;
			FString ActionPath = BoundActionPaths[b];
			if (!ActiveMappedActions.Contains(ActionPath))
			{
				FJsonObject Orphan;
				Orphan.SetStringField("playerController", PC.GetActorNameOrLabel());
				Orphan.SetStringField("ownerActor", Comp.GetOwner() != nullptr ? Comp.GetOwner().GetActorNameOrLabel() : "None");
				Orphan.SetStringField("unmappedAction", ActionPath);
				OrphanedBindings.AddObject(Orphan);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedInputComponents", InspectedComponents);
Report.SetNumberField("totalActionBindings", TotalActionBindings);
Report.SetNumberField("orphanedBindingCount", OrphanedBindings.Num());
Report.SetArrayField("orphanedBindings", OrphanedBindings);

UE_LOGFMT(LogAngelscript, Log, "Live EnhancedInput binding audit in {}: {} bindings on {} components; {} not mapped in any active context.", World.GetName(), TotalActionBindings, InspectedComponents, OrphanedBindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
