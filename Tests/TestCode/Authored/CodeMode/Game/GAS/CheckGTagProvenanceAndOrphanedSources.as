/**
 * @version v1
 * @summary Audits UGameplayTagsManager tag provenance to categorize INI, DataTable, and Native C++ sources and flag undocumented root namespaces.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameplayTags
 *
 * check-g-tag-provenance-and-orphaned-sources
 */
/**
 * @begin check-g-tag-provenance-and-orphaned-sources
 * @summary Queries UGameplayTagsManager::Get() tag source metadata to tally tags by source type and flag tags with missing or orphaned source files.
 * @topic CodeMode
 */
TArray<FName> AllTagNames;
TArray<FString> SourceNames;
TArray<FString> SourceTypes;
GameplayTagsDebug::DumpAllTagProvenance(AllTagNames, SourceNames, SourceTypes);

TMap<FString, int32> SourceTypeHistogram;
TMap<FString, int32> RootNamespaceHistogram;
FJsonArray OrphanedSourceTags;

for (int32 i = 0; i < AllTagNames.Num(); ++i)
{
	FString TagStr = AllTagNames[i].ToString();
	FString SrcName = i < SourceNames.Num() ? SourceNames[i] : "";
	FString SrcType = i < SourceTypes.Num() ? SourceTypes[i] : "Unknown";

	if (SourceTypeHistogram.Contains(SrcType))
	{
		SourceTypeHistogram[SrcType] = SourceTypeHistogram[SrcType] + 1;
	}
	else
	{
		SourceTypeHistogram.Add(SrcType, 1);
	}

	int32 DotIndex = TagStr.Find(".");
	FString RootNs = DotIndex > 0 ? TagStr.Left(DotIndex) : TagStr;
	if (RootNamespaceHistogram.Contains(RootNs))
	{
		RootNamespaceHistogram[RootNs] = RootNamespaceHistogram[RootNs] + 1;
	}
	else
	{
		RootNamespaceHistogram.Add(RootNs, 1);
	}

	if (SrcName.IsEmpty() || SrcType == "Invalid" || SrcType == "Unknown")
	{
		FJsonObject Orphan;
		Orphan.SetStringField("tag", TagStr);
		Orphan.SetStringField("sourceName", SrcName);
		Orphan.SetStringField("sourceType", SrcType);
		OrphanedSourceTags.AddObject(Orphan);
	}
}

FJsonObject SourceHistogramJson;
for (auto& __Pair : SourceTypeHistogram)
{
	auto Key = __Pair.Key;
	auto Val = __Pair.Value;
	SourceHistogramJson.SetNumberField(Key, Val);
}

FJsonObject RootHistogramJson;
for (auto& __Pair : RootNamespaceHistogram)
{
	auto Key = __Pair.Key;
	auto Val = __Pair.Value;
	RootHistogramJson.SetNumberField(Key, Val);
}

FJsonObject Report;
Report.SetNumberField("totalRegisteredTags", AllTagNames.Num());
Report.SetNumberField("uniqueRootNamespaces", RootNamespaceHistogram.Num());
Report.SetNumberField("orphanedSourceCount", OrphanedSourceTags.Num());
Report.SetObjectField("sourceTypeHistogram", SourceHistogramJson);
Report.SetObjectField("rootNamespaceHistogram", RootHistogramJson);
Report.SetArrayField("orphanedSourceTags", OrphanedSourceTags);

UE_LOGFMT(LogAngelscript, Log, "GameplayTag provenance audit: {} tags across {} root namespaces; {} orphaned source entries.", AllTagNames.Num(), RootNamespaceHistogram.Num(), OrphanedSourceTags.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
