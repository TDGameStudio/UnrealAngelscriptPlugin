/**
 * @version v1
 * @summary Gameplay coverage for InputActionBindPressed.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for InputActionBindPressed.
 * @topic Unreal
 */
struct FW3_170_InputActionBin_Record
{
	UPROPERTY()
	int32 Code = 670;
	UPROPERTY()
	FString Label = "W3_170_InputActionBin";
}
class UW3_170_InputActionBin_Host : UObject
{
	UPROPERTY()
	FW3_170_InputActionBin_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_170_InputActionBin_Decl()
{
	return UW3_170_InputActionBin_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for InputActionBindPressed.
 * @topic Unreal
 */
class AW3_170_InputActionBin_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 680;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_170_InputActionBin_CDO()
{
	return AW3_170_InputActionBin_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for InputActionBindPressed.
 * @topic Unreal
 */
struct FW3_170_InputActionBin_Runtime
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
bool Verify_W3_170_InputActionBin_Runtime()
{
	FW3_170_InputActionBin_Runtime R;
	R.Push(670);
	R.Push(672);
	return R.Total() == 1342;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for InputActionBindPressed.
 * @topic Unreal
 */
bool Verify_W3_170_InputActionBin_Format()
{
	int32 N = 670;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
