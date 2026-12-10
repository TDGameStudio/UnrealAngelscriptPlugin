/**
 * @summary Material parameter collection metadata queries and MaterialLibrary runtime parameter safety checks.
 * @topic Unreal, Material, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin mpc-metadata-and-default-queries
 * @summary Querying scalar and vector parameter names, default values, and base collection on an empty transient collection returns expected defaults.
 */
int VerifyGroup(UWorld World)
{
	UMaterialParameterCollection Collection = Cast<UMaterialParameterCollection>(
		UMaterialParameterCollection::StaticClass().GetDefaultObject());
	if (Collection == nullptr)
	{
		return 1;
	}

	TArray<FName> ScalarNames = Collection.GetScalarParameterNames();
	if (ScalarNames.Num() != 0)
	{
		return 2;
	}

	TArray<FName> VectorNames = Collection.GetVectorParameterNames();
	if (VectorNames.Num() != 0)
	{
		return 3;
	}

	bool bFoundMissingScalar = true;
	float32 MissingScalarDefault = Collection.GetScalarParameterDefaultValue(FName("UnknownScalarParam"), bFoundMissingScalar);
	if (bFoundMissingScalar || FMath::Abs(MissingScalarDefault) > 0.001f)
	{
		return 4;
	}

	bool bFoundMissingVector = true;
	FLinearColor MissingVectorDefault = Collection.GetVectorParameterDefaultValue(FName("UnknownVectorParam"), bFoundMissingVector);
	if (bFoundMissingVector ||
		FMath::Abs(MissingVectorDefault.R) > 0.001f ||
		FMath::Abs(MissingVectorDefault.G) > 0.001f ||
		FMath::Abs(MissingVectorDefault.B) > 0.001f)
	{
		return 5;
	}

	if (Collection.GetBaseParameterCollection() != nullptr)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin mpc-kismet-runtime-readwrite-and-isolation
 * @summary MaterialLibrary scalar and vector parameter accessors handle null collections safely without allocating NullRHI collection resources.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UKismetMaterialLibrary::SetScalarParameterValue(nullptr, FName("NullCollectionScalar"), 1.5f);
	float32 NullScalar = UKismetMaterialLibrary::GetScalarParameterValue(nullptr, FName("NullCollectionScalar"));
	if (FMath::Abs(NullScalar) > 0.001f)
	{
		return 2;
	}

	UKismetMaterialLibrary::SetVectorParameterValue(nullptr, FName("NullCollectionVector"), FLinearColor::Blue);
	FLinearColor NullVec = UKismetMaterialLibrary::GetVectorParameterValue(nullptr, FName("NullCollectionVector"));
	if (FMath::Abs(NullVec.R) > 0.001f ||
		FMath::Abs(NullVec.G) > 0.001f ||
		FMath::Abs(NullVec.B) > 0.001f ||
		FMath::Abs(NullVec.A - 1.0f) > 0.001f)
	{
		return 3;
	}

	return 0;
}
/** @end */
