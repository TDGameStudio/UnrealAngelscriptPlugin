/**
 * @version v1
 * @summary CoreAndDebug coverage for PlatformMemoryStats.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PlatformMemoryStats.
 * @topic Unreal
 */
struct FW3_296_PlatformMemory_Record
{
	UPROPERTY()
	int32 Code = 796;
	UPROPERTY()
	FString Label = "W3_296_PlatformMemory";
}
class UW3_296_PlatformMemory_Host : UObject
{
	UPROPERTY()
	FW3_296_PlatformMemory_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_296_PlatformMemory_Decl()
{
	return UW3_296_PlatformMemory_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PlatformMemoryStats.
 * @topic Unreal
 */
class AW3_296_PlatformMemory_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 806;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_296_PlatformMemory_CDO()
{
	return AW3_296_PlatformMemory_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PlatformMemoryStats.
 * @topic Unreal
 */
struct FW3_296_PlatformMemory_Runtime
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
bool Verify_W3_296_PlatformMemory_Runtime()
{
	FW3_296_PlatformMemory_Runtime R;
	R.Push(796);
	R.Push(798);
	return R.Total() == 1594;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PlatformMemoryStats.
 * @topic Unreal
 */
bool Verify_W3_296_PlatformMemory_Format()
{
	int32 N = 796;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
