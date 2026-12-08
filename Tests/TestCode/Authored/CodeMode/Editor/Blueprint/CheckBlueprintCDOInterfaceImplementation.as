/**
 * @version v1
 * @summary Verifies that Actor Blueprint CDOs under the Interactables folder implement the required gameplay UInterface contract.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-blueprint-cdo-interface-implementation
 */
/**
 * @begin check-blueprint-cdo-interface-implementation
 * @summary Checks Actor Blueprint CDOs in /Game/Gameplay/Interactables for compliance with UGameplayTagAssetInterface contracts.
 * @topic CodeMode
 */
UClass TargetInterface = UGameplayTagAssetInterface::StaticClass();

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray CompliantClasses;
FJsonArray NonCompliantClasses;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr)
	{
		continue;
	}

	FString ClassPath = CDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Gameplay/Interactables/"))
	{
		continue;
	}

	if (CDO.ImplementsInterface(TargetInterface))
	{
		CompliantClasses.AddString(ClassPath);
	}
	else
	{
		NonCompliantClasses.AddString(ClassPath);
	}
}

FJsonObject Report;
Report.SetStringField("requiredInterface", TargetInterface.GetPathName());
Report.SetNumberField("compliantCount", CompliantClasses.Num());
Report.SetNumberField("nonCompliantCount", NonCompliantClasses.Num());
Report.SetArrayField("nonCompliantClasses", NonCompliantClasses);

if (NonCompliantClasses.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "{} interactable Blueprint CDOs do not implement {}.", NonCompliantClasses.Num(), TargetInterface.GetName());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} interactable Blueprint CDOs implement {}.", CompliantClasses.Num(), TargetInterface.GetName());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
