/**
 * @version v1
 * @summary Executes r.DumpRenderTargetPoolMemory via ExecAndCapture to audit transient and persistent GPU render target VRAM allocations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-render-target-pool-allocation-audit
 */
/**
 * @begin capture-render-target-pool-allocation-audit
 * @summary Captures r.DumpRenderTargetPoolMemory output, tallies total render target pool MB, and flags individual targets larger than 32 MB.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for render target pool audit.");
}

FString DumpRaw = Console::ExecAndCapture(World, "r.DumpRenderTargetPoolMemory");
TArray<FString> Lines;
DumpRaw.ParseIntoArrayLines(Lines, true);

FJsonArray HeavyTargets;
int32 TotalTargets = 0;
float32 TotalMb = 0.0f;

for (int32 Index = 0; Index < Lines.Num(); ++Index)
{
	FString Line = Lines[Index].TrimStartAndEnd();
	if (!Line.Contains("MB") || Line.StartsWith("Total"))
	{
		continue;
	}

	int32 MbPos = Line.Find("MB");
	FString Prefix = Line.Left(MbPos).TrimStartAndEnd();
	TArray<FString> PrefixTokens;
	Prefix.ParseIntoArrayWS(PrefixTokens);
	if (PrefixTokens.Num() == 0)
	{
		continue;
	}

	float32 SizeMb = float32(String::Conv_StringToDouble(PrefixTokens[PrefixTokens.Num() - 1]));
	TotalTargets += 1;
	TotalMb += SizeMb;

	if (SizeMb >= 32.0f)
	{
		FJsonObject Entry;
		Entry.SetNumberField("sizeMb", SizeMb);
		Entry.SetStringField("rawEntry", Line);
		HeavyTargets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("targetCount", TotalTargets);
Report.SetNumberField("totalPoolMb", TotalMb);
Report.SetNumberField("heavyTargetCount", HeavyTargets.Num());
Report.SetArrayField("heavyTargets", HeavyTargets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} render targets totaling {} MB ({} targets >= 32 MB).", TotalTargets, TotalMb, HeavyTargets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
