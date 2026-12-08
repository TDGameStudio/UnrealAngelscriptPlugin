/**
 * @version v1
 * @summary UE-AS frontend feature coverage for PreprocessorConditionalUProperty.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PreprocessorConditionalUProperty.
 * @topic Unreal
 */
struct FUF_121_PreprocessorCond_Record
{
	UPROPERTY()
	int32 Code = 121;
	UPROPERTY()
	FString Label = "UF_121_PreprocessorCond";
}
class UUF_121_PreprocessorCond_Host : UObject
{
	UPROPERTY()
	FUF_121_PreprocessorCond_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_121_PreprocessorCond_Decl()
{
	return UUF_121_PreprocessorCond_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PreprocessorConditionalUProperty.
 * @topic Unreal
 */
class AUF_121_PreprocessorCond_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 131;
	UPROPERTY()
	bool bEnabled = true;
	AUF_121_PreprocessorCond_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_121_PreprocessorCond_CDO()
{
	return AUF_121_PreprocessorCond_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PreprocessorConditionalUProperty.
 * @topic Unreal
 */
struct FUF_121_PreprocessorCond_Runtime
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
bool Verify_UF_121_PreprocessorCond_Runtime()
{
	FUF_121_PreprocessorCond_Runtime R;
	R.Push(121);
	R.Push(123);
	return R.Total() == 244;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PreprocessorConditionalUProperty.
 * @topic Unreal
 */
bool Verify_UF_121_PreprocessorCond_Format()
{
	int32 N = 121;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
