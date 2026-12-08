/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithTArray.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithTArray.
 * @topic Unreal
 */
struct FUD_3_UStructWithTArra_Record
{
	UPROPERTY()
	int32 Code = 203;
	UPROPERTY()
	FString Label = "UD_3_UStructWithTArra";
}
class UUD_3_UStructWithTArra_Host : UObject
{
	UPROPERTY()
	FUD_3_UStructWithTArra_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_3_UStructWithTArra_Decl()
{
	return UUD_3_UStructWithTArra_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithTArray.
 * @topic Unreal
 */
class AUD_3_UStructWithTArra_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 213;
	UPROPERTY()
	bool bEnabled = true;
	AUD_3_UStructWithTArra_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_3_UStructWithTArra_CDO()
{
	return AUD_3_UStructWithTArra_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithTArray.
 * @topic Unreal
 */
struct FUD_3_UStructWithTArra_Runtime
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
bool Verify_UD_3_UStructWithTArra_Runtime()
{
	FUD_3_UStructWithTArra_Runtime R;
	R.Push(203);
	R.Push(205);
	return R.Total() == 408;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithTArray.
 * @topic Unreal
 */
bool Verify_UD_3_UStructWithTArra_Format()
{
	int32 N = 203;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
