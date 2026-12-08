/**
 * @version v1
 * @summary Audits registered GameplayTag hierarchies for excessive nesting depth, inconsistent naming casing, and missing developer comments.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameplayTags
 *
 * check-g-tag-hierarchy-depth-and-naming-hygiene
 */
/**
 * @begin check-g-tag-hierarchy-depth-and-naming-hygiene
 * @summary Inspects all tags in UGameplayTagsManager to flag tags deeper than six segments, lowercase segment prefixes, and undocumented leaf tags.
 * @topic CodeMode
 */
TArray<FName> AllTags;
TArray<FString> DevComments;
GameplayTagsDebug::DumpAllTagsAndComments(AllTags, DevComments);

FJsonArray DeepTags;
FJsonArray NamingViolations;
int32 MissingCommentCount = 0;
int32 MaxAllowedDepth = 6;

for (int32 i = 0; i < AllTags.Num(); ++i)
{
	FString TagStr = AllTags[i].ToString();
	FString Comment = i < DevComments.Num() ? DevComments[i].TrimStartAndEnd() : "";
	if (Comment.IsEmpty())
	{
		MissingCommentCount++;
	}

	TArray<FString> Segments;
	TagStr.ParseIntoArray(Segments, ".");
	if (Segments.Num() > MaxAllowedDepth)
	{
		FJsonObject Deep;
		Deep.SetStringField("tag", TagStr);
		Deep.SetNumberField("depth", Segments.Num());
		DeepTags.AddObject(Deep);
	}

	for (int32 s = 0; s < Segments.Num(); ++s)
	{
		FString Seg = Segments[s];
		if (Seg.IsEmpty())
		{
			continue;
		}

		FString FirstChar = Seg.Left(1);
		if (FirstChar != FirstChar.ToUpper() || Seg.Contains(" ") || Seg.Contains("-"))
		{
			FJsonObject BadName;
			BadName.SetStringField("tag", TagStr);
			BadName.SetStringField("segment", Seg);
			NamingViolations.AddObject(BadName);
			break;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalTags", AllTags.Num());
Report.SetNumberField("maxAllowedDepth", MaxAllowedDepth);
Report.SetNumberField("deepTagCount", DeepTags.Num());
Report.SetNumberField("namingViolationCount", NamingViolations.Num());
Report.SetNumberField("missingCommentCount", MissingCommentCount);
Report.SetArrayField("deepTags", DeepTags);
Report.SetArrayField("namingViolations", NamingViolations);

UE_LOGFMT(LogAngelscript, Log, "GameplayTag hygiene audit: {} tags; {} exceed depth {}, {} naming issues, {} without comments.", AllTags.Num(), DeepTags.Num(), MaxAllowedDepth, NamingViolations.Num(), MissingCommentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
