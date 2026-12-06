/**
 * @version v1
 * @summary Audits and normalizes character material instance albedo tint vector parameters to stay within physically based luminance limits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * batch-update-material-instance-vector-parameter
 */
/**
 * @begin batch-update-material-instance-vector-parameter
 * @summary Reads BaseColorTint vector parameters on character material instances and clamps out-of-range PBR luminance values.
 * @topic CodeMode
 */
FName CharacterMaterialRoot = n"/Game/Characters/Materials";
FName TintParameterName = n"BaseColorTint";
float32 MinLuminance = 0.02f;
float32 MaxLuminance = 0.85f;

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(CharacterMaterialRoot, Assets, true);

FJsonArray Violations;
int32 AuditedCount = 0;
int32 ClampedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(Assets[Index].GetAsset());
	if (Instance == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FLinearColor Tint = UMaterialEditingLibrary::GetMaterialInstanceVectorParameterValue(Instance, TintParameterName);
	float32 Luminance = 0.2126f * Tint.R + 0.7152f * Tint.G + 0.0722f * Tint.B;

	if (Luminance >= MinLuminance && Luminance <= MaxLuminance)
	{
		continue;
	}

	float32 ScaleFactor = 1.0f;
	if (Luminance < MinLuminance && Luminance > 0.0001f)
	{
		ScaleFactor = MinLuminance / Luminance;
	}
	else if (Luminance > MaxLuminance)
	{
		ScaleFactor = MaxLuminance / Luminance;
	}

	FLinearColor AdjustedTint(
		Math::Clamp(Tint.R * ScaleFactor, 0.02f, 0.90f),
		Math::Clamp(Tint.G * ScaleFactor, 0.02f, 0.90f),
		Math::Clamp(Tint.B * ScaleFactor, 0.02f, 0.90f),
		Tint.A
	);

	Instance.Modify();
	UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Instance, TintParameterName, AdjustedTint);
	UMaterialEditingLibrary::UpdateMaterialInstance(Instance);
	ClampedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("assetPath", Instance.GetPathName());
	Entry.SetNumberField("originalLuminance", Luminance);
	Entry.SetNumberField("scaleFactor", ScaleFactor);
	Violations.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("parameter", f"{TintParameterName}");
Report.SetNumberField("auditedInstances", AuditedCount);
Report.SetNumberField("clampedInstances", ClampedCount);
Report.SetArrayField("violations", Violations);

if (ClampedCount > 0)
{
	Warning(f"Clamped {ClampedCount} character material instances whose {TintParameterName} fell outside PBR luminance bounds.");
}
else
{
	Log(f"All {AuditedCount} character material instances passed PBR luminance bounds.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
