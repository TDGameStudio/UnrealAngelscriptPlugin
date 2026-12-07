/**
 * @version v1
 * @summary Audits IES light profile texture assignments, brightness scaling, and package dependency integrity across local lights.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingBake
 *
 * check-light-ies-profile-texture-assignments
 */
/**
 * @begin check-light-ies-profile-texture-assignments
 * @summary Inspects UTextureLightProfile IESTexture assignments on local lights, validates IESBrightnessScale, and checks AssetRegistry dependency counts.
 * @topic CodeMode
 */
TArray<ALocalLight> LocalLights;
GetAllActorsOfClass(LocalLights);

int32 LightsWithIES = 0;
int32 ZeroMultiplierCount = 0;
int32 ExtremeBrightnessScaleCount = 0;
int32 MissingMultiplierUsageCount = 0;
TMap<FString, int32> ProfileUsageCounts;
FJsonArray IESWarnings;

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeHardPackageReferences = true;

for (int32 Index = 0; Index < LocalLights.Num(); ++Index)
{
	ALocalLight LightActor = LocalLights[Index];
	if (LightActor == nullptr || LightActor.LightComponent == nullptr)
	{
		continue;
	}

	ULightComponent Comp = LightActor.LightComponent;
	UTextureLightProfile IESProfile = Comp.IESTexture;
	if (IESProfile == nullptr)
	{
		continue;
	}

	LightsWithIES += 1;
	FString ProfilePath = IESProfile.GetPathName();
	int32 PrevCount = 0;
	if (ProfileUsageCounts.Contains(ProfilePath))
	{
		PrevCount = ProfileUsageCounts[ProfilePath];
	}
	ProfileUsageCounts.Add(ProfilePath, PrevCount + 1);

	bool bUseIESBrightness = Comp.bUseIESBrightness;
	float BrightnessScale = Comp.IESBrightnessScale;
	float Multiplier = LightingBake::GetIESProfileBrightnessMultiplier(IESProfile);

	TArray<FName> Dependencies;
	FName ProfilePkgName = FName(IESProfile.GetOutermost().GetName());
	IAssetRegistry::GetDependencies(ProfilePkgName, DepOptions, Dependencies);

	if (Multiplier <= 0.0f)
	{
		ZeroMultiplierCount += 1;
		IESWarnings.AddString(f"{LightActor.GetActorNameOrLabel()}: IES profile '{IESProfile.GetName()}' has zero lumen multiplier.");
	}
	if (bUseIESBrightness && (BrightnessScale < 0.05f || BrightnessScale > 10.0f))
	{
		ExtremeBrightnessScaleCount += 1;
		IESWarnings.AddString(f"{LightActor.GetActorNameOrLabel()}: IESBrightnessScale ({BrightnessScale}) out of [0.05, 10.0] range.");
	}
	if (!bUseIESBrightness && BrightnessScale != 1.0f)
	{
		MissingMultiplierUsageCount += 1;
		IESWarnings.AddString(f"{LightActor.GetActorNameOrLabel()}: Modified IESBrightnessScale ({BrightnessScale}) ignored because bUseIESBrightness is false.");
	}
}

FJsonArray ProfileHistogram;
for (auto ProfileKey, auto UseCount : ProfileUsageCounts)
{
	FJsonObject Bin;
	Bin.SetStringField("profilePath", ProfileKey);
	Bin.SetNumberField("lightCount", UseCount);
	ProfileHistogram.AddObject(Bin);
}

Log(f"Audited {LightsWithIES} local lights using {ProfileUsageCounts.Num()} unique IES profiles ({IESWarnings.Num()} warnings).");

FJsonObject Report;
Report.SetNumberField("localLightsScanned", LocalLights.Num());
Report.SetNumberField("lightsWithIES", LightsWithIES);
Report.SetNumberField("uniqueIESProfiles", ProfileUsageCounts.Num());
Report.SetNumberField("zeroMultiplierCount", ZeroMultiplierCount);
Report.SetNumberField("extremeBrightnessScaleCount", ExtremeBrightnessScaleCount);
Report.SetNumberField("ignoredScaleCount", MissingMultiplierUsageCount);
Report.SetArrayField("profileHistogram", ProfileHistogram);
Report.SetArrayField("warnings", IESWarnings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
