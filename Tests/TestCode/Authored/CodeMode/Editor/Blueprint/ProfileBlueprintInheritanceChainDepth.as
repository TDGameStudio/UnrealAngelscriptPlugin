/**
 * @version v1
 * @summary Audits Actor subclass inheritance chains to flag overly deep Blueprint class hierarchies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClassReflection
 *
 * profile-blueprint-inheritance-chain-depth
 */
/**
 * @begin profile-blueprint-inheritance-chain-depth
 * @summary Walks super-class chains for loaded AActor subclasses via UClass::GetAllSubclassesOf and flags Blueprint hierarchies deeper than five levels.
 * @topic CodeMode
 */
TArray<UClass> ActorSubclasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

const int32 MaxRecommendedDepth = 5;
FJsonArray DeepClasses;
int32 AuditedBlueprintClasses = 0;
int32 DeepestObserved = 0;

for (int32 Index = 0; Index < ActorSubclasses.Num(); ++Index)
{
	UClass Cls = ActorSubclasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Cls.GetName());
	if (!ClassName.EndsWith("_C") || ClassName.StartsWith("SKEL_") || ClassName.StartsWith("REINST_"))
	{
		continue;
	}

	AuditedBlueprintClasses += 1;
	int32 Depth = 0;
	UClass Cursor = Cls;
	FJsonArray Chain;

	while (Cursor != nullptr && Cursor != AActor::StaticClass())
	{
		Chain.AddString(FString::Format("{}", Cursor.GetName()));
		Cursor = Cursor.GetSuperClass();
		Depth += 1;
		if (Depth > 32)
		{
			break;
		}
	}

	if (Depth > DeepestObserved)
	{
		DeepestObserved = Depth;
	}

	if (Depth > MaxRecommendedDepth)
	{
		FJsonObject Entry;
		Entry.SetStringField("classPath", Cls.GetPathName());
		Entry.SetNumberField("depthFromAActor", Depth);
		Entry.SetArrayField("inheritanceChain", Chain);
		DeepClasses.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprintClasses", AuditedBlueprintClasses);
Report.SetNumberField("maxRecommendedDepth", MaxRecommendedDepth);
Report.SetNumberField("deepestObservedDepth", DeepestObserved);
Report.SetNumberField("deepHierarchyCount", DeepClasses.Num());
Report.SetArrayField("deepClasses", DeepClasses);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprint Actor classes: {} exceed depth {} (deepest: {}).", AuditedBlueprintClasses, DeepClasses.Num(), MaxRecommendedDepth, DeepestObserved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
