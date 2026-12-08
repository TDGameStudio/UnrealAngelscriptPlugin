/**
 * @version v1
 * @summary Classifies rendering console variables by ECVF_RenderThreadSafe to highlight variables unsafe for direct render-thread polling.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-render-thread-safe-c-vars-in-render-domain
 */
/**
 * @begin check-render-thread-safe-c-vars-in-render-domain
 * @summary Inspects r.* console variables for the ECVF_RenderThreadSafe flag and reports safe versus game-thread-only rendering CVars.
 * @topic CodeMode
 */
TArray<FConsoleVariableInfo> RenderCVars;
Console::ListCVars("r.", RenderCVars);

int32 RenderThreadSafeCount = 0;
int32 NonRenderThreadSafeCount = 0;
FJsonArray ModifiedNonRTSafe;

for (int32 Idx = 0; Idx < RenderCVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = RenderCVars[Idx];
	bool bRTSafe = (Info.Flags & EConsoleVariableFlags::ECVF_RenderThreadSafe) != 0;

	if (bRTSafe)
	{
		RenderThreadSafeCount += 1;
	}
	else
	{
		NonRenderThreadSafeCount += 1;
		if (Info.PriorityName != "SetByConstructor" && ModifiedNonRTSafe.Num() < 35)
		{
			FJsonObject Item;
			Item.SetStringField("name", Info.Name);
			Item.SetStringField("value", Info.StringValue);
			Item.SetStringField("setBy", Info.PriorityName);
			Item.SetBoolField("renderThreadSafe", false);
			ModifiedNonRTSafe.AddObject(Item);
		}
	}
}

float32 SafeRatio = RenderCVars.Num() > 0 ? float32(RenderThreadSafeCount) / float32(RenderCVars.Num()) : 0.0f;

FJsonObject Report;
Report.SetNumberField("totalRenderCVars", RenderCVars.Num());
Report.SetNumberField("renderThreadSafeCount", RenderThreadSafeCount);
Report.SetNumberField("nonRenderThreadSafeCount", NonRenderThreadSafeCount);
Report.SetNumberField("renderThreadSafeRatio", SafeRatio);
Report.SetArrayField("modifiedNonRTSafeSamples", ModifiedNonRTSafe);

UE_LOGFMT(LogAngelscript, Log, "Classified {} r.* CVars: {} RenderThreadSafe, {} game-thread-only.", RenderCVars.Num(), RenderThreadSafeCount, NonRenderThreadSafeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
