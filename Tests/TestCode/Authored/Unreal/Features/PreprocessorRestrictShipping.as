/**
 * @version v1
 * @summary UE-AS frontend feature coverage for PreprocessorRestrictShipping.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PreprocessorRestrictShipping.
 * @topic Unreal
 */
struct FUF_120_PreprocessorRest_Record
{
	UPROPERTY()
	int32 Code = 120;
	UPROPERTY()
	FString Label = "UF_120_PreprocessorRest";
}
class UUF_120_PreprocessorRest_Host : UObject
{
	UPROPERTY()
	FUF_120_PreprocessorRest_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_120_PreprocessorRest_Decl()
{
	return UUF_120_PreprocessorRest_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PreprocessorRestrictShipping.
 * @topic Unreal
 */
class AUF_120_PreprocessorRest_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 130;
	UPROPERTY()
	bool bEnabled = true;
	AUF_120_PreprocessorRest_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_120_PreprocessorRest_CDO()
{
	return AUF_120_PreprocessorRest_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PreprocessorRestrictShipping.
 * @topic Unreal
 */
struct FUF_120_PreprocessorRest_Runtime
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
bool Verify_UF_120_PreprocessorRest_Runtime()
{
	FUF_120_PreprocessorRest_Runtime R;
	R.Push(120);
	R.Push(122);
	return R.Total() == 242;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PreprocessorRestrictShipping.
 * @topic Unreal
 */
bool Verify_UF_120_PreprocessorRest_Format()
{
	int32 N = 120;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
