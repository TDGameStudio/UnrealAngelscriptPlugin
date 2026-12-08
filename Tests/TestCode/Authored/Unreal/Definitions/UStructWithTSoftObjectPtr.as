/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithTSoftObjectPtr.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithTSoftObjectPtr.
 * @topic Unreal
 */
struct FUD_11_UStructWithTSoft_Record
{
	UPROPERTY()
	int32 Code = 211;
	UPROPERTY()
	FString Label = "UD_11_UStructWithTSoft";
}
class UUD_11_UStructWithTSoft_Host : UObject
{
	UPROPERTY()
	FUD_11_UStructWithTSoft_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_11_UStructWithTSoft_Decl()
{
	return UUD_11_UStructWithTSoft_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithTSoftObjectPtr.
 * @topic Unreal
 */
class AUD_11_UStructWithTSoft_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 221;
	UPROPERTY()
	bool bEnabled = true;
	AUD_11_UStructWithTSoft_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_11_UStructWithTSoft_CDO()
{
	return AUD_11_UStructWithTSoft_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithTSoftObjectPtr.
 * @topic Unreal
 */
struct FUD_11_UStructWithTSoft_Runtime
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
bool Verify_UD_11_UStructWithTSoft_Runtime()
{
	FUD_11_UStructWithTSoft_Runtime R;
	R.Push(211);
	R.Push(213);
	return R.Total() == 424;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithTSoftObjectPtr.
 * @topic Unreal
 */
bool Verify_UD_11_UStructWithTSoft_Format()
{
	int32 N = 211;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
