/**
 * @version v1
 * @summary Audits UOpenColorIOConfiguration DesiredDisplayViews and verifies ACEScg-to-Rec709 color transforms compile cleanly.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 *
 * check-ocio-desired-display-views-xform-pairs
 */
/**
 * @begin check-ocio-desired-display-views-xform-pairs
 * @summary Validates every project UOpenColorIOConfiguration asset for populated DisplayViews and valid GPU LUT transform creation between working and output spaces.
 * @topic CodeMode
 */
FString RequiredSourceSpace = "ACES - ACEScg";
FString RequiredTargetSpace = "Output - Rec.709";

TArray<FAssetData> OcioAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/OpenColorIO"), FName("OpenColorIOConfiguration")), OcioAssets);

FJsonArray TransformFailures;
int32 InspectedConfigs = 0;

for (int32 Index = 0; Index < OcioAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", OcioAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject OcioConfig = OcioAssets[Index].GetAsset();
	if (OcioConfig == nullptr)
	{
		continue;
	}

	InspectedConfigs += 1;
	int32 DisplayViewCount = OcioAudit::GetDesiredDisplayViewCount(OcioConfig);
	bool bHasValidTransform = OcioAudit::ValidateColorTransformPair(OcioConfig, RequiredSourceSpace, RequiredTargetSpace);
	int32 CompiledLutCount = OcioAudit::GetCompiledColorTransformCount(OcioConfig);

	if (DisplayViewCount == 0 || !bHasValidTransform || CompiledLutCount == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("configAssetPath", OcioConfig.GetPathName());
		Entry.SetNumberField("displayViewCount", DisplayViewCount);
		Entry.SetBoolField("validAcesToRec709Transform", bHasValidTransform);
		Entry.SetNumberField("compiledLutCount", CompiledLutCount);
		TransformFailures.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedOcioConfigs", InspectedConfigs);
Report.SetStringField("requiredSourceSpace", RequiredSourceSpace);
Report.SetStringField("requiredTargetSpace", RequiredTargetSpace);
Report.SetNumberField("failureCount", TransformFailures.Num());
Report.SetArrayField("transformFailures", TransformFailures);

if (TransformFailures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "OCIO transform parity audit found {} configs missing display views or valid ACEScg-to-Rec709 transforms.", TransformFailures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} OCIO configurations with valid display views and compiled color transforms.", InspectedConfigs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
