/**
 * @version v1
 * @summary Runs a composite incremental pre-submit audit over the active changelist and writes a Markdown plus JSON PR review report.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * generate-changelist-pre-submit-review-report
 */
/**
 * @begin generate-changelist-pre-submit-review-report
 * @summary Aggregates active changelist counts by asset class, dirty status, broken refs, and redirectors, then exports a team review summary.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

FAssetRegistryDependencyOptions HardOpts;
HardOpts.bIncludeHardPackageReferences = true;
HardOpts.bIncludeSoftPackageReferences = false;
HardOpts.bIncludeSearchableNames = false;
HardOpts.bIncludeSoftManagementReferences = false;
HardOpts.bIncludeHardManagementReferences = false;

TMap<FString, int32> CountByClass;
int32 RedirectorCount = 0;
int32 MissingRefCount = 0;
int32 DevLeakCount = 0;
int32 DirtyOverlapCount = 0;

TArray<UPackage> DirtyPkgs;
FEditorFileUtils::GetDirtyContentPackages(DirtyPkgs);
TSet<FString> DirtySet;
for (int32 DirtyIdx = 0; DirtyIdx < DirtyPkgs.Num(); ++DirtyIdx)
{
	if (DirtyPkgs[DirtyIdx] != nullptr)
	{
		DirtySet.Add(DirtyPkgs[DirtyIdx].GetName());
	}
}

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString LongPkg;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], LongPkg))
	{
		continue;
	}

	if (DirtySet.Contains(LongPkg))
	{
		DirtyOverlapCount += 1;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(LongPkg), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		if (Assets[AssetIdx].IsRedirector())
		{
			RedirectorCount += 1;
		}
		FString Cls = FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName);
		int32 Prev = 0;
		CountByClass.Find(Cls, Prev);
		CountByClass.Add(Cls, Prev + 1);
	}

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(FName(LongPkg), HardOpts, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (DepStr.StartsWith("/Script/"))
		{
			continue;
		}
		if (!FPackageName::DoesPackageExist(DepStr))
		{
			MissingRefCount += 1;
		}
		if (!LongPkg.StartsWith("/Game/Developers/") && DepStr.StartsWith("/Game/Developers/"))
		{
			DevLeakCount += 1;
		}
	}
}

bool bReadyToSubmit = (RedirectorCount == 0) && (MissingRefCount == 0) && (DevLeakCount == 0) && (DirtyOverlapCount == 0);
FString Verdict = bReadyToSubmit ? "PASS" : "BLOCKED";

FString Markdown = FString::Format("# Changelist Pre-Submit Review Report ({})\n\n", Verdict);
Markdown += FString::Format("- Changelist files: {}\n", ChangelistFiles.Num());
Markdown += FString::Format("- Unsaved dirty overlaps: {}\n", DirtyOverlapCount);
Markdown += FString::Format("- Redirectors in CL: {}\n", RedirectorCount);
Markdown += FString::Format("- Broken hard references: {}\n", MissingRefCount);
Markdown += FString::Format("- Developer folder leaks: {}\n\n## Asset Class Breakdown\n", DevLeakCount);

FJsonObject ClassHistogram;
for (auto& __Pair : CountByClass)
{
	auto ClassName = __Pair.Key;
	auto Count = __Pair.Value;
	ClassHistogram.SetNumberField(ClassName, Count);
	Markdown += FString::Format("- {}: {}\n", ClassName, Count);
}

FString OutputDir = FString::Format("{}PreFlight/", FPaths::ProjectSavedDir());
FString MarkdownPath = FString::Format("{}ChangelistReviewReport.md", OutputDir);
FFileHelper::SaveStringToFile(Markdown, MarkdownPath);

FJsonObject Report;
Report.SetStringField("verdict", Verdict);
Report.SetBoolField("readyToSubmit", bReadyToSubmit);
Report.SetNumberField("changelistFileCount", ChangelistFiles.Num());
Report.SetNumberField("dirtyOverlapCount", DirtyOverlapCount);
Report.SetNumberField("redirectorCount", RedirectorCount);
Report.SetNumberField("missingRefCount", MissingRefCount);
Report.SetNumberField("devLeakCount", DevLeakCount);
Report.SetStringField("markdownReportPath", MarkdownPath);
Report.SetObjectField("classBreakdown", ClassHistogram);

if (!bReadyToSubmit)
{
	UE_LOGFMT(LogAngelscript, Warning, "Pre-submit report verdict is BLOCKED; details written to {}.", MarkdownPath);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Pre-submit report verdict is PASS; summary written to {}.", MarkdownPath);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
