/**
 * @version v1
 * @summary Identifies AngelScript classes that have no Blueprint subclasses and no placed instances in the current editor world.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-orphaned-as-script-modules
 */
/**
 * @begin check-orphaned-as-script-modules
 * @summary Cross-references AngelScript AActor classes against derived Blueprints and current level actors to spot unused script classes.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses = UClass::GetAllSubclassesOf(AActor::StaticClass());

TArray<AActor> WorldActors;
GetAllActorsOfClass(WorldActors);
TSet<FString> SpawnedClassPaths;
for (int32 Index = 0; Index < WorldActors.Num(); ++Index)
{
	AActor Actor = WorldActors[Index];
	if (Actor != nullptr && Actor.GetClass() != nullptr)
	{
		SpawnedClassPaths.Add(Actor.GetClass().GetPathName());
	}
}

FJsonArray UnusedASActors;
int32 TotalASActors = 0;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr || Cls.GetScriptModuleName().IsEmpty())
	{
		continue;
	}

	if (Cls.IsAbstract())
	{
		continue;
	}

	TotalASActors += 1;
	FString ClassPath = Cls.GetPathName();

	TArray<FTopLevelAssetPath> QueryPaths;
	QueryPaths.Add(FTopLevelAssetPath(Cls));
	TSet<FTopLevelAssetPath> Excluded;
	TSet<FTopLevelAssetPath> Derived;
	IAssetRegistry::GetDerivedClassNames(QueryPaths, Excluded, Derived);

	bool bPlacedInWorld = SpawnedClassPaths.Contains(ClassPath);
	if (Derived.Num() == 0 && !bPlacedInWorld)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", Cls.GetName().ToString());
		Entry.SetStringField("moduleName", Cls.GetScriptModuleName());
		Entry.SetStringField("sourceFile", Cls.GetSourceFilePath());
		UnusedASActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("concreteASActorClasses", TotalASActors);
Report.SetNumberField("unreferencedASActorCount", UnusedASActors.Num());
Report.SetArrayField("unreferencedASActors", UnusedASActors);

UE_LOGFMT(LogAngelscript, Log, "Audited {} concrete AngelScript actor classes; {} have no derived Blueprints or world placements.", TotalASActors, UnusedASActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
