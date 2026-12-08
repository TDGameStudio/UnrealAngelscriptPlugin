/**
 * @version v1
 * @summary Inspects USD stage prim hierarchies for duplicate leaf names under flattened export roots, overly deep paths, and non-compliant prim identifiers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * validate-usd-prim-path-clash-and-invalid-ids
 */
/**
 * @begin validate-usd-prim-path-clash-and-invalid-ids
 * @summary Traverses all prim paths on AUsdStageActor stages to detect leaf-name collisions, depth exceeding 14 levels, and suspicious auto-generated suffixes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for USD prim path inspection.");
}

TArray<AActor> StageActors;
GetAllActorsOfClass(AUsdStageActor::StaticClass(), StageActors);

const int32 MaxPrimHierarchyDepth = 14;
int32 TotalPrimsScanned = 0;
int32 DeepPrimCount = 0;
int32 BadIdentifierCount = 0;
TMap<FString, int32> LeafNameCounts;
FJsonArray DeepPrims;
FJsonArray InvalidIdentifiers;

for (int32 StageIdx = 0; StageIdx < StageActors.Num(); ++StageIdx)
{
	AUsdStageActor StageActor = Cast<AUsdStageActor>(StageActors[StageIdx]);
	if (StageActor == nullptr)
	{
		continue;
	}

	TArray<FString> AllPrims;
	UsdStageAudit::GetPrimPathsUnderPrefix(StageActor, "/", AllPrims);

	for (int32 PrimIdx = 0; PrimIdx < AllPrims.Num(); ++PrimIdx)
	{
		FString Path = AllPrims[PrimIdx];
		if (Path == "/" || Path.IsEmpty())
		{
			continue;
		}

		TotalPrimsScanned += 1;
		TArray<FString> Segments;
		Path.ParseIntoArray(Segments, "/", true);
		int32 Depth = Segments.Num();
		FString LeafName = Depth > 0 ? Segments[Depth - 1] : Path;

		int32 PrevLeafCount = 0;
		if (LeafNameCounts.Find(LeafName, PrevLeafCount))
		{
			LeafNameCounts[LeafName] = PrevLeafCount + 1;
		}
		else
		{
			LeafNameCounts.Add(LeafName, 1);
		}

		if (Depth > MaxPrimHierarchyDepth)
		{
			DeepPrimCount += 1;
			FJsonObject DeepObj;
			DeepObj.SetStringField("stage", StageActor.GetActorNameOrLabel());
			DeepObj.SetStringField("primPath", Path);
			DeepObj.SetNumberField("depth", Depth);
			DeepPrims.AddObject(DeepObj);
		}

		bool bStartsWithUnderscoreDigit = LeafName.StartsWith("_") && LeafName.Len() > 1;
		bool bHasDoubleUnderscore = LeafName.Contains("__");
		bool bTooLong = LeafName.Len() > 64;
		if (bStartsWithUnderscoreDigit || bHasDoubleUnderscore || bTooLong)
		{
			BadIdentifierCount += 1;
			FJsonObject BadObj;
			BadObj.SetStringField("primPath", Path);
			BadObj.SetStringField("leafName", LeafName);
			BadObj.SetNumberField("length", LeafName.Len());
			InvalidIdentifiers.AddObject(BadObj);
		}
	}
}

FJsonArray CollidingLeaves;
for (auto& __Pair : LeafNameCounts)
{
	auto LeafKey = __Pair.Key;
	auto Occurrences = __Pair.Value;
	if (Occurrences > 1)
	{
		FJsonObject Coll;
		Coll.SetStringField("leafName", LeafKey);
		Coll.SetNumberField("occurrences", Occurrences);
		CollidingLeaves.AddObject(Coll);
	}
}

FJsonObject Report;
Report.SetNumberField("totalPrimsScanned", TotalPrimsScanned);
Report.SetNumberField("duplicateLeafNameCount", CollidingLeaves.Num());
Report.SetNumberField("deepPrimCount", DeepPrimCount);
Report.SetNumberField("invalidIdentifierCount", BadIdentifierCount);
Report.SetArrayField("collidingLeaves", CollidingLeaves);
Report.SetArrayField("deepPrims", DeepPrims);
Report.SetArrayField("invalidIdentifiers", InvalidIdentifiers);

if (CollidingLeaves.Num() > 0 || DeepPrimCount > 0 || BadIdentifierCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "USD prim path audit flagged {} leaf collisions, {} deep prims, and {} non-compliant identifiers.", CollidingLeaves.Num(), DeepPrimCount, BadIdentifierCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD prim path audit passed cleanly across {} prims.", TotalPrimsScanned);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
