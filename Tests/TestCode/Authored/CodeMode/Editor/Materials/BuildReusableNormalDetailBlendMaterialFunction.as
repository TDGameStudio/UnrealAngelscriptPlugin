/**
 * @version v1
 * @summary Authors a reusable UMaterialFunction asset that blends a base normal with a strength-scaled detail normal and exposes it to the library.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-reusable-normal-detail-blend-material-function
 */
/**
 * @begin build-reusable-normal-detail-blend-material-function
 * @summary Creates MF_BlendDetailNormal with FunctionInput pins, weighted normal combination, Normalize, and FunctionOutput, then updates the function.
 * @topic CodeMode
 */
FString TargetDir = "/Game/MaterialFunctions/Normals";
FString AssetName = "MF_BlendDetailNormal";
UMaterialFunction MatFunc = Cast<UMaterialFunction>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterialFunction::StaticClass(), nullptr));

if (MatFunc == nullptr)
{
	Error(f"Failed to create UMaterialFunction asset at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	MatFunc.Modify();
	MatFunc.Description = "Blends a base tangent-space normal with a strength-weighted detail normal and normalizes the result.";
	MatFunc.bExposeToLibrary = true;

	UMaterialExpressionFunctionInput BaseNormalIn = Cast<UMaterialExpressionFunctionInput>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionFunctionInput::StaticClass(), -920, -180));
	BaseNormalIn.InputName = n"BaseNormal";
	BaseNormalIn.InputType = EFunctionInputType::FunctionInput_Vector3;
	BaseNormalIn.PreviewValue = FVector4(0.0f, 0.0f, 1.0f, 1.0f);
	BaseNormalIn.bUsePreviewValueAsDefault = true;

	UMaterialExpressionFunctionInput DetailNormalIn = Cast<UMaterialExpressionFunctionInput>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionFunctionInput::StaticClass(), -920, 40));
	DetailNormalIn.InputName = n"DetailNormal";
	DetailNormalIn.InputType = EFunctionInputType::FunctionInput_Vector3;
	DetailNormalIn.PreviewValue = FVector4(0.0f, 0.0f, 1.0f, 1.0f);
	DetailNormalIn.bUsePreviewValueAsDefault = true;

	UMaterialExpressionFunctionInput DetailStrengthIn = Cast<UMaterialExpressionFunctionInput>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionFunctionInput::StaticClass(), -920, 240));
	DetailStrengthIn.InputName = n"DetailStrength";
	DetailStrengthIn.InputType = EFunctionInputType::FunctionInput_Scalar;
	DetailStrengthIn.PreviewValue = FVector4(0.5f, 0.0f, 0.0f, 0.0f);
	DetailStrengthIn.bUsePreviewValueAsDefault = true;

	UMaterialExpressionConstant3Vector FlatNormal = Cast<UMaterialExpressionConstant3Vector>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionConstant3Vector::StaticClass(), -920, 380));
	FlatNormal.Constant = FLinearColor(0.0f, 0.0f, 1.0f, 1.0f);

	UMaterialExpressionLinearInterpolate ScaledDetail = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionLinearInterpolate::StaticClass(), -600, 120));
	UMaterialEditingLibrary::ConnectMaterialExpressions(FlatNormal, "", ScaledDetail, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(DetailNormalIn, "", ScaledDetail, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(DetailStrengthIn, "", ScaledDetail, "Alpha");

	UMaterialExpressionAdd Combined = Cast<UMaterialExpressionAdd>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionAdd::StaticClass(), -360, -20));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseNormalIn, "", Combined, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledDetail, "", Combined, "B");

	UMaterialExpressionNormalize Normalized = Cast<UMaterialExpressionNormalize>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionNormalize::StaticClass(), -160, -20));
	UMaterialEditingLibrary::ConnectMaterialExpressions(Combined, "", Normalized, "");

	UMaterialExpressionFunctionOutput ResultOut = Cast<UMaterialExpressionFunctionOutput>(
		UMaterialEditingLibrary::CreateMaterialExpressionInFunction(MatFunc, UMaterialExpressionFunctionOutput::StaticClass(), 60, -20));
	ResultOut.OutputName = n"BlendedNormal";
	UMaterialEditingLibrary::ConnectMaterialExpressions(Normalized, "", ResultOut, "");

	UMaterialEditingLibrary::LayoutMaterialFunctionExpressions(MatFunc);
	UMaterialEditingLibrary::UpdateMaterialFunction(MatFunc, nullptr);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressionsInFunction(MatFunc);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("functionPath", MatFunc.GetPathName());
	Report.SetBoolField("exposedToLibrary", MatFunc.bExposeToLibrary);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Authored reusable material function {MatFunc.GetPathName()} with {NodeCount} expressions.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
