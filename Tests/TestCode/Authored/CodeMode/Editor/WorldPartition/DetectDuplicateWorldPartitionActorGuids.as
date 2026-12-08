/**
 * @version v1
 * @summary Detects duplicate or invalid zeroed FGuid collisions across World Partition OFPA actor descriptors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-duplicate-world-partition-actor-guids
 */
/**
 * @begin detect-duplicate-world-partition-actor-guids
 * @summary Scans all FWorldPartitionActorDesc records to flag zeroed GUIDs and duplicate GUID collisions caused by manual file copies or bad merges.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition actor GUID collision audit.");
}

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

TMap<FString, FString> FirstSeenPackageByGuid;
TMap<FString, int32> DuplicateCountByGuid;
FJsonArray InvalidOrCollidingDescs;
int32 ZeroGuidCount = 0;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	FString PkgStr = FString::Format("{}", Desc.ActorPackage);

	if (!Desc.Guid.IsValid())
	{
		ZeroGuidCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("issue", "InvalidZeroGuid");
		Entry.SetStringField("actorLabel", FString::Format("{}", Desc.ActorLabel));
		Entry.SetStringField("actorPackage", PkgStr);
		InvalidOrCollidingDescs.AddObject(Entry);
		continue;
	}

	FString GuidStr = Desc.Guid.ToString();
	FString ExistingPkg;
	if (FirstSeenPackageByGuid.Find(GuidStr, ExistingPkg))
	{
		int32 DupCount = 1;
		DuplicateCountByGuid.Find(GuidStr, DupCount);
		DuplicateCountByGuid.Add(GuidStr, DupCount + 1);

		FJsonObject Entry;
		Entry.SetStringField("issue", "DuplicateGuidCollision");
		Entry.SetStringField("guid", GuidStr);
		Entry.SetStringField("actorLabel", FString::Format("{}", Desc.ActorLabel));
		Entry.SetStringField("actorPackage", PkgStr);
		Entry.SetStringField("collidesWithPackage", ExistingPkg);
		InvalidOrCollidingDescs.AddObject(Entry);
	}
	else
	{
		FirstSeenPackageByGuid.Add(GuidStr, PkgStr);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalDescriptors", ActorDescs.Num());
Report.SetNumberField("uniqueValidGuids", FirstSeenPackageByGuid.Num());
Report.SetNumberField("zeroGuidCount", ZeroGuidCount);
Report.SetNumberField("collisionGuidCount", DuplicateCountByGuid.Num());
Report.SetNumberField("totalIssueCount", InvalidOrCollidingDescs.Num());
Report.SetArrayField("issues", InvalidOrCollidingDescs);

if (InvalidOrCollidingDescs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} duplicate actor GUID collisions and {} invalid zero GUIDs.", DuplicateCountByGuid.Num(), ZeroGuidCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} World Partition actor descriptors have unique valid GUIDs.", ActorDescs.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
