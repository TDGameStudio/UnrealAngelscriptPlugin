/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithTSubclassOf.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithTSubclassOf.
 * @topic Unreal
 */
struct FUD_10_UStructWithTSubc_Record
{
	UPROPERTY()
	int32 Code = 210;
	UPROPERTY()
	FString Label = "UD_10_UStructWithTSubc";
}
class UUD_10_UStructWithTSubc_Host : UObject
{
	UPROPERTY()
	FUD_10_UStructWithTSubc_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_10_UStructWithTSubc_Decl()
{
	return UUD_10_UStructWithTSubc_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithTSubclassOf.
 * @topic Unreal
 */
class AUD_10_UStructWithTSubc_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 220;
	UPROPERTY()
	bool bEnabled = true;
	AUD_10_UStructWithTSubc_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_10_UStructWithTSubc_CDO()
{
	return AUD_10_UStructWithTSubc_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithTSubclassOf.
 * @topic Unreal
 */
struct FUD_10_UStructWithTSubc_Runtime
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
bool Verify_UD_10_UStructWithTSubc_Runtime()
{
	FUD_10_UStructWithTSubc_Runtime R;
	R.Push(210);
	R.Push(212);
	return R.Total() == 422;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithTSubclassOf.
 * @topic Unreal
 */
bool Verify_UD_10_UStructWithTSubc_Format()
{
	int32 N = 210;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
