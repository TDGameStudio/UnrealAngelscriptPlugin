/**
 * @version v1
 * @summary Diffs Actor Blueprint CDO properties against their parent class CDO using Reflection::DiffAgainstArchetype.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * diff-blueprint-cdo-against-parent-class
 */
/**
 * @begin diff-blueprint-cdo-against-parent-class
 * @summary Computes FProperty diffs between each Blueprint CDO under /Game/Gameplay and its direct parent class CDO.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray DiffSummaries;
int32 TotalOverrides = 0;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr)
	{
		continue;
	}

	FString ClassPath = CDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Gameplay/"))
	{
		continue;
	}

	UClass SuperClass = CDO.GetClass().GetSuperClass();
	if (SuperClass == nullptr)
	{
		continue;
	}

	UObject ParentCDO = SuperClass.GetDefaultObject();
	if (ParentCDO == nullptr)
	{
		continue;
	}

	TArray<FString> DiffEntries;
	Reflection::DiffAgainstArchetype(CDO, ParentCDO, DiffEntries);
	if (DiffEntries.Num() == 0)
	{
		continue;
	}

	TotalOverrides += DiffEntries.Num();
	FJsonArray PropList;
	for (int32 PropIndex = 0; PropIndex < DiffEntries.Num(); ++PropIndex)
	{
		PropList.AddString(DiffEntries[PropIndex]);
	}

	FJsonObject Entry;
	Entry.SetStringField("classPath", ClassPath);
	Entry.SetStringField("parentClass", SuperClass.GetPathName());
	Entry.SetNumberField("overrideCount", DiffEntries.Num());
	Entry.SetArrayField("overriddenProperties", PropList);
	DiffSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("blueprintWithOverrides", DiffSummaries.Num());
Report.SetNumberField("totalOverriddenProperties", TotalOverrides);
Report.SetArrayField("diffs", DiffSummaries);

UE_LOGFMT(LogAngelscript, Log, "Diffed Blueprint CDOs under /Game/Gameplay: {} Blueprints contain {} FProperty overrides.", DiffSummaries.Num(), TotalOverrides);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
