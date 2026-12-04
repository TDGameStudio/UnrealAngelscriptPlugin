/**
 * @version v1
 * @summary Settings lifecycle coverage for CompileOptions_PreprocessorDefines.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for CompileOptions_PreprocessorDefines.
 * @topic RuntimeLifecycle
 */
class UT6_70_CompileOptions_P_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 70;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_70_CompileOptions_P_Primary() { return UT6_70_CompileOptions_P_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CompileOptions_PreprocessorDefines.
 * @topic RuntimeLifecycle
 */
struct FT6_70_CompileOptions_P_Snapshot
{
	int32 Epoch = 70;
	bool bValid = true;
}
bool Run_T6_70_CompileOptions_P_Invariant()
{
	FT6_70_CompileOptions_P_Snapshot S;
	return S.bValid && S.Epoch == 70;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CompileOptions_PreprocessorDefines.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_70_CompileOptions_P_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (70 * 31);
	return Hash;
}
/** @end */
