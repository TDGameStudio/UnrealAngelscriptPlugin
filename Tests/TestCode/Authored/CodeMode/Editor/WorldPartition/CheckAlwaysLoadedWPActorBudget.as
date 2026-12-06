/**
 * @version v1
 * @summary Audits Always-Loaded non-spatial World Partition actors to catch heavy static meshes or lights inflating base open-world memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-always-loaded-wp-actor-budget
 */
/**
 * @begin check-always-loaded-wp-actor-budget
 * @summary Tallies FWorldPartitionActorDesc records with bIsSpatiallyLoaded set to false by class and flags disallowed Always-Loaded asset actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for Always-Loaded World Partition actor audit.");
}

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

TMap<FString, int32> AlwaysLoadedByClass;
FJsonArray SuspiciousAlwaysLoaded;
int32 TotalAlwaysLoaded = 0;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	if (Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	TotalAlwaysLoaded += 1;
	FString ClassName = f"{Desc.NativeClass}";
	int32 Count = 0;
	AlwaysLoadedByClass.Find(ClassName, Count);
	AlwaysLoadedByClass.Add(ClassName, Count + 1);

	bool bIsDisallowedHeavyActor = ClassName.Contains("StaticMeshActor")
		|| ClassName.Contains("PointLight")
		|| ClassName.Contains("SpotLight")
		|| ClassName.Contains("SkeletalMeshActor");

	if (bIsDisallowedHeavyActor)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", f"{Desc.ActorLabel}");
		Entry.SetStringField("nativeClass", ClassName);
		Entry.SetStringField("actorPackage", f"{Desc.ActorPackage}");
		SuspiciousAlwaysLoaded.AddObject(Entry);
	}
}

FJsonObject ClassHistogram;
for (auto Key, auto Value : AlwaysLoadedByClass)
{
	ClassHistogram.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalDescriptors", ActorDescs.Num());
Report.SetNumberField("alwaysLoadedCount", TotalAlwaysLoaded);
Report.SetNumberField("suspiciousCount", SuspiciousAlwaysLoaded.Num());
Report.SetObjectField("alwaysLoadedByClass", ClassHistogram);
Report.SetArrayField("suspiciousAlwaysLoaded", SuspiciousAlwaysLoaded);

if (SuspiciousAlwaysLoaded.Num() > 0)
{
	Warning(f"Found {SuspiciousAlwaysLoaded.Num()} heavy static mesh or light actors set to Always Loaded out of {TotalAlwaysLoaded} non-spatial actors.");
}
else
{
	Log(f"Audited {TotalAlwaysLoaded} Always-Loaded World Partition actors with zero disallowed heavy geometry actors.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
