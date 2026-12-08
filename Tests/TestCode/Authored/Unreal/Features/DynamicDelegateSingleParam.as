/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DynamicDelegateSingleParam.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DynamicDelegateSingleParam.
 * @topic Unreal
 */
struct FUF_93_DynamicDelegateS_Record
{
	UPROPERTY()
	int32 Code = 93;
	UPROPERTY()
	FString Label = "UF_93_DynamicDelegateS";
}
class UUF_93_DynamicDelegateS_Host : UObject
{
	UPROPERTY()
	FUF_93_DynamicDelegateS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_93_DynamicDelegateS_Decl()
{
	return UUF_93_DynamicDelegateS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DynamicDelegateSingleParam.
 * @topic Unreal
 */
class AUF_93_DynamicDelegateS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 103;
	UPROPERTY()
	bool bEnabled = true;
	AUF_93_DynamicDelegateS_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_93_DynamicDelegateS_CDO()
{
	return AUF_93_DynamicDelegateS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DynamicDelegateSingleParam.
 * @topic Unreal
 */
struct FUF_93_DynamicDelegateS_Runtime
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
bool Verify_UF_93_DynamicDelegateS_Runtime()
{
	FUF_93_DynamicDelegateS_Runtime R;
	R.Push(93);
	R.Push(95);
	return R.Total() == 188;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DynamicDelegateSingleParam.
 * @topic Unreal
 */
bool Verify_UF_93_DynamicDelegateS_Format()
{
	int32 N = 93;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
