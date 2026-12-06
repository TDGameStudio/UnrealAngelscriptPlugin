/**
 * @version v1
 * @summary Audits World Outliner folder organization to detect ungrouped root-level actors, overly deep folder paths, and single-actor folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-editor-outliner-folder-hygiene
 */
/**
 * @begin audit-editor-outliner-folder-hygiene
 * @summary Inspects AActor folder paths across the editor world to compute folder depth violations, root-level actor counts, and folder histograms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Outliner folder audit.");
}

const int32 MaxFolderDepth = 4;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 UngroupedCount = 0;
int32 DeepPathCount = 0;
TMap<FString, int32> FolderActorCounts;
FJsonArray DeepPathSamples;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Cast<AWorldSettings>(Actor) != nullptr || Cast<ABrush>(Actor) != nullptr)
	{
		continue;
	}

	FName FolderName = Actor.GetFolderPath();
	if (FolderName.IsNone())
	{
		UngroupedCount += 1;
		continue;
	}

	FString FolderPath = f"{FolderName}";
	int32 CountInFolder = 0;
	FolderActorCounts.Find(FolderPath, CountInFolder);
	FolderActorCounts.Add(FolderPath, CountInFolder + 1);

	TArray<FString> Segments;
	FolderPath.ParseIntoArray(Segments, "/", true);
	if (Segments.Num() > MaxFolderDepth)
	{
		DeepPathCount += 1;
		if (DeepPathSamples.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("folderPath", FolderPath);
			Item.SetNumberField("depth", Segments.Num());
			DeepPathSamples.AddObject(Item);
		}
	}
}

int32 SingleActorFolders = 0;
FJsonObject FolderHistogram;
for (auto Key, auto Value : FolderActorCounts)
{
	if (Value == 1)
	{
		SingleActorFolders += 1;
	}
	FolderHistogram.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("ungroupedRootActors", UngroupedCount);
Report.SetNumberField("uniqueFolderCount", FolderActorCounts.Num());
Report.SetNumberField("singleActorFolders", SingleActorFolders);
Report.SetNumberField("deepFolderPathActors", DeepPathCount);
Report.SetObjectField("folderHistogram", FolderHistogram);
Report.SetArrayField("deepPathSamples", DeepPathSamples);

Log(f"Outliner audit: {UngroupedCount} ungrouped actors, {SingleActorFolders} single-actor folders, {DeepPathCount} over-nested paths.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
