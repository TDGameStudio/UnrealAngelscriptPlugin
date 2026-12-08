/**
 * @version v1
 * @summary Audits episodic chapter folders under /Game/Chapters/ to detect illegal direct dependencies from earlier chapters into later chapter content.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-cross-chapter-soft-reference-boundaries
 */
/**
 * @begin check-cross-chapter-soft-reference-boundaries
 * @summary Compares chapter numbers parsed from /Game/Chapters/ChapterXX/ paths and flags forward references from lower chapters into higher chapters.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> ChapterAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Chapters"), ChapterAssets, true);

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

	FString SourceStr = FString::Format("{}", SourcePkg);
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
	FString SrcNumStr = SrcRem.Left(SrcSlash);
	int32 SourceChapter = 0;
	for (int32 CIdx = 0; CIdx < SrcNumStr.Len(); ++CIdx)
	{
		FString Ch = SrcNumStr.Mid(CIdx, 1);
		int32 Digit = -1;
		if (Ch == "0") Digit = 0;
		else if (Ch == "1") Digit = 1;
		else if (Ch == "2") Digit = 2;
		else if (Ch == "3") Digit = 3;
		else if (Ch == "4") Digit = 4;
		else if (Ch == "5") Digit = 5;
		else if (Ch == "6") Digit = 6;
		else if (Ch == "7") Digit = 7;
		else if (Ch == "8") Digit = 8;
		else if (Ch == "9") Digit = 9;
		if (Digit < 0) { break; }
		SourceChapter = SourceChapter * 10 + Digit;
	}

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(SourcePkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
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
		FString DepNumStr = DepRem.Left(DepSlash);
		int32 TargetChapter = 0;
		for (int32 CIdx = 0; CIdx < DepNumStr.Len(); ++CIdx)
		{
			FString Ch = DepNumStr.Mid(CIdx, 1);
			int32 Digit = -1;
			if (Ch == "0") Digit = 0;
			else if (Ch == "1") Digit = 1;
			else if (Ch == "2") Digit = 2;
			else if (Ch == "3") Digit = 3;
			else if (Ch == "4") Digit = 4;
			else if (Ch == "5") Digit = 5;
			else if (Ch == "6") Digit = 6;
			else if (Ch == "7") Digit = 7;
			else if (Ch == "8") Digit = 8;
			else if (Ch == "9") Digit = 9;
			if (Digit < 0) { break; }
			TargetChapter = TargetChapter * 10 + Digit;
		}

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
	UE_LOGFMT(LogAngelscript, Warning, "Chapter boundary audit found {} forward references from earlier chapters into later chapters.", ForwardChapterViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} chapter packages respect episodic forward-reference isolation.", CheckedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
