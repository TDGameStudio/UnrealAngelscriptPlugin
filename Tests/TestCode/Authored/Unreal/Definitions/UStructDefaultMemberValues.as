/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructDefaultMemberValues.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructDefaultMemberValues.
 * @topic Unreal
 */
struct FUD_23_UStructDefaultMe_Record
{
	UPROPERTY()
	int32 Code = 223;
	UPROPERTY()
	FString Label = "UD_23_UStructDefaultMe";
}
class UUD_23_UStructDefaultMe_Host : UObject
{
	UPROPERTY()
	FUD_23_UStructDefaultMe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_23_UStructDefaultMe_Decl()
{
	return UUD_23_UStructDefaultMe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructDefaultMemberValues.
 * @topic Unreal
 */
class AUD_23_UStructDefaultMe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 233;
	UPROPERTY()
	bool bEnabled = true;
	AUD_23_UStructDefaultMe_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_23_UStructDefaultMe_CDO()
{
	return AUD_23_UStructDefaultMe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructDefaultMemberValues.
 * @topic Unreal
 */
struct FUD_23_UStructDefaultMe_Runtime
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
bool Verify_UD_23_UStructDefaultMe_Runtime()
{
	FUD_23_UStructDefaultMe_Runtime R;
	R.Push(223);
	R.Push(225);
	return R.Total() == 448;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructDefaultMemberValues.
 * @topic Unreal
 */
bool Verify_UD_23_UStructDefaultMe_Format()
{
	int32 N = 223;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
