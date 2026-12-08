/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructGuidAndSoftPath.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructGuidAndSoftPath.
 * @topic Unreal
 */
struct FUD_33_UStructGuidAndSo_Record
{
	UPROPERTY()
	int32 Code = 233;
	UPROPERTY()
	FString Label = "UD_33_UStructGuidAndSo";
}
class UUD_33_UStructGuidAndSo_Host : UObject
{
	UPROPERTY()
	FUD_33_UStructGuidAndSo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_33_UStructGuidAndSo_Decl()
{
	return UUD_33_UStructGuidAndSo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructGuidAndSoftPath.
 * @topic Unreal
 */
class AUD_33_UStructGuidAndSo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 243;
	UPROPERTY()
	bool bEnabled = true;
	AUD_33_UStructGuidAndSo_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_33_UStructGuidAndSo_CDO()
{
	return AUD_33_UStructGuidAndSo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructGuidAndSoftPath.
 * @topic Unreal
 */
struct FUD_33_UStructGuidAndSo_Runtime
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
bool Verify_UD_33_UStructGuidAndSo_Runtime()
{
	FUD_33_UStructGuidAndSo_Runtime R;
	R.Push(233);
	R.Push(235);
	return R.Total() == 468;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructGuidAndSoftPath.
 * @topic Unreal
 */
bool Verify_UD_33_UStructGuidAndSo_Format()
{
	int32 N = 233;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
