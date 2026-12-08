/**
 * @version v1
 * @summary Apply a reversible runtime Virtual Shadow Map GPU relief profile by adjusting resolution LOD bias and SMRT ray count CVars.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeCVar
 *
 * tune-vsm-page-pool-and-res-bias
 */
/**
 * @begin tune-vsm-page-pool-and-res-bias
 * @summary Snapshots original VSM console variables into CodeMode session state and applies a lower-cost bias and SMRT ray profile.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for VSM GPU relief tuning.");
}

FConsoleVariable LocalBias("r.Shadow.Virtual.ResolutionLodBiasLocal", 0.0f);
FConsoleVariable DirBias("r.Shadow.Virtual.ResolutionLodBiasDirectional", 0.0f);
FConsoleVariable SmrtRaysLocal("r.Shadow.Virtual.SMRT.RayCountLocal", 0);

float32 PrevLocalBias = LocalBias.GetFloat();
float32 PrevDirBias = DirBias.GetFloat();
int32 PrevSmrtRays = SmrtRaysLocal.GetInt();

if (!CodeMode::SessionHas("vsm_orig_local_bias"))
{
	CodeMode::SessionSet("vsm_orig_local_bias", FString::Format("{}", PrevLocalBias));
	CodeMode::SessionSet("vsm_orig_dir_bias", FString::Format("{}", PrevDirBias));
	CodeMode::SessionSet("vsm_orig_smrt_rays_local", FString::Format("{}", PrevSmrtRays));
}

float32 NewLocalBias = PrevLocalBias + 1.0f;
float32 NewDirBias = PrevDirBias + 0.5f;
int32 NewSmrtRays = PrevSmrtRays > 4 ? 4 : PrevSmrtRays;

LocalBias.SetFloat(NewLocalBias);
DirBias.SetFloat(NewDirBias);
SmrtRaysLocal.SetInt(NewSmrtRays);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("localBiasBefore", PrevLocalBias);
Report.SetNumberField("localBiasAfter", NewLocalBias);
Report.SetNumberField("directionalBiasBefore", PrevDirBias);
Report.SetNumberField("directionalBiasAfter", NewDirBias);
Report.SetNumberField("smrtRayCountLocalBefore", PrevSmrtRays);
Report.SetNumberField("smrtRayCountLocalAfter", NewSmrtRays);
Report.SetBoolField("baselineSavedInSession", CodeMode::SessionHas("vsm_orig_local_bias"));

UE_LOGFMT(LogAngelscript, Log, "VSM GPU relief applied: LocalBias {}->{}, DirBias {}->{}, SMRT local rays {}->{}.", PrevLocalBias, NewLocalBias, PrevDirBias, NewDirBias, PrevSmrtRays, NewSmrtRays);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
