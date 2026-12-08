/**
 * @version v1
 * @summary Computes inheritance depth distribution for all registered AActor subclasses using UClass::GetAllSubclassesOf and GetSuperClass traversal.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * enumerate-actor-subclass-tree-depths
 */
/**
 * @begin enumerate-actor-subclass-tree-depths
 * @summary Walks GetSuperClass chains from every AActor subclass back to AActor to build a depth histogram and identify the deepest actor classes.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_ActorClasses;
UClass::GetAllClasses(AllRegistered_ActorClasses);
TArray<UClass> ActorClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ActorClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ActorClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(AActor::StaticClass()))
	{
		ActorClasses.Add(Candidate);
	}
}

TMap<int32, int32> DepthHistogram;
int32 MaxDepth = 0;
FString DeepestClassName = "";
FJsonArray DeepestClasses;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	int32 Depth = 0;
	UClass Cursor = Cls;
	while (Cursor != nullptr && Cursor != AActor::StaticClass() && Depth < 64)
	{
		Cursor = Cursor.GetSuperClass();
		Depth += 1;
	}

	int32 Prev = DepthHistogram.Contains(Depth) ? DepthHistogram[Depth] : 0;
	DepthHistogram.Add(Depth, Prev + 1);

	if (Depth > MaxDepth)
	{
		MaxDepth = Depth;
		DeepestClassName = Cls.GetName().ToString();
	}

	if (Depth >= 6 && DeepestClasses.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("className", Cls.GetName().ToString());
		Item.SetStringField("pathName", Cls.GetPathName());
		Item.SetNumberField("depth", Depth);
		DeepestClasses.AddObject(Item);
	}
}

FJsonArray DepthBuckets;
TArray<int32> DepthHistogram_Keys;
DepthHistogram.GetKeys(DepthHistogram_Keys);
for (int32 DepthHistogram_Idx = 0; DepthHistogram_Idx < DepthHistogram_Keys.Num(); ++DepthHistogram_Idx)
{
	int32 DepthLevel = DepthHistogram_Keys[DepthHistogram_Idx];
	int32 ClassCount = DepthHistogram[DepthLevel];
	FJsonObject Bucket;
	Bucket.SetNumberField("depth", DepthLevel);
	Bucket.SetNumberField("classCount", ClassCount);
	DepthBuckets.AddObject(Bucket);
}

FJsonObject Report;
Report.SetNumberField("actorSubclassCount", ActorClasses.Num());
Report.SetNumberField("maxInheritanceDepth", MaxDepth);
Report.SetStringField("deepestClass", DeepestClassName);
Report.SetArrayField("depthHistogram", DepthBuckets);
Report.SetArrayField("deepClasses", DeepestClasses);

UE_LOGFMT(LogAngelscript, Log, "Audited {} AActor subclasses (max depth={}, deepest={}).", ActorClasses.Num(), MaxDepth, DeepestClassName);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
