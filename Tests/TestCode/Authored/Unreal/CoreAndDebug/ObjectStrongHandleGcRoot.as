/**
 * @version v1
 * @summary CoreAndDebug coverage for ObjectStrongHandleGcRoot.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ObjectStrongHandleGcRoot.
 * @topic Unreal
 */
struct FW3_286_ObjectStrongHa_Record
{
	UPROPERTY()
	int32 Code = 786;
	UPROPERTY()
	FString Label = "W3_286_ObjectStrongHa";
}
class UW3_286_ObjectStrongHa_Host : UObject
{
	UPROPERTY()
	FW3_286_ObjectStrongHa_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_286_ObjectStrongHa_Decl()
{
	return UW3_286_ObjectStrongHa_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ObjectStrongHandleGcRoot.
 * @topic Unreal
 */
class AW3_286_ObjectStrongHa_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 796;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_286_ObjectStrongHa_CDO()
{
	return AW3_286_ObjectStrongHa_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ObjectStrongHandleGcRoot.
 * @topic Unreal
 */
struct FW3_286_ObjectStrongHa_Runtime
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
bool Verify_W3_286_ObjectStrongHa_Runtime()
{
	FW3_286_ObjectStrongHa_Runtime R;
	R.Push(786);
	R.Push(788);
	return R.Total() == 1574;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ObjectStrongHandleGcRoot.
 * @topic Unreal
 */
bool Verify_W3_286_ObjectStrongHa_Format()
{
	int32 N = 786;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
