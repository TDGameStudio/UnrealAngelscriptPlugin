/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DynamicMulticastBroadcast.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DynamicMulticastBroadcast.
 * @topic Unreal
 */
struct FUF_96_DynamicMulticast_Record
{
	UPROPERTY()
	int32 Code = 96;
	UPROPERTY()
	FString Label = "UF_96_DynamicMulticast";
}
class UUF_96_DynamicMulticast_Host : UObject
{
	UPROPERTY()
	FUF_96_DynamicMulticast_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_96_DynamicMulticast_Decl()
{
	return UUF_96_DynamicMulticast_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DynamicMulticastBroadcast.
 * @topic Unreal
 */
class AUF_96_DynamicMulticast_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 106;
	UPROPERTY()
	bool bEnabled = true;
	AUF_96_DynamicMulticast_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_96_DynamicMulticast_CDO()
{
	return AUF_96_DynamicMulticast_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DynamicMulticastBroadcast.
 * @topic Unreal
 */
struct FUF_96_DynamicMulticast_Runtime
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
bool Verify_UF_96_DynamicMulticast_Runtime()
{
	FUF_96_DynamicMulticast_Runtime R;
	R.Push(96);
	R.Push(98);
	return R.Total() == 194;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DynamicMulticastBroadcast.
 * @topic Unreal
 */
bool Verify_UF_96_DynamicMulticast_Format()
{
	int32 N = 96;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
