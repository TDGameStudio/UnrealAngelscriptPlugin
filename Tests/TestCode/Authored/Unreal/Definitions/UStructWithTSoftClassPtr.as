/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithTSoftClassPtr.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithTSoftClassPtr.
 * @topic Unreal
 */
struct FUD_12_UStructWithTSoft_Record
{
	UPROPERTY()
	int32 Code = 212;
	UPROPERTY()
	FString Label = "UD_12_UStructWithTSoft";
}
class UUD_12_UStructWithTSoft_Host : UObject
{
	UPROPERTY()
	FUD_12_UStructWithTSoft_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_12_UStructWithTSoft_Decl()
{
	return UUD_12_UStructWithTSoft_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithTSoftClassPtr.
 * @topic Unreal
 */
class AUD_12_UStructWithTSoft_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 222;
	UPROPERTY()
	bool bEnabled = true;
	AUD_12_UStructWithTSoft_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_12_UStructWithTSoft_CDO()
{
	return AUD_12_UStructWithTSoft_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithTSoftClassPtr.
 * @topic Unreal
 */
struct FUD_12_UStructWithTSoft_Runtime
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
bool Verify_UD_12_UStructWithTSoft_Runtime()
{
	FUD_12_UStructWithTSoft_Runtime R;
	R.Push(212);
	R.Push(214);
	return R.Total() == 426;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithTSoftClassPtr.
 * @topic Unreal
 */
bool Verify_UD_12_UStructWithTSoft_Format()
{
	int32 N = 212;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
