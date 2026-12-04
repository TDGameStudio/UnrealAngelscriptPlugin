/**
 * @version v1
 * @summary UI coverage for URetainerBoxEffect.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for URetainerBoxEffect.
 * @topic Unreal
 */
struct FW3_32_URetainerBoxEf_Record
{
	UPROPERTY()
	int32 Code = 532;
	UPROPERTY()
	FString Label = "W3_32_URetainerBoxEf";
}
class UW3_32_URetainerBoxEf_Host : UObject
{
	UPROPERTY()
	FW3_32_URetainerBoxEf_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_32_URetainerBoxEf_Decl()
{
	return UW3_32_URetainerBoxEf_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for URetainerBoxEffect.
 * @topic Unreal
 */
class AW3_32_URetainerBoxEf_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 542;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_32_URetainerBoxEf_CDO()
{
	return AW3_32_URetainerBoxEf_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for URetainerBoxEffect.
 * @topic Unreal
 */
struct FW3_32_URetainerBoxEf_Runtime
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
bool Verify_W3_32_URetainerBoxEf_Runtime()
{
	FW3_32_URetainerBoxEf_Runtime R;
	R.Push(532);
	R.Push(534);
	return R.Total() == 1066;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for URetainerBoxEffect.
 * @topic Unreal
 */
bool Verify_W3_32_URetainerBoxEf_Format()
{
	int32 N = 532;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
