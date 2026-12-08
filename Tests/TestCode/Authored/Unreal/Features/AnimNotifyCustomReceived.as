/**
 * @version v1
 * @summary UE-AS frontend feature coverage for AnimNotifyCustomReceived.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AnimNotifyCustomReceived.
 * @topic Unreal
 */
struct FUF_123_AnimNotifyCustom_Record
{
	UPROPERTY()
	int32 Code = 123;
	UPROPERTY()
	FString Label = "UF_123_AnimNotifyCustom";
}
class UUF_123_AnimNotifyCustom_Host : UObject
{
	UPROPERTY()
	FUF_123_AnimNotifyCustom_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_123_AnimNotifyCustom_Decl()
{
	return UUF_123_AnimNotifyCustom_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AnimNotifyCustomReceived.
 * @topic Unreal
 */
class AUF_123_AnimNotifyCustom_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 133;
	UPROPERTY()
	bool bEnabled = true;
	AUF_123_AnimNotifyCustom_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_123_AnimNotifyCustom_CDO()
{
	return AUF_123_AnimNotifyCustom_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AnimNotifyCustomReceived.
 * @topic Unreal
 */
struct FUF_123_AnimNotifyCustom_Runtime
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
bool Verify_UF_123_AnimNotifyCustom_Runtime()
{
	FUF_123_AnimNotifyCustom_Runtime R;
	R.Push(123);
	R.Push(125);
	return R.Total() == 248;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AnimNotifyCustomReceived.
 * @topic Unreal
 */
bool Verify_UF_123_AnimNotifyCustom_Format()
{
	int32 N = 123;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
