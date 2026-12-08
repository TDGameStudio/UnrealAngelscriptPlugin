/**
 * @version v1
 * @summary Verifies USD prim purpose flags and payload load states on AUsdStageActor instances so guide or proxy geometry does not leak into shipping renders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ActorScene
 *
 * check-usd-payloads-and-purpose-vis-rules
 */
/**
 * @begin check-usd-payloads-and-purpose-vis-rules
 * @summary Audits PurposesToLoad bitmasks and unloaded payload prims on all AUsdStageActor instances in the level.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for USD payload and purpose audit.");
}

TArray<AActor> StageActors;
GetAllActorsOfClass(AUsdStageActor::StaticClass(), StageActors);

int32 StagesChecked = 0;
int32 GuideOrProxyEnabledCount = 0;
int32 UnloadedPayloadTotal = 0;
FJsonArray Violations;

for (int32 StageIdx = 0; StageIdx < StageActors.Num(); ++StageIdx)
{
	AUsdStageActor StageActor = Cast<AUsdStageActor>(StageActors[StageIdx]);
	if (StageActor == nullptr)
	{
		continue;
	}

	StagesChecked += 1;
	bool bLoadsGuide = UsdStageAudit::IsPurposeEnabled(StageActor, "guide");
	bool bLoadsProxy = UsdStageAudit::IsPurposeEnabled(StageActor, "proxy");
	bool bLoadsRender = UsdStageAudit::IsPurposeEnabled(StageActor, "render");

	TArray<FString> UnloadedPayloads;
	UsdStageAudit::GetUnloadedPayloadPrimPaths(StageActor, UnloadedPayloads);
	UnloadedPayloadTotal += UnloadedPayloads.Num();

	bool bBadPurpose = bLoadsGuide || (bLoadsProxy && bLoadsRender);
	if (bBadPurpose)
	{
		GuideOrProxyEnabledCount += 1;
	}

	if (bBadPurpose || UnloadedPayloads.Num() > 0 || !bLoadsRender)
	{
		FJsonArray PayloadJson;
		for (int32 PayIdx = 0; PayIdx < UnloadedPayloads.Num(); ++PayIdx)
		{
			PayloadJson.AddString(UnloadedPayloads[PayIdx]);
		}

		FJsonObject Item;
		Item.SetStringField("actorLabel", StageActor.GetActorNameOrLabel());
		Item.SetBoolField("loadsRender", bLoadsRender);
		Item.SetBoolField("loadsProxy", bLoadsProxy);
		Item.SetBoolField("loadsGuide", bLoadsGuide);
		Item.SetNumberField("unloadedPayloadCount", UnloadedPayloads.Num());
		Item.SetArrayField("unloadedPayloads", PayloadJson);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("stagesChecked", StagesChecked);
Report.SetNumberField("guideOrProxyEnabledCount", GuideOrProxyEnabledCount);
Report.SetNumberField("unloadedPayloadTotal", UnloadedPayloadTotal);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "USD purpose/payload audit flagged {} stages ({} loading guide/proxy, {} unloaded payloads).", Violations.Num(), GuideOrProxyEnabledCount, UnloadedPayloadTotal);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD purpose/payload audit passed cleanly across {} stages.", StagesChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
