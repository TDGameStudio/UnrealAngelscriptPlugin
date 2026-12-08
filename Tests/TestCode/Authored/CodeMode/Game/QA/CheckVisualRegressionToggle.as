/**
 * @version v1
 * @summary Capture paired before and after FScreenshotRequest frames around a runtime visibility toggle on a VisualToggleSubject actor for offline pixel diffing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VisualRegression
 *
 * check-visual-regression-toggle
 */
/**
 * @begin check-visual-regression-toggle
 * @summary Requests paired screenshots before and after toggling visibility on VisualToggleSubject actors and writes paired screenshot metadata to JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for before/after visual regression toggle capture.");
}

TArray<AActor> Subjects;
GetAllActorsOfClassWithTag(FName("VisualToggleSubject"), Subjects);

FString OutDir = FPaths::ProjectSavedDir() + "QAReports/VisualTogglePairs/";
FJsonArray Pairs;

for (int32 Idx = 0; Idx < Subjects.Num(); ++Idx)
{
	AActor Subject = Subjects[Idx];
	if (Subject == nullptr)
	{
		continue;
	}

	bool bOrigHidden = Subject.IsHidden();
	FString BaseName = OutDir + World.GetName() + "_" + Subject.GetActorNameOrLabel();
	FString BeforePath = BaseName + "_Before.png";
	FString AfterPath = BaseName + "_After.png";

	FScreenshotRequest::RequestScreenshot(BeforePath, false, false);
	Subject.SetActorHiddenInGame(!bOrigHidden);
	FScreenshotRequest::RequestScreenshot(AfterPath, false, false);
	Subject.SetActorHiddenInGame(bOrigHidden);

	FJsonObject PairObj;
	PairObj.SetStringField("subject", Subject.GetActorNameOrLabel());
	PairObj.SetBoolField("initialHidden", bOrigHidden);
	PairObj.SetStringField("beforeScreenshot", BeforePath);
	PairObj.SetStringField("afterScreenshot", AfterPath);
	Pairs.AddObject(PairObj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("pairCount", Pairs.Num());
Report.SetArrayField("pairs", Pairs);

FString ManifestPath = OutDir + "VisualTogglePairsManifest.json";
FFileHelper::SaveStringToFile(Report.SaveToString(false), ManifestPath);
Report.SetStringField("manifestPath", ManifestPath);

UE_LOGFMT(LogAngelscript, Log, "Captured {} before/after visual regression toggle pairs (manifest={}).", Pairs.Num(), ManifestPath);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
