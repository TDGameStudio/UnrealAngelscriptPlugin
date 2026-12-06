/**
 * @version v1
 * @summary Audits actor distribution across the Persistent Level and all streaming sublevels to catch Persistent Level bloat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-streaming-level-actor-distribution
 */
/**
 * @begin audit-streaming-level-actor-distribution
 * @summary Maps every world actor to its owning ULevel outer and reports streaming level loaded state alongside Persistent Level share.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for streaming level distribution audit.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
FString PersistentName = PersistentLevel != nullptr ? f"{PersistentLevel.GetOuter().GetName()}" : "<Unknown>";

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 LoadedSublevels = 0;
FJsonArray StreamingSummaries;

for (int32 LvlIdx = 0; LvlIdx < StreamingLevels.Num(); ++LvlIdx)
{
	ULevelStreaming Sublevel = StreamingLevels[LvlIdx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	bool bIsLoaded = Sublevel.IsLevelLoaded();
	if (bIsLoaded)
	{
		LoadedSublevels += 1;
	}

	FJsonObject SubInfo;
	SubInfo.SetStringField("packageName", f"{Sublevel.GetWorldAssetPackageFName()}");
	SubInfo.SetBoolField("isLoaded", bIsLoaded);
	SubInfo.SetBoolField("isVisible", Sublevel.IsLevelVisible());
	StreamingSummaries.AddObject(SubInfo);
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 PersistentActorCount = 0;
TMap<FString, int32> ActorsPerLevel;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	UObject OuterLevel = Actor.GetOuter();
	FString LevelKey = OuterLevel != nullptr ? f"{OuterLevel.GetPathName()}" : "<NoOuter>";
	if (OuterLevel == PersistentLevel)
	{
		PersistentActorCount += 1;
	}

	int32 Count = 0;
	ActorsPerLevel.Find(LevelKey, Count);
	ActorsPerLevel.Add(LevelKey, Count + 1);
}

FJsonObject DistributionJson;
for (auto Key, auto Value : ActorsPerLevel)
{
	DistributionJson.SetNumberField(Key, Value);
}

float64 PersistentSharePct = Actors.Num() > 0 ? (float64(PersistentActorCount) * 100.0) / float64(Actors.Num()) : 0.0;

FJsonObject Report;
Report.SetStringField("persistentLevel", PersistentName);
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("persistentActorCount", PersistentActorCount);
Report.SetNumberField("persistentSharePercent", PersistentSharePct);
Report.SetNumberField("streamingSublevelCount", StreamingLevels.Num());
Report.SetNumberField("loadedSublevelCount", LoadedSublevels);
Report.SetObjectField("actorsPerLevel", DistributionJson);
Report.SetArrayField("streamingLevels", StreamingSummaries);

Log(f"Level distribution: {PersistentActorCount}/{Actors.Num()} actors ({PersistentSharePct}%) in persistent level, {LoadedSublevels}/{StreamingLevels.Num()} sublevels loaded.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
