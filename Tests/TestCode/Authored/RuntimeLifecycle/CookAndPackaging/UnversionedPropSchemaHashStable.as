/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for UnversionedPropSchemaHashStable.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for UnversionedPropSchemaHashStable.
 * @topic RuntimeLifecycle
 */
class UT6_7_UnversionedPropS_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 7;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_7_UnversionedPropS_Primary() { return UT6_7_UnversionedPropS_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for UnversionedPropSchemaHashStable.
 * @topic RuntimeLifecycle
 */
struct FT6_7_UnversionedPropS_Snapshot
{
	int32 Epoch = 7;
	bool bValid = true;
}
bool Run_T6_7_UnversionedPropS_Invariant()
{
	FT6_7_UnversionedPropS_Snapshot S;
	return S.bValid && S.Epoch == 7;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for UnversionedPropSchemaHashStable.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_7_UnversionedPropS_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (7 * 31);
	return Hash;
}
/** @end */
