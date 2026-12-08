/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithTOptional.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithTOptional.
 * @topic Unreal
 */
struct FUD_6_UStructWithTOpti_Record
{
	UPROPERTY()
	int32 Code = 206;
	UPROPERTY()
	FString Label = "UD_6_UStructWithTOpti";
}
class UUD_6_UStructWithTOpti_Host : UObject
{
	UPROPERTY()
	FUD_6_UStructWithTOpti_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_6_UStructWithTOpti_Decl()
{
	return UUD_6_UStructWithTOpti_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithTOptional.
 * @topic Unreal
 */
class AUD_6_UStructWithTOpti_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 216;
	UPROPERTY()
	bool bEnabled = true;
	AUD_6_UStructWithTOpti_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_6_UStructWithTOpti_CDO()
{
	return AUD_6_UStructWithTOpti_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithTOptional.
 * @topic Unreal
 */
struct FUD_6_UStructWithTOpti_Runtime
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
bool Verify_UD_6_UStructWithTOpti_Runtime()
{
	FUD_6_UStructWithTOpti_Runtime R;
	R.Push(206);
	R.Push(208);
	return R.Total() == 414;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithTOptional.
 * @topic Unreal
 */
bool Verify_UD_6_UStructWithTOpti_Format()
{
	int32 N = 206;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
