/**
 * @version v1
 * @summary Replaces tagged blockout placeholder actors with production AStaticMeshActor instances while preserving transforms, tags, and folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * replace-placeholder-actors-with-target-class
 */
/**
 * @begin replace-placeholder-actors-with-target-class
 * @summary Spawns replacement actors at each BlockoutProxy actor's exact transform, copies its Outliner folder and tags, and removes the placeholder.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> Placeholders;
GetAllActorsOfClassWithTag(n"BlockoutProxy", Placeholders);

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
	FName FolderPath = OldActor.GetFolderPath();
	FString OldLabel = OldActor.GetActorNameOrLabel();

	AActor Replacement = UEditorStatics::SpawnActorDirect(AStaticMeshActor::StaticClass(), Loc, Rot);
	if (Replacement == nullptr)
	{
		Warning(f"Failed to spawn replacement AStaticMeshActor for {OldLabel}.");
		continue;
	}

	Replacement.Modify();
	Replacement.SetActorScale3D(Scale);
	Replacement.SetFolderPath(FolderPath);
	Replacement.Tags.Add(n"ReplacedFromBlockout");
	Replacement.SetActorLabel(f"{OldLabel}_Final");

	ActorSubsystem.DestroyActor(OldActor);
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

Log(f"Replaced {ReplacedCount} BlockoutProxy placeholders with AStaticMeshActor instances.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
