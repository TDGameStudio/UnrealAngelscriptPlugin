/**
 * @version v1
 * @summary Computes inheritance depth distribution for all registered AActor subclasses using UClass::GetAllSubclassesOf and GetSuperClass traversal.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * enumerate-actor-subclass-tree-depths
 */
/**
 * @begin enumerate-actor-subclass-tree-depths
 * @summary Walks GetSuperClass chains from every AActor subclass back to AActor to build a depth histogram and identify the deepest actor classes.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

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
		DeepestClassName = Cls.GetName();
	}

	if (Depth >= 6 && DeepestClasses.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("className", Cls.GetName());
		Item.SetStringField("pathName", Cls.GetPathName());
		Item.SetNumberField("depth", Depth);
		DeepestClasses.AddObject(Item);
	}
}

FJsonArray DepthBuckets;
for (auto DepthLevel, auto ClassCount : DepthHistogram)
{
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

Log(f"Audited {ActorClasses.Num()} AActor subclasses (max depth={MaxDepth}, deepest={DeepestClassName}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
