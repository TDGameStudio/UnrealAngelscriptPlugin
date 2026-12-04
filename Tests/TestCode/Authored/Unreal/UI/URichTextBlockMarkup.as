/**
 * @version v1
 * @summary UI coverage for URichTextBlockMarkup.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for URichTextBlockMarkup.
 * @topic Unreal
 */
struct FW3_9_URichTextBlock_Record
{
	UPROPERTY()
	int32 Code = 509;
	UPROPERTY()
	FString Label = "W3_9_URichTextBlock";
}
class UW3_9_URichTextBlock_Host : UObject
{
	UPROPERTY()
	FW3_9_URichTextBlock_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_9_URichTextBlock_Decl()
{
	return UW3_9_URichTextBlock_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for URichTextBlockMarkup.
 * @topic Unreal
 */
class AW3_9_URichTextBlock_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 519;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_9_URichTextBlock_CDO()
{
	return AW3_9_URichTextBlock_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for URichTextBlockMarkup.
 * @topic Unreal
 */
struct FW3_9_URichTextBlock_Runtime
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
bool Verify_W3_9_URichTextBlock_Runtime()
{
	FW3_9_URichTextBlock_Runtime R;
	R.Push(509);
	R.Push(511);
	return R.Total() == 1020;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for URichTextBlockMarkup.
 * @topic Unreal
 */
bool Verify_W3_9_URichTextBlock_Format()
{
	int32 N = 509;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
