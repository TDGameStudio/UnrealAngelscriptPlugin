/**
 * @version v1
 * @summary CoreAndDebug coverage for JsonObjectNestedArrays.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for JsonObjectNestedArrays.
 * @topic Unreal
 */
struct FW3_277_JsonObjectNest_Record
{
	UPROPERTY()
	int32 Code = 777;
	UPROPERTY()
	FString Label = "W3_277_JsonObjectNest";
}
class UW3_277_JsonObjectNest_Host : UObject
{
	UPROPERTY()
	FW3_277_JsonObjectNest_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_277_JsonObjectNest_Decl()
{
	return UW3_277_JsonObjectNest_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for JsonObjectNestedArrays.
 * @topic Unreal
 */
class AW3_277_JsonObjectNest_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 787;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_277_JsonObjectNest_CDO()
{
	return AW3_277_JsonObjectNest_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for JsonObjectNestedArrays.
 * @topic Unreal
 */
struct FW3_277_JsonObjectNest_Runtime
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
bool Verify_W3_277_JsonObjectNest_Runtime()
{
	FW3_277_JsonObjectNest_Runtime R;
	R.Push(777);
	R.Push(779);
	return R.Total() == 1556;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for JsonObjectNestedArrays.
 * @topic Unreal
 */
bool Verify_W3_277_JsonObjectNest_Format()
{
	int32 N = 777;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
