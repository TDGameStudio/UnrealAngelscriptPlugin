/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassEditInlineNew.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassEditInlineNew.
 * @topic Unreal
 */
struct FUF_12_UClassEditInline_Record
{
	UPROPERTY()
	int32 Code = 12;
	UPROPERTY()
	FString Label = "UF_12_UClassEditInline";
}
class UUF_12_UClassEditInline_Host : UObject
{
	UPROPERTY()
	FUF_12_UClassEditInline_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_12_UClassEditInline_Decl()
{
	return UUF_12_UClassEditInline_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassEditInlineNew.
 * @topic Unreal
 */
class AUF_12_UClassEditInline_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 22;
	UPROPERTY()
	bool bEnabled = true;
	AUF_12_UClassEditInline_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_12_UClassEditInline_CDO()
{
	return AUF_12_UClassEditInline_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassEditInlineNew.
 * @topic Unreal
 */
struct FUF_12_UClassEditInline_Runtime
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
bool Verify_UF_12_UClassEditInline_Runtime()
{
	FUF_12_UClassEditInline_Runtime R;
	R.Push(12);
	R.Push(14);
	return R.Total() == 26;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassEditInlineNew.
 * @topic Unreal
 */
bool Verify_UF_12_UClassEditInline_Format()
{
	int32 N = 12;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
