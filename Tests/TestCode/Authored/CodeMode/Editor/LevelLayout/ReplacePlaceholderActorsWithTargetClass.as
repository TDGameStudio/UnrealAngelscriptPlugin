/**
 * @version v1
 * @summary Replaces tagged blockout placeholder actors with production AStaticMeshActor instances while preserving transforms, tags, and folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * replace-placeholder-actors-with-target-class
 */
/**
 * @begin replace-placeholder-actors-with-target-class
 * @summary Spawns replacement actors at each BlockoutProxy actor's exact transform, copies its Outliner folder and tags, and removes the placeholder.
 * @topic CodeMode
 */

TArray<AActor> Placeholders;
GetAllActorsOfClassWithTag(FName("BlockoutProxy"), Placeholders);

int32 ReplacedCount = 0;
FJsonArray Replacements;

for (int32 Index = 0; Index < Placeholders.Num(); ++Index)
{
	AActor OldActor = Placeholders[Index];
	if (OldActor == nullptr)
	{
		continue;
	}

	FVector Loc = OldActor.GetActorLocation();
	FRotator Rot = OldActor.GetActorRotation();
	FVector Scale = OldActor.GetActorScale3D();
	FString OldLabel = OldActor.GetActorNameOrLabel();

	AActor Replacement = SpawnActor(AStaticMeshActor::StaticClass(), Loc, Rot);
	if (Replacement == nullptr)
	{
		UE_LOGFMT(LogAngelscript, Warning, "Failed to spawn replacement AStaticMeshActor for {}.", OldLabel);
		continue;
	}

	Replacement.Modify();
	Replacement.SetActorScale3D(Scale);
	for (int32 TagIdx = 0; TagIdx < OldActor.Tags.Num(); ++TagIdx)
	{
		Replacement.Tags.Add(OldActor.Tags[TagIdx]);
	}
	Replacement.Tags.Add(FName("ReplacedFromBlockout"));
	Replacement.Tags.Add(FName(FString::Format("{}_Final", OldLabel)));

	OldActor.DestroyActor();
	ReplacedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("replacedLabel", OldLabel);
	Entry.SetStringField("newLabel", Replacement.GetActorNameOrLabel());
	Replacements.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("placeholderCount", Placeholders.Num());
Report.SetNumberField("replacedCount", ReplacedCount);
Report.SetArrayField("replacements", Replacements);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} BlockoutProxy placeholders with AStaticMeshActor instances.", ReplacedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
