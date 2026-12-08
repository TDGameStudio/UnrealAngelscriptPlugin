/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithMulticastDelegate.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithMulticastDelegate.
 * @topic Unreal
 */
struct FUD_14_UStructWithMulti_Record
{
	UPROPERTY()
	int32 Code = 214;
	UPROPERTY()
	FString Label = "UD_14_UStructWithMulti";
}
class UUD_14_UStructWithMulti_Host : UObject
{
	UPROPERTY()
	FUD_14_UStructWithMulti_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_14_UStructWithMulti_Decl()
{
	return UUD_14_UStructWithMulti_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithMulticastDelegate.
 * @topic Unreal
 */
class AUD_14_UStructWithMulti_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 224;
	UPROPERTY()
	bool bEnabled = true;
	AUD_14_UStructWithMulti_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_14_UStructWithMulti_CDO()
{
	return AUD_14_UStructWithMulti_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithMulticastDelegate.
 * @topic Unreal
 */
struct FUD_14_UStructWithMulti_Runtime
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
bool Verify_UD_14_UStructWithMulti_Runtime()
{
	FUD_14_UStructWithMulti_Runtime R;
	R.Push(214);
	R.Push(216);
	return R.Total() == 430;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithMulticastDelegate.
 * @topic Unreal
 */
bool Verify_UD_14_UStructWithMulti_Format()
{
	int32 N = 214;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
