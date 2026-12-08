/**
 * @version v1
 * @summary Validates Datasmith-imported architectural lights for missing IES photometric profiles, mismatched intensity units, and oversized attenuation radii.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-dsm-light-profile-ies-and-photo-units
 */
/**
 * @begin check-dsm-light-profile-ies-and-photo-units
 * @summary Inspects Datasmith local lights for bUseIESBrightness, valid IESTexture assignment, physical intensity units, and attenuation radius caps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Datasmith IES photometric audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

const float32 MaxIndoorAttenuationCm = 4500.0f;
int32 LightsInspected = 0;
int32 MissingIesTextureCount = 0;
int32 UnitlessModeCount = 0;
int32 OversizedAttenuationCount = 0;
FJsonArray LightIssues;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString Label = Actor.GetActorNameOrLabel();
	if (!Actor.ActorHasTag(FName("Datasmith")) && !Label.StartsWith("DSM_"))
	{
		continue;
	}

	TArray<ULocalLightComponent> LocalLights;
	Actor.GetComponentsByClass(ULocalLightComponent::StaticClass(), LocalLights);

	for (int32 LightIdx = 0; LightIdx < LocalLights.Num(); ++LightIdx)
	{
		ULocalLightComponent LightComp = LocalLights[LightIdx];
		LightsInspected += 1;

		FString UseIesStr;
		FString IesTexStr;
		FString IntensityUnitsStr;
		CodeMode::Reflection::GetPropertyText(LightComp, "bUseIESBrightness", UseIesStr);
		CodeMode::Reflection::GetPropertyText(LightComp, "IESTexture", IesTexStr);
		CodeMode::Reflection::GetPropertyText(LightComp, "IntensityUnits", IntensityUnitsStr);

		bool bUseIes = UseIesStr == "True";
		bool bMissingIes = bUseIes && (IesTexStr.IsEmpty() || IesTexStr == "None");
		bool bUnitless = IntensityUnitsStr == "Unitless";
		bool bOversizedAtten = LightComp.AttenuationRadius > MaxIndoorAttenuationCm;

		if (bMissingIes)
		{
			MissingIesTextureCount += 1;
		}
		if (bUnitless)
		{
			UnitlessModeCount += 1;
		}
		if (bOversizedAtten)
		{
			OversizedAttenuationCount += 1;
		}

		if (bMissingIes || bUnitless || bOversizedAtten)
		{
			FJsonObject Issue;
			Issue.SetStringField("actorLabel", Label);
			Issue.SetStringField("component", LightComp.GetName());
			Issue.SetBoolField("missingIesTexture", bMissingIes);
			Issue.SetStringField("intensityUnits", IntensityUnitsStr);
			Issue.SetNumberField("attenuationRadiusCm", LightComp.AttenuationRadius);
			LightIssues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("lightsInspected", LightsInspected);
Report.SetNumberField("missingIesTextureCount", MissingIesTextureCount);
Report.SetNumberField("unitlessModeCount", UnitlessModeCount);
Report.SetNumberField("oversizedAttenuationCount", OversizedAttenuationCount);
Report.SetArrayField("issues", LightIssues);

if (LightIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Datasmith photometric audit flagged {} lights ({} missing IES, {} unitless, {} oversized radius).", LightIssues.Num(), MissingIesTextureCount, UnitlessModeCount, OversizedAttenuationCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Datasmith photometric audit passed across {} local lights.", LightsInspected);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
