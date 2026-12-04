/**
 * @version v1
 * @summary UI coverage for FCheckBoxStyleIcons.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FCheckBoxStyleIcons.
 * @topic Unreal
 */
struct FW3_44_FCheckBoxStyle_Record
{
	UPROPERTY()
	int32 Code = 544;
	UPROPERTY()
	FString Label = "W3_44_FCheckBoxStyle";
}
class UW3_44_FCheckBoxStyle_Host : UObject
{
	UPROPERTY()
	FW3_44_FCheckBoxStyle_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_44_FCheckBoxStyle_Decl()
{
	return UW3_44_FCheckBoxStyle_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FCheckBoxStyleIcons.
 * @topic Unreal
 */
class AW3_44_FCheckBoxStyle_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 554;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_44_FCheckBoxStyle_CDO()
{
	return AW3_44_FCheckBoxStyle_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FCheckBoxStyleIcons.
 * @topic Unreal
 */
struct FW3_44_FCheckBoxStyle_Runtime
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
bool Verify_W3_44_FCheckBoxStyle_Runtime()
{
	FW3_44_FCheckBoxStyle_Runtime R;
	R.Push(544);
	R.Push(546);
	return R.Total() == 1090;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FCheckBoxStyleIcons.
 * @topic Unreal
 */
bool Verify_W3_44_FCheckBoxStyle_Format()
{
	int32 N = 544;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
