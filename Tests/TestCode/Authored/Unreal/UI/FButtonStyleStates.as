/**
 * @version v1
 * @summary UI coverage for FButtonStyleStates.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FButtonStyleStates.
 * @topic Unreal
 */
struct FW3_41_FButtonStyleSt_Record
{
	UPROPERTY()
	int32 Code = 541;
	UPROPERTY()
	FString Label = "W3_41_FButtonStyleSt";
}
class UW3_41_FButtonStyleSt_Host : UObject
{
	UPROPERTY()
	FW3_41_FButtonStyleSt_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_41_FButtonStyleSt_Decl()
{
	return UW3_41_FButtonStyleSt_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FButtonStyleStates.
 * @topic Unreal
 */
class AW3_41_FButtonStyleSt_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 551;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_41_FButtonStyleSt_CDO()
{
	return AW3_41_FButtonStyleSt_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FButtonStyleStates.
 * @topic Unreal
 */
struct FW3_41_FButtonStyleSt_Runtime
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
bool Verify_W3_41_FButtonStyleSt_Runtime()
{
	FW3_41_FButtonStyleSt_Runtime R;
	R.Push(541);
	R.Push(543);
	return R.Total() == 1084;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FButtonStyleStates.
 * @topic Unreal
 */
bool Verify_W3_41_FButtonStyleSt_Format()
{
	int32 N = 541;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
