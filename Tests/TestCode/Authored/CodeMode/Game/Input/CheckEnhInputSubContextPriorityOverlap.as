/**
 * @version v1
 * @summary Inspects applied UInputMappingContext stacks on local players to detect priority ties and cross-context key shadowing.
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
 * check-enh-input-sub-context-priority-overlap
 */
/**
 * @begin check-enh-input-sub-context-priority-overlap
 * @summary Queries UEnhancedInputLocalPlayerSubsystem applied contexts and priorities to flag equal-priority ties and shadowed key bindings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for EnhancedInput subsystem priority audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray PriorityTies;
FJsonArray ShadowedKeys;
int32 LocalPlayerCount = 0;

for (int32 c = 0; c < Controllers.Num(); ++c)
{
	APlayerController PC = Controllers[c];
	if (PC == nullptr || !PC.IsLocalController())
	{
		continue;
	}

	LocalPlayerCount++;
	TArray<UInputMappingContext> AppliedContexts;
	TArray<int32> AppliedPriorities;
	EnhancedInputDebug::GetAppliedMappingContexts(PC, AppliedContexts, AppliedPriorities);

	TMap<int32, FString> PriorityToFirstContext;
	TMap<FName, FString> KeyToOwnerContext;
	TMap<FName, int32> KeyToOwnerPriority;

	for (int32 i = 0; i < AppliedContexts.Num(); ++i)
	{
		UInputMappingContext Ctx = AppliedContexts[i];
		if (Ctx == nullptr)
		{
			continue;
		}

		int32 Prio = AppliedPriorities[i];
		FString CtxName = Ctx.GetName();
		if (PriorityToFirstContext.Contains(Prio))
		{
			FJsonObject Tie;
			Tie.SetStringField("playerController", PC.GetActorNameOrLabel());
			Tie.SetNumberField("priority", Prio);
			Tie.SetStringField("firstContext", PriorityToFirstContext[Prio]);
			Tie.SetStringField("secondContext", CtxName);
			PriorityTies.AddObject(Tie);
		}
		else
		{
			PriorityToFirstContext.Add(Prio, CtxName);
		}

		int32 MapCount = Ctx.GetMappingCount();
		for (int32 m = 0; m < MapCount; ++m)
		{
			FEnhancedActionKeyMapping Mapping = Ctx.GetMapping(m);
			if (Mapping.Action == nullptr || !Mapping.Key.IsValid())
			{
				continue;
			}

			FName KeyName = Mapping.Key.GetKeyName();
			if (KeyToOwnerContext.Contains(KeyName) && KeyToOwnerContext[KeyName] != CtxName)
			{
				FJsonObject Shadow;
				Shadow.SetStringField("playerController", PC.GetActorNameOrLabel());
				Shadow.SetStringField("key", KeyName.ToString());
				Shadow.SetStringField("contextA", KeyToOwnerContext[KeyName]);
				Shadow.SetNumberField("priorityA", KeyToOwnerPriority[KeyName]);
				Shadow.SetStringField("contextB", CtxName);
				Shadow.SetNumberField("priorityB", Prio);
				ShadowedKeys.AddObject(Shadow);
			}
			else if (!KeyToOwnerContext.Contains(KeyName))
			{
				KeyToOwnerContext.Add(KeyName, CtxName);
				KeyToOwnerPriority.Add(KeyName, Prio);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("localPlayerCount", LocalPlayerCount);
Report.SetNumberField("priorityTieCount", PriorityTies.Num());
Report.SetNumberField("shadowedKeyCount", ShadowedKeys.Num());
Report.SetArrayField("priorityTies", PriorityTies);
Report.SetArrayField("shadowedKeys", ShadowedKeys);

UE_LOGFMT(LogAngelscript, Log, "EnhancedInput priority audit: {} local players; {} equal-priority ties, {} cross-context shadowed keys.", LocalPlayerCount, PriorityTies.Num(), ShadowedKeys.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
