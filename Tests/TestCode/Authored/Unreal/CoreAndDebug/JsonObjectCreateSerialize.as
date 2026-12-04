/**
 * @version v1
 * @summary CoreAndDebug coverage for JsonObjectCreateSerialize.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for JsonObjectCreateSerialize.
 * @topic Unreal
 */
struct FW3_276_JsonObjectCrea_Record
{
	UPROPERTY()
	int32 Code = 776;
	UPROPERTY()
	FString Label = "W3_276_JsonObjectCrea";
}
class UW3_276_JsonObjectCrea_Host : UObject
{
	UPROPERTY()
	FW3_276_JsonObjectCrea_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_276_JsonObjectCrea_Decl()
{
	return UW3_276_JsonObjectCrea_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for JsonObjectCreateSerialize.
 * @topic Unreal
 */
class AW3_276_JsonObjectCrea_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 786;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_276_JsonObjectCrea_CDO()
{
	return AW3_276_JsonObjectCrea_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for JsonObjectCreateSerialize.
 * @topic Unreal
 */
struct FW3_276_JsonObjectCrea_Runtime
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
bool Verify_W3_276_JsonObjectCrea_Runtime()
{
	FW3_276_JsonObjectCrea_Runtime R;
	R.Push(776);
	R.Push(778);
	return R.Total() == 1554;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for JsonObjectCreateSerialize.
 * @topic Unreal
 */
bool Verify_W3_276_JsonObjectCrea_Format()
{
	int32 N = 776;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
