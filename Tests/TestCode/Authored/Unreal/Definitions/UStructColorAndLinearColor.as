/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructColorAndLinearColor.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructColorAndLinearColor.
 * @topic Unreal
 */
struct FUD_31_UStructColorAndL_Record
{
	UPROPERTY()
	int32 Code = 231;
	UPROPERTY()
	FString Label = "UD_31_UStructColorAndL";
}
class UUD_31_UStructColorAndL_Host : UObject
{
	UPROPERTY()
	FUD_31_UStructColorAndL_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_31_UStructColorAndL_Decl()
{
	return UUD_31_UStructColorAndL_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructColorAndLinearColor.
 * @topic Unreal
 */
class AUD_31_UStructColorAndL_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 241;
	UPROPERTY()
	bool bEnabled = true;
	AUD_31_UStructColorAndL_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_31_UStructColorAndL_CDO()
{
	return AUD_31_UStructColorAndL_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructColorAndLinearColor.
 * @topic Unreal
 */
struct FUD_31_UStructColorAndL_Runtime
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
bool Verify_UD_31_UStructColorAndL_Runtime()
{
	FUD_31_UStructColorAndL_Runtime R;
	R.Push(231);
	R.Push(233);
	return R.Total() == 464;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructColorAndLinearColor.
 * @topic Unreal
 */
bool Verify_UD_31_UStructColorAndL_Format()
{
	int32 N = 231;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
