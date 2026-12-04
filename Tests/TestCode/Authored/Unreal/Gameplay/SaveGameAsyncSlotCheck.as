/**
 * @version v1
 * @summary Gameplay coverage for SaveGameAsyncSlotCheck.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SaveGameAsyncSlotCheck.
 * @topic Unreal
 */
struct FW3_165_SaveGameAsyncS_Record
{
	UPROPERTY()
	int32 Code = 665;
	UPROPERTY()
	FString Label = "W3_165_SaveGameAsyncS";
}
class UW3_165_SaveGameAsyncS_Host : UObject
{
	UPROPERTY()
	FW3_165_SaveGameAsyncS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_165_SaveGameAsyncS_Decl()
{
	return UW3_165_SaveGameAsyncS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SaveGameAsyncSlotCheck.
 * @topic Unreal
 */
class AW3_165_SaveGameAsyncS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 675;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_165_SaveGameAsyncS_CDO()
{
	return AW3_165_SaveGameAsyncS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SaveGameAsyncSlotCheck.
 * @topic Unreal
 */
struct FW3_165_SaveGameAsyncS_Runtime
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
bool Verify_W3_165_SaveGameAsyncS_Runtime()
{
	FW3_165_SaveGameAsyncS_Runtime R;
	R.Push(665);
	R.Push(667);
	return R.Total() == 1332;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SaveGameAsyncSlotCheck.
 * @topic Unreal
 */
bool Verify_W3_165_SaveGameAsyncS_Format()
{
	int32 N = 665;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
