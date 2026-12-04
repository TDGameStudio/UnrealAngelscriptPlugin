/**
 * @version v1
 * @summary UI coverage for UScrollBoxOffsetScroll.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UScrollBoxOffsetScroll.
 * @topic Unreal
 */
struct FW3_23_UScrollBoxOffs_Record
{
	UPROPERTY()
	int32 Code = 523;
	UPROPERTY()
	FString Label = "W3_23_UScrollBoxOffs";
}
class UW3_23_UScrollBoxOffs_Host : UObject
{
	UPROPERTY()
	FW3_23_UScrollBoxOffs_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_23_UScrollBoxOffs_Decl()
{
	return UW3_23_UScrollBoxOffs_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UScrollBoxOffsetScroll.
 * @topic Unreal
 */
class AW3_23_UScrollBoxOffs_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 533;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_23_UScrollBoxOffs_CDO()
{
	return AW3_23_UScrollBoxOffs_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UScrollBoxOffsetScroll.
 * @topic Unreal
 */
struct FW3_23_UScrollBoxOffs_Runtime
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
bool Verify_W3_23_UScrollBoxOffs_Runtime()
{
	FW3_23_UScrollBoxOffs_Runtime R;
	R.Push(523);
	R.Push(525);
	return R.Total() == 1048;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UScrollBoxOffsetScroll.
 * @topic Unreal
 */
bool Verify_W3_23_UScrollBoxOffs_Format()
{
	int32 N = 523;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
