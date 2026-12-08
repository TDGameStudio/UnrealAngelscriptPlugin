/**
 * @version v1
 * @summary Audits Actor Blueprint class inheritance chains to flag deep hierarchies that risk CDO default propagation drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * profile-bpcdo-subclass-hierarchy-depth
 */
/**
 * @begin profile-bpcdo-subclass-hierarchy-depth
 * @summary Walks GetSuperClass chains for all loaded AActor subclasses and flags Blueprint classes deeper than five inheritance levels.
 * @topic CodeMode
 */
const int32 MaxRecommendedDepth = 5;

TArray<UClass> Subclasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

FJsonArray DeepClasses;
int32 MaxObservedDepth = 0;

for (int32 Index = 0; Index < Subclasses.Num(); ++Index)
{
	UClass CurrentClass = Subclasses[Index];
	if (CurrentClass == nullptr)
	{
		continue;
	}

	FString ClassPath = CurrentClass.GetPathName();
	if (!ClassPath.StartsWith("/Game/"))
	{
		continue;
	}

	int32 Depth = 0;
	UClass Cursor = CurrentClass;
	while (Cursor != nullptr && Cursor != AActor::StaticClass())
	{
		Depth += 1;
		Cursor = Cursor.GetSuperClass();
	}

	if (Depth > MaxObservedDepth)
	{
		MaxObservedDepth = Depth;
	}

	if (Depth > MaxRecommendedDepth)
	{
		FJsonObject Item;
		Item.SetStringField("classPath", ClassPath);
		Item.SetNumberField("depthFromAActor", Depth);
		if (CurrentClass.GetSuperClass() != nullptr)
		{
			Item.SetStringField("directParent", CurrentClass.GetSuperClass().GetPathName());
		}
		DeepClasses.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSubclasses", Subclasses.Num());
Report.SetNumberField("maxRecommendedDepth", MaxRecommendedDepth);
Report.SetNumberField("maxObservedDepth", MaxObservedDepth);
Report.SetNumberField("deepClassCount", DeepClasses.Num());
Report.SetArrayField("deepClasses", DeepClasses);

UE_LOGFMT(LogAngelscript, Log, "Evaluated {} AActor subclasses; max depth is {}, with {} exceeding depth {}.", Subclasses.Num(), MaxObservedDepth, DeepClasses.Num(), MaxRecommendedDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
