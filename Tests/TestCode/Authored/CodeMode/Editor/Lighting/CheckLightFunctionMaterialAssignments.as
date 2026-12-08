/**
 * @version v1
 * @summary Audits LightFunction material assignments across level lights for domain validity, fade distance, and shader cost.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingBake
 *
 * check-light-function-material-assignments
 */
/**
 * @begin check-light-function-material-assignments
 * @summary Scans all ALight actors with LightFunctionMaterial set to verify MD_LightFunction domain, non-zero fade distances, and instruction budgets.
 * @topic CodeMode
 */
TArray<ALight> AllLights;
GetAllActorsOfClass(AllLights);

int32 LightsWithFunction = 0;
int32 WrongDomainCount = 0;
int32 InfiniteFadeCount = 0;
int32 ExpensiveShaderCount = 0;
FJsonArray FunctionEntries;

for (int32 Index = 0; Index < AllLights.Num(); ++Index)
{
	ALight LightActor = AllLights[Index];
	if (LightActor == nullptr || LightActor.LightComponent == nullptr)
	{
		continue;
	}

	ULightComponent Comp = LightActor.LightComponent;
	UMaterialInterface FuncMat = Comp.LightFunctionMaterial;
	if (FuncMat == nullptr)
	{
		continue;
	}

	LightsWithFunction += 1;
	FString DomainName = MaterialAudit::GetMaterialDomainName(FuncMat);
	int32 BasePassInstructions = MaterialAudit::GetPixelShaderInstructionCount(FuncMat);
	float FadeDist = Comp.LightFunctionFadeDistance;

	FJsonArray Warnings;
	if (DomainName != "MD_LightFunction")
	{
		WrongDomainCount += 1;
		Warnings.AddString(FString::Format("Material '{}' has domain '{}' instead of MD_LightFunction.", FuncMat.GetName(), DomainName));
	}
	if (FadeDist <= 0.0f && Cast<ADirectionalLight>(LightActor) == nullptr)
	{
		InfiniteFadeCount += 1;
		Warnings.AddString("Local light function has zero LightFunctionFadeDistance and evaluates at all distances.");
	}
	if (BasePassInstructions > 120)
	{
		ExpensiveShaderCount += 1;
		Warnings.AddString(FString::Format("LightFunction shader instruction count ({}) exceeds 120-instruction budget.", BasePassInstructions));
	}

	FJsonObject Entry;
	Entry.SetStringField("light", LightActor.GetActorNameOrLabel());
	Entry.SetStringField("material", FuncMat.GetName());
	Entry.SetStringField("domain", DomainName);
	Entry.SetNumberField("fadeDistance", FadeDist);
	Entry.SetNumberField("shaderInstructions", BasePassInstructions);
	Entry.SetArrayField("warnings", Warnings);
	FunctionEntries.AddObject(Entry);
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} lights with LightFunctions: {} wrong domain, {} no fade, {} expensive.", LightsWithFunction, WrongDomainCount, InfiniteFadeCount, ExpensiveShaderCount);

FJsonObject Report;
Report.SetNumberField("totalLightsScanned", AllLights.Num());
Report.SetNumberField("lightsWithFunction", LightsWithFunction);
Report.SetNumberField("wrongDomainCount", WrongDomainCount);
Report.SetNumberField("infiniteFadeCount", InfiniteFadeCount);
Report.SetNumberField("expensiveShaderCount", ExpensiveShaderCount);
Report.SetArrayField("entries", FunctionEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
