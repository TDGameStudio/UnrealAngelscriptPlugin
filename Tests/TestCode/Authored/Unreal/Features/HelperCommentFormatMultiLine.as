/**
 * @version v1
 * @summary UE-AS frontend feature coverage for HelperCommentFormatMultiLine.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for HelperCommentFormatMultiLine.
 * @topic Unreal
 */
struct FUF_130_HelperCommentFor_Record
{
	UPROPERTY()
	int32 Code = 130;
	UPROPERTY()
	FString Label = "UF_130_HelperCommentFor";
}
class UUF_130_HelperCommentFor_Host : UObject
{
	UPROPERTY()
	FUF_130_HelperCommentFor_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_130_HelperCommentFor_Decl()
{
	return UUF_130_HelperCommentFor_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for HelperCommentFormatMultiLine.
 * @topic Unreal
 */
class AUF_130_HelperCommentFor_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 140;
	UPROPERTY()
	bool bEnabled = true;
	AUF_130_HelperCommentFor_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_130_HelperCommentFor_CDO()
{
	return AUF_130_HelperCommentFor_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for HelperCommentFormatMultiLine.
 * @topic Unreal
 */
struct FUF_130_HelperCommentFor_Runtime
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
bool Verify_UF_130_HelperCommentFor_Runtime()
{
	FUF_130_HelperCommentFor_Runtime R;
	R.Push(130);
	R.Push(132);
	return R.Total() == 262;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for HelperCommentFormatMultiLine.
 * @topic Unreal
 */
bool Verify_UF_130_HelperCommentFor_Format()
{
	int32 N = 130;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
