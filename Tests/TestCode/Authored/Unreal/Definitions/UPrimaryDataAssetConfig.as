/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UPrimaryDataAssetConfig.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPrimaryDataAssetConfig.
 * @topic Unreal
 */
struct FUD_74_UPrimaryDataAsse_Record
{
	UPROPERTY()
	int32 Code = 274;
	UPROPERTY()
	FString Label = "UD_74_UPrimaryDataAsse";
}
class UUD_74_UPrimaryDataAsse_Host : UObject
{
	UPROPERTY()
	FUD_74_UPrimaryDataAsse_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_74_UPrimaryDataAsse_Decl()
{
	return UUD_74_UPrimaryDataAsse_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPrimaryDataAssetConfig.
 * @topic Unreal
 */
class AUD_74_UPrimaryDataAsse_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 284;
	UPROPERTY()
	bool bEnabled = true;
	AUD_74_UPrimaryDataAsse_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_74_UPrimaryDataAsse_CDO()
{
	return AUD_74_UPrimaryDataAsse_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPrimaryDataAssetConfig.
 * @topic Unreal
 */
struct FUD_74_UPrimaryDataAsse_Runtime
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
bool Verify_UD_74_UPrimaryDataAsse_Runtime()
{
	FUD_74_UPrimaryDataAsse_Runtime R;
	R.Push(274);
	R.Push(276);
	return R.Total() == 550;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPrimaryDataAssetConfig.
 * @topic Unreal
 */
bool Verify_UD_74_UPrimaryDataAsse_Format()
{
	int32 N = 274;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
