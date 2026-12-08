/**
 * @version v1
 * @summary Breaks down all world UActorComponents by EComponentCreationMethod to distinguish Native, SCS, UCS, and Instance-added components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * query-component-creation-methods
 */
/**
 * @begin query-component-creation-methods
 * @summary Tallies Native, SimpleConstructionScript, UserConstructionScript, and Instance components across all actors and highlights instance-overridden actors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 NativeCount = 0;
int32 ScsCount = 0;
int32 UcsCount = 0;
int32 InstanceCount = 0;
FJsonArray InstanceAddedDetails;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		UActorComponent Comp = Comps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		EComponentCreationMethod Method = Comp.GetComponentCreationMethod();
		if (Method == EComponentCreationMethod::Native)
		{
			NativeCount += 1;
		}
		else if (Method == EComponentCreationMethod::SimpleConstructionScript)
		{
			ScsCount += 1;
		}
		else if (Method == EComponentCreationMethod::UserConstructionScript)
		{
			UcsCount += 1;
		}
		else if (Method == EComponentCreationMethod::Instance)
		{
			InstanceCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetStringField("componentClass", FString::Format("{}", Comp.GetClass().GetName()));
			InstanceAddedDetails.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("nativeCount", NativeCount);
Report.SetNumberField("scsCount", ScsCount);
Report.SetNumberField("ucsCount", UcsCount);
Report.SetNumberField("instanceCount", InstanceCount);
Report.SetNumberField("totalComponents", NativeCount + ScsCount + UcsCount + InstanceCount);
Report.SetArrayField("instanceAddedComponents", InstanceAddedDetails);

UE_LOGFMT(LogAngelscript, Log, "Component creation breakdown: Native={}, SCS={}, UCS={}, Instance={}.", NativeCount, ScsCount, UcsCount, InstanceCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
