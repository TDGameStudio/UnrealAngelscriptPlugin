/**
 * @version v1
 * @summary Audits inheritance chain depth across all AActor subclasses to flag overly deep Blueprint and AngelScript hierarchies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * profile-actor-inheritance-depth
 */
/**
 * @begin profile-actor-inheritance-depth
 * @summary Computes UClass inheritance depth for every AActor subclass and flags chains exceeding the depth threshold.
 * @topic CodeMode
 */
const int32 MaxRecommendedDepth = 6;

TArray<UClass> ActorClasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

FJsonArray DeepChains;
int32 MaxObservedDepth = 0;
FString DeepestClassName;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass CurrentClass = ActorClasses[Index];
	if (CurrentClass == nullptr)
	{
		continue;
	}

	int32 Depth = 0;
	FString ChainText = CurrentClass.GetName().ToString();
	UClass Cursor = CurrentClass.GetSuperClass();
	while (Cursor != nullptr)
	{
		Depth += 1;
		ChainText += " -> " + Cursor.GetName().ToString();
		if (Cursor == AActor::StaticClass())
		{
			break;
		}
		Cursor = Cursor.GetSuperClass();
	}

	if (Depth > MaxObservedDepth)
	{
		MaxObservedDepth = Depth;
		DeepestClassName = CurrentClass.GetName().ToString();
	}

	if (Depth > MaxRecommendedDepth)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", CurrentClass.GetName().ToString());
		Entry.SetStringField("classPath", CurrentClass.GetPathName());
		Entry.SetNumberField("depth", Depth);
		Entry.SetStringField("chain", ChainText);
		DeepChains.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActorClasses", ActorClasses.Num());
Report.SetNumberField("maxRecommendedDepth", MaxRecommendedDepth);
Report.SetNumberField("maxObservedDepth", MaxObservedDepth);
Report.SetStringField("deepestClass", DeepestClassName);
Report.SetNumberField("violationCount", DeepChains.Num());
Report.SetArrayField("deepChains", DeepChains);

if (DeepChains.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} actor classes deeper than {} levels (deepest: {} at depth {}).", DeepChains.Num(), MaxRecommendedDepth, DeepestClassName, MaxObservedDepth);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} actor classes are within depth budget {} (max observed: {}).", ActorClasses.Num(), MaxRecommendedDepth, MaxObservedDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
