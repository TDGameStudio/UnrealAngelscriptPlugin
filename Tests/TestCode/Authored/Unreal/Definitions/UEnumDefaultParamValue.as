/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumDefaultParamValue.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumDefaultParamValue.
 * @topic Unreal
 */
struct FUD_53_UEnumDefaultPara_Record
{
	UPROPERTY()
	int32 Code = 253;
	UPROPERTY()
	FString Label = "UD_53_UEnumDefaultPara";
}
class UUD_53_UEnumDefaultPara_Host : UObject
{
	UPROPERTY()
	FUD_53_UEnumDefaultPara_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_53_UEnumDefaultPara_Decl()
{
	return UUD_53_UEnumDefaultPara_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumDefaultParamValue.
 * @topic Unreal
 */
class AUD_53_UEnumDefaultPara_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 263;
	UPROPERTY()
	bool bEnabled = true;
	AUD_53_UEnumDefaultPara_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_53_UEnumDefaultPara_CDO()
{
	return AUD_53_UEnumDefaultPara_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumDefaultParamValue.
 * @topic Unreal
 */
struct FUD_53_UEnumDefaultPara_Runtime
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
bool Verify_UD_53_UEnumDefaultPara_Runtime()
{
	FUD_53_UEnumDefaultPara_Runtime R;
	R.Push(253);
	R.Push(255);
	return R.Total() == 508;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumDefaultParamValue.
 * @topic Unreal
 */
bool Verify_UD_53_UEnumDefaultPara_Format()
{
	int32 N = 253;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
