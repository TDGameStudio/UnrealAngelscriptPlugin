/**
 * @summary Dynamic material instance creation, parameter read-write round-trips, and override copying.
 * @topic Unreal, Material, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin mid-create-and-base-material
 * @summary Creating a dynamic material instance from a parent material preserves its base material reference.
 */
int VerifyGroup(UWorld World)
{
	UMaterial BaseMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (BaseMat == nullptr)
	{
		return 1;
	}

	UMaterialInstanceDynamic Mid = UKismetMaterialLibrary::CreateDynamicMaterialInstance(BaseMat, FName("TestDynamicMat"), EMIDCreationFlags::None);
	if (Mid == nullptr)
	{
		return 2;
	}

	UMaterial ResolvedBase = Mid.GetBaseMaterial();
	if (ResolvedBase != BaseMat)
	{
		return 3;
	}

	if (Mid.Parent != BaseMat)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin mid-scalar-and-vector-parameters
 * @summary Setting and getting scalar and vector parameters on a dynamic material instance round-trips values accurately.
 */
int VerifyGroup(UWorld World)
{
	UMaterial BaseMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (BaseMat == nullptr)
	{
		return 1;
	}

	UMaterialInstanceDynamic Mid = UKismetMaterialLibrary::CreateDynamicMaterialInstance(BaseMat, NAME_None, EMIDCreationFlags::None);
	if (Mid == nullptr)
	{
		return 2;
	}

	Mid.SetScalarParameterValue(FName("RoughnessScale"), 0.75f);
	float32 ScalarRead = Mid.GetScalarParameterValue(FName("RoughnessScale"));
	if (FMath::Abs(ScalarRead - 0.75f) > 0.001f)
	{
		return 3;
	}

	Mid.SetScalarParameterValue(FName("RoughnessScale"), 0.25f);
	float32 UpdatedScalar = Mid.GetScalarParameterValue(FName("RoughnessScale"));
	if (FMath::Abs(UpdatedScalar - 0.25f) > 0.001f)
	{
		return 4;
	}

	FLinearColor TintColor = FLinearColor(0.2f, 0.4f, 0.8f, 0.9f);
	Mid.SetVectorParameterValue(FName("BaseTint"), TintColor);
	FLinearColor VectorRead = Mid.GetVectorParameterValue(FName("BaseTint"));
	if (FMath::Abs(VectorRead.R - 0.2f) > 0.001f ||
		FMath::Abs(VectorRead.G - 0.4f) > 0.001f ||
		FMath::Abs(VectorRead.B - 0.8f) > 0.001f ||
		FMath::Abs(VectorRead.A - 0.9f) > 0.001f)
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin mid-texture-parameter-roundtrip
 * @summary Setting a texture parameter on a dynamic material instance stores and retrieves the transient texture handle.
 */
int VerifyGroup(UWorld World)
{
	UMaterial BaseMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	UTexture2D TransientTex = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	UTexture2D ReplacementTex = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	if (BaseMat == nullptr || TransientTex == nullptr || ReplacementTex == nullptr)
	{
		return 1;
	}

	UMaterialInstanceDynamic Mid = UKismetMaterialLibrary::CreateDynamicMaterialInstance(BaseMat, NAME_None, EMIDCreationFlags::None);
	if (Mid == nullptr)
	{
		return 2;
	}

	Mid.SetTextureParameterValue(FName("AlbedoMap"), TransientTex);
	UTexture ReadTex = Mid.GetTextureParameterValue(FName("AlbedoMap"));
	if (ReadTex != TransientTex)
	{
		return 3;
	}

	Mid.SetTextureParameterValue(FName("AlbedoMap"), ReplacementTex);
	UTexture UpdatedTex = Mid.GetTextureParameterValue(FName("AlbedoMap"));
	if (UpdatedTex != ReplacementTex)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin mid-copy-overrides-and-parameters
 * @summary Copying parameter overrides and material instance parameters transfers scalar, vector, and texture values between instances.
 */
int VerifyGroup(UWorld World)
{
	UMaterial BaseMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	UTexture2D DetailTex = Cast<UTexture2D>(NewObject(GetTransientPackage(), UTexture2D::StaticClass()));
	if (BaseMat == nullptr || DetailTex == nullptr)
	{
		return 1;
	}

	UMaterialInstanceDynamic SourceMid = UKismetMaterialLibrary::CreateDynamicMaterialInstance(BaseMat, NAME_None, EMIDCreationFlags::None);
	UMaterialInstanceDynamic TargetOverrides = UKismetMaterialLibrary::CreateDynamicMaterialInstance(BaseMat, NAME_None, EMIDCreationFlags::None);
	UMaterialInstanceDynamic TargetFullCopy = UKismetMaterialLibrary::CreateDynamicMaterialInstance(BaseMat, NAME_None, EMIDCreationFlags::None);
	if (SourceMid == nullptr || TargetOverrides == nullptr || TargetFullCopy == nullptr)
	{
		return 2;
	}

	SourceMid.SetScalarParameterValue(FName("Metallic"), 0.65f);
	SourceMid.SetVectorParameterValue(FName("EmissiveColor"), FLinearColor(1.0f, 0.5f, 0.25f, 1.0f));
	SourceMid.SetTextureParameterValue(FName("DetailTex"), DetailTex);

	TargetOverrides.CopyParameterOverrides(SourceMid);
	if (FMath::Abs(TargetOverrides.GetScalarParameterValue(FName("Metallic")) - 0.65f) > 0.001f)
	{
		return 3;
	}

	FLinearColor CopiedVec = TargetOverrides.GetVectorParameterValue(FName("EmissiveColor"));
	if (FMath::Abs(CopiedVec.R - 1.0f) > 0.001f || FMath::Abs(CopiedVec.G - 0.5f) > 0.001f)
	{
		return 4;
	}

	if (TargetOverrides.GetTextureParameterValue(FName("DetailTex")) != DetailTex)
	{
		return 5;
	}

	TargetFullCopy.SetScalarParameterValue(FName("Metallic"), 0.9f);
	TargetFullCopy.CopyMaterialInstanceParameters(SourceMid, false);
	if (FMath::Abs(TargetFullCopy.GetScalarParameterValue(FName("Metallic"))) > 0.001f)
	{
		return 6;
	}

	TargetFullCopy.CopyParameterOverrides(SourceMid);
	if (FMath::Abs(TargetFullCopy.GetScalarParameterValue(FName("Metallic")) - 0.65f) > 0.001f ||
		TargetFullCopy.GetTextureParameterValue(FName("DetailTex")) != DetailTex)
	{
		return 7;
	}

	return 0;
}
/** @end */
