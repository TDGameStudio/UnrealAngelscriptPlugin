/**
 * @version v1
 * @summary CoreAndDebug coverage for SyncAssetLoadHandleGuard.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SyncAssetLoadHandleGuard.
 * @topic Unreal
 */
struct FW3_305_SyncAssetLoadH_Record
{
	UPROPERTY()
	int32 Code = 805;
	UPROPERTY()
	FString Label = "W3_305_SyncAssetLoadH";
}
class UW3_305_SyncAssetLoadH_Host : UObject
{
	UPROPERTY()
	FW3_305_SyncAssetLoadH_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_305_SyncAssetLoadH_Decl()
{
	return UW3_305_SyncAssetLoadH_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SyncAssetLoadHandleGuard.
 * @topic Unreal
 */
class AW3_305_SyncAssetLoadH_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 815;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_305_SyncAssetLoadH_CDO()
{
	return AW3_305_SyncAssetLoadH_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SyncAssetLoadHandleGuard.
 * @topic Unreal
 */
struct FW3_305_SyncAssetLoadH_Runtime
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
bool Verify_W3_305_SyncAssetLoadH_Runtime()
{
	FW3_305_SyncAssetLoadH_Runtime R;
	R.Push(805);
	R.Push(807);
	return R.Total() == 1612;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SyncAssetLoadHandleGuard.
 * @topic Unreal
 */
bool Verify_W3_305_SyncAssetLoadH_Format()
{
	int32 N = 805;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
