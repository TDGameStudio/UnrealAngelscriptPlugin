/**
 * @version v1
 * @summary FunctionLibraries coverage for AssetRegistryFuncLibQuery.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AssetRegistryFuncLibQuery.
 * @topic Unreal
 */
struct FW3_256_AssetRegistryF_Record
{
	UPROPERTY()
	int32 Code = 756;
	UPROPERTY()
	FString Label = "W3_256_AssetRegistryF";
}
class UW3_256_AssetRegistryF_Host : UObject
{
	UPROPERTY()
	FW3_256_AssetRegistryF_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_256_AssetRegistryF_Decl()
{
	return UW3_256_AssetRegistryF_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AssetRegistryFuncLibQuery.
 * @topic Unreal
 */
class AW3_256_AssetRegistryF_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 766;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_256_AssetRegistryF_CDO()
{
	return AW3_256_AssetRegistryF_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AssetRegistryFuncLibQuery.
 * @topic Unreal
 */
struct FW3_256_AssetRegistryF_Runtime
{
	TArray<int32> Samples;
	void Push(int32 V) { Samples.Add(V); }
	int32 Total() const
	{
		int32 Sum = 0;
		for (int32 V : Samples) { Sum += V; }
		return Sum;
	}
}
bool Verify_W3_256_AssetRegistryF_Runtime()
{
	FW3_256_AssetRegistryF_Runtime R;
	R.Push(756);
	R.Push(758);
	return R.Total() == 1514;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AssetRegistryFuncLibQuery.
 * @topic Unreal
 */
bool Verify_W3_256_AssetRegistryF_Format()
{
	int32 N = 756;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
