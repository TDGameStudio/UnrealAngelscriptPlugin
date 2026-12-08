/**
 * @version v1
 * @summary Checks persistent-level actors to catch props and decorative meshes accidentally kept always resident in memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-non-spatially-loaded-wp-outliers
 */
/**
 * @begin check-non-spatially-loaded-wp-outliers
 * @summary Filters persistent-level actors and flags StaticMeshActor or prop outliers while whitelisting lighting, atmosphere, and manager classes.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for non-spatially loaded outlier check.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Outliers;
int32 PersistentCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetOuter() != PersistentLevel)
	{
		continue;
	}

	PersistentCount += 1;
	FString ClassName = Actor.GetClass().GetName().ToString();
	bool bWhitelisted = ClassName.Contains("Light") || ClassName.Contains("Sky") || ClassName.Contains("Fog") || ClassName.Contains("WorldSettings") || ClassName.Contains("Brush");
	if (!bWhitelisted && Cast<AStaticMeshActor>(Actor) != nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("label", Actor.GetActorNameOrLabel());
		Entry.SetStringField("className", ClassName);
		Outliers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("persistentActorCount", PersistentCount);
Report.SetNumberField("outlierCount", Outliers.Num());
Report.SetArrayField("outliers", Outliers);

UE_LOGFMT(LogAngelscript, Log, "Checked {} persistent-level actors: {} prop outliers flagged.", PersistentCount, Outliers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
