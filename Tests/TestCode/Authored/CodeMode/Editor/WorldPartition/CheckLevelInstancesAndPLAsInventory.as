/**
 * @version v1
 * @summary Inventories all LevelInstance and PackedLevelActor placements in the world, checking non-uniform scale and instancing distribution.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-level-instances-and-pl-as-inventory
 */
/**
 * @begin check-level-instances-and-pl-as-inventory
 * @summary Scans loaded actors for LevelInstance and PackedLevelActor classes, tallies counts per class, and flags non-uniformly scaled instances that can break packed ISM transforms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for LevelInstance inventory.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 LevelInstanceCount = 0;
int32 PackedLevelActorCount = 0;
FJsonArray NonUniformScaledInstances;
FJsonArray Inventory;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetClass() == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
	bool bIsPacked = ClassName.Contains("PackedLevelActor");
	bool bIsLevelInstance = ClassName.Contains("LevelInstance");
	if (!bIsPacked && !bIsLevelInstance)
	{
		continue;
	}

	if (bIsPacked)
	{
		PackedLevelActorCount += 1;
	}
	else
	{
		LevelInstanceCount += 1;
	}

	FVector Scale = Actor.GetActorScale3D();
	bool bNonUniform = FMath::Abs(Scale.X - Scale.Y) > 0.01 || FMath::Abs(Scale.Y - Scale.Z) > 0.01;

	FJsonObject Entry;
	Entry.SetStringField("label", Actor.GetActorNameOrLabel());
	Entry.SetStringField("className", ClassName);
	Entry.SetBoolField("isPackedLevelActor", bIsPacked);
	Entry.SetBoolField("nonUniformScale", bNonUniform);
	Inventory.AddObject(Entry);

	if (bNonUniform)
	{
		NonUniformScaledInstances.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("levelInstanceCount", LevelInstanceCount);
Report.SetNumberField("packedLevelActorCount", PackedLevelActorCount);
Report.SetNumberField("nonUniformScaleCount", NonUniformScaledInstances.Num());
Report.SetArrayField("nonUniformScaledInstances", NonUniformScaledInstances);
Report.SetArrayField("inventory", Inventory);

UE_LOGFMT(LogAngelscript, Log, "Found {} LevelInstances and {} PackedLevelActors ({} with non-uniform scale).", LevelInstanceCount, PackedLevelActorCount, NonUniformScaledInstances.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
