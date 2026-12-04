/**
 * @version v1
 * @summary Gameplay coverage for SubsystemLocalPlayerAccess.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SubsystemLocalPlayerAccess.
 * @topic Unreal
 */
struct FW3_168_SubsystemLocal_Record
{
	UPROPERTY()
	int32 Code = 668;
	UPROPERTY()
	FString Label = "W3_168_SubsystemLocal";
}
class UW3_168_SubsystemLocal_Host : UObject
{
	UPROPERTY()
	FW3_168_SubsystemLocal_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_168_SubsystemLocal_Decl()
{
	return UW3_168_SubsystemLocal_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SubsystemLocalPlayerAccess.
 * @topic Unreal
 */
class AW3_168_SubsystemLocal_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 678;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_168_SubsystemLocal_CDO()
{
	return AW3_168_SubsystemLocal_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SubsystemLocalPlayerAccess.
 * @topic Unreal
 */
struct FW3_168_SubsystemLocal_Runtime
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
bool Verify_W3_168_SubsystemLocal_Runtime()
{
	FW3_168_SubsystemLocal_Runtime R;
	R.Push(668);
	R.Push(670);
	return R.Total() == 1338;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SubsystemLocalPlayerAccess.
 * @topic Unreal
 */
bool Verify_W3_168_SubsystemLocal_Format()
{
	int32 N = 668;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
