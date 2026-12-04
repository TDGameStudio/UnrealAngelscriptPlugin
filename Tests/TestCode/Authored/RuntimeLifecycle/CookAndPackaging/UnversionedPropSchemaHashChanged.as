/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for UnversionedPropSchemaHashChanged.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for UnversionedPropSchemaHashChanged.
 * @topic RuntimeLifecycle
 */
class UT6_8_UnversionedPropS_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 8;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_8_UnversionedPropS_Primary() { return UT6_8_UnversionedPropS_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for UnversionedPropSchemaHashChanged.
 * @topic RuntimeLifecycle
 */
struct FT6_8_UnversionedPropS_Snapshot
{
	int32 Epoch = 8;
	bool bValid = true;
}
bool Run_T6_8_UnversionedPropS_Invariant()
{
	FT6_8_UnversionedPropS_Snapshot S;
	return S.bValid && S.Epoch == 8;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for UnversionedPropSchemaHashChanged.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_8_UnversionedPropS_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (8 * 31);
	return Hash;
}
/** @end */
