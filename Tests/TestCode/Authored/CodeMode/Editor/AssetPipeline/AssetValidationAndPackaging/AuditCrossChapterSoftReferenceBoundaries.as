/**
 * @version v1
 * @summary Audits episodic chapter folders under /Game/Chapters/ to detect illegal direct dependencies from earlier chapters into later chapter content.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-cross-chapter-soft-reference-boundaries
 */
/**
 * @begin audit-cross-chapter-soft-reference-boundaries
 * @summary Compares chapter numbers parsed from /Game/Chapters/ChapterXX/ paths and flags forward references from lower chapters into higher chapters.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> ChapterAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Chapters", ChapterAssets, true);

TSet<FName> CheckedPackages;
FJsonArray ForwardChapterViolations;

for (int32 Index = 0; Index < ChapterAssets.Num(); ++Index)
{
	FName SourcePkg = ChapterAssets[Index].PackageName;
	if (CheckedPackages.Contains(SourcePkg))
	{
		continue;
	}
	CheckedPackages.Add(SourcePkg);

	FString SourceStr = f"{SourcePkg}";
	if (!SourceStr.StartsWith("/Game/Chapters/Chapter"))
	{
		continue;
	}

	FString SrcRem = SourceStr.RightChop(22);
	int32 SrcSlash = SrcRem.Find("/");
	if (SrcSlash <= 0)
	{
		continue;
	}
	int32 SourceChapter = String::Conv_StringToInt(SrcRem.Left(SrcSlash));

	TArray<FName> DirectDeps;
	AssetRegistry::GetDependencies(SourcePkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = f"{DirectDeps[DepIdx]}";
		if (!DepStr.StartsWith("/Game/Chapters/Chapter"))
		{
			continue;
		}

		FString DepRem = DepStr.RightChop(22);
		int32 DepSlash = DepRem.Find("/");
		if (DepSlash <= 0)
		{
			continue;
		}
		int32 TargetChapter = String::Conv_StringToInt(DepRem.Left(DepSlash));

		if (SourceChapter > 0 && TargetChapter > SourceChapter)
		{
			FJsonObject Violation;
			Violation.SetStringField("sourcePackage", SourceStr);
			Violation.SetNumberField("sourceChapter", SourceChapter);
			Violation.SetStringField("targetPackage", DepStr);
			Violation.SetNumberField("targetChapter", TargetChapter);
			ForwardChapterViolations.AddObject(Violation);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("chapterPackagesAudited", CheckedPackages.Num());
Report.SetNumberField("forwardBoundaryViolationCount", ForwardChapterViolations.Num());
Report.SetArrayField("violations", ForwardChapterViolations);

if (ForwardChapterViolations.Num() > 0)
{
	Warning(f"Chapter boundary audit found {ForwardChapterViolations.Num()} forward references from earlier chapters into later chapters.");
}
else
{
	Log(f"Verified {CheckedPackages.Num()} chapter packages respect episodic forward-reference isolation.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
