/**
 * @version v1
 * @summary Audits MetaHuman eye, tearline, eyelash, and teeth material instances for excessive base pass shader instruction counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 * @topic Cap:MeshDescription
 *
 * check-mh-eye-and-teeth-material-complexity
 */
/**
 * @begin check-mh-eye-and-teeth-material-complexity
 * @summary Inspects MetaHuman facial feature MaterialInstances to flag expensive refraction or subsurface shaders exceeding instruction budgets.
 * @topic CodeMode
 */
int32 MaxEyeShaderInstructions = 280;
int32 MaxTeethShaderInstructions = 190;
int32 MaxTextureSamplers = 12;

TArray<FAssetData> MetaHumanAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/MetaHumans"), MetaHumanAssets, true);

FJsonArray ExpensiveMaterials;
int32 InspectedMaterials = 0;

for (int32 Index = 0; Index < MetaHumanAssets.Num(); ++Index)
{
	FString AssetName = FString::Format("{}", MetaHumanAssets[Index].AssetName);
	bool bIsEyeMat = AssetName.Contains("Eye") || AssetName.Contains("Cornea") || AssetName.Contains("Tearline");
	bool bIsTeethMat = AssetName.Contains("Teeth") || AssetName.Contains("Saliva");
	if (!bIsEyeMat && !bIsTeethMat)
	{
		continue;
	}

	UMaterialInterface Mat = Cast<UMaterialInterface>(MetaHumanAssets[Index].GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}

	InspectedMaterials += 1;
	int32 BasePassInstructions = MaterialAudit::GetBasePassPixelInstructions(Mat);
	int32 SamplerCount = MaterialAudit::GetTextureSamplerCount(Mat);
	int32 Budget = bIsEyeMat ? MaxEyeShaderInstructions : MaxTeethShaderInstructions;

	if (BasePassInstructions > Budget || SamplerCount > MaxTextureSamplers)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Mat.GetPathName());
		Entry.SetStringField("featureGroup", bIsEyeMat ? "EyeOrTearline" : "Teeth");
		Entry.SetNumberField("basePassInstructions", BasePassInstructions);
		Entry.SetNumberField("instructionBudget", Budget);
		Entry.SetNumberField("samplerCount", SamplerCount);
		ExpensiveMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFacialMaterials", InspectedMaterials);
Report.SetNumberField("expensiveMaterialCount", ExpensiveMaterials.Num());
Report.SetArrayField("expensiveMaterials", ExpensiveMaterials);

if (ExpensiveMaterials.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MetaHuman facial material audit flagged {} eye/teeth materials exceeding shader budgets.", ExpensiveMaterials.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} MetaHuman eye and teeth materials within instruction and sampler limits.", InspectedMaterials);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
