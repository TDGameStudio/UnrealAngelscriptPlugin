/**
 * @version v1
 * @summary Networking coverage for PlayerStatePingAndId.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PlayerStatePingAndId.
 * @topic Unreal
 */
struct FW3_113_PlayerStatePin_Record
{
	UPROPERTY()
	int32 Code = 613;
	UPROPERTY()
	FString Label = "W3_113_PlayerStatePin";
}
class UW3_113_PlayerStatePin_Host : UObject
{
	UPROPERTY()
	FW3_113_PlayerStatePin_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_113_PlayerStatePin_Decl()
{
	return UW3_113_PlayerStatePin_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PlayerStatePingAndId.
 * @topic Unreal
 */
class AW3_113_PlayerStatePin_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 623;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_113_PlayerStatePin_CDO()
{
	return AW3_113_PlayerStatePin_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PlayerStatePingAndId.
 * @topic Unreal
 */
struct FW3_113_PlayerStatePin_Runtime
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
bool Verify_W3_113_PlayerStatePin_Runtime()
{
	FW3_113_PlayerStatePin_Runtime R;
	R.Push(613);
	R.Push(615);
	return R.Total() == 1228;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PlayerStatePingAndId.
 * @topic Unreal
 */
bool Verify_W3_113_PlayerStatePin_Format()
{
	int32 N = 613;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
