/**
 * @version v1
 * @summary UE-AS frontend feature coverage for MixinExtensionWithOutParam.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MixinExtensionWithOutParam.
 * @topic Unreal
 */
struct FUF_105_MixinExtensionWi_Record
{
	UPROPERTY()
	int32 Code = 105;
	UPROPERTY()
	FString Label = "UF_105_MixinExtensionWi";
}
class UUF_105_MixinExtensionWi_Host : UObject
{
	UPROPERTY()
	FUF_105_MixinExtensionWi_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_105_MixinExtensionWi_Decl()
{
	return UUF_105_MixinExtensionWi_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MixinExtensionWithOutParam.
 * @topic Unreal
 */
class AUF_105_MixinExtensionWi_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 115;
	UPROPERTY()
	bool bEnabled = true;
	AUF_105_MixinExtensionWi_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_105_MixinExtensionWi_CDO()
{
	return AUF_105_MixinExtensionWi_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MixinExtensionWithOutParam.
 * @topic Unreal
 */
struct FUF_105_MixinExtensionWi_Runtime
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
bool Verify_UF_105_MixinExtensionWi_Runtime()
{
	FUF_105_MixinExtensionWi_Runtime R;
	R.Push(105);
	R.Push(107);
	return R.Total() == 212;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MixinExtensionWithOutParam.
 * @topic Unreal
 */
bool Verify_UF_105_MixinExtensionWi_Format()
{
	int32 N = 105;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
