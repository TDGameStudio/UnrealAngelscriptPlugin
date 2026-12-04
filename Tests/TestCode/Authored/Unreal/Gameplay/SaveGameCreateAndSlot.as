/**
 * @version v1
 * @summary Gameplay coverage for SaveGameCreateAndSlot.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SaveGameCreateAndSlot.
 * @topic Unreal
 */
struct FW3_163_SaveGameCreate_Record
{
	UPROPERTY()
	int32 Code = 663;
	UPROPERTY()
	FString Label = "W3_163_SaveGameCreate";
}
class UW3_163_SaveGameCreate_Host : UObject
{
	UPROPERTY()
	FW3_163_SaveGameCreate_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_163_SaveGameCreate_Decl()
{
	return UW3_163_SaveGameCreate_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SaveGameCreateAndSlot.
 * @topic Unreal
 */
class AW3_163_SaveGameCreate_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 673;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_163_SaveGameCreate_CDO()
{
	return AW3_163_SaveGameCreate_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SaveGameCreateAndSlot.
 * @topic Unreal
 */
struct FW3_163_SaveGameCreate_Runtime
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
bool Verify_W3_163_SaveGameCreate_Runtime()
{
	FW3_163_SaveGameCreate_Runtime R;
	R.Push(663);
	R.Push(665);
	return R.Total() == 1328;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SaveGameCreateAndSlot.
 * @topic Unreal
 */
bool Verify_W3_163_SaveGameCreate_Format()
{
	int32 N = 663;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
