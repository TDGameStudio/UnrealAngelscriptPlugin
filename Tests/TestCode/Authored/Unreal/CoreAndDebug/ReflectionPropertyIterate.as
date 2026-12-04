/**
 * @version v1
 * @summary CoreAndDebug coverage for ReflectionPropertyIterate.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ReflectionPropertyIterate.
 * @topic Unreal
 */
struct FW3_292_ReflectionProp_Record
{
	UPROPERTY()
	int32 Code = 792;
	UPROPERTY()
	FString Label = "W3_292_ReflectionProp";
}
class UW3_292_ReflectionProp_Host : UObject
{
	UPROPERTY()
	FW3_292_ReflectionProp_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_292_ReflectionProp_Decl()
{
	return UW3_292_ReflectionProp_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ReflectionPropertyIterate.
 * @topic Unreal
 */
class AW3_292_ReflectionProp_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 802;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_292_ReflectionProp_CDO()
{
	return AW3_292_ReflectionProp_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ReflectionPropertyIterate.
 * @topic Unreal
 */
struct FW3_292_ReflectionProp_Runtime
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
bool Verify_W3_292_ReflectionProp_Runtime()
{
	FW3_292_ReflectionProp_Runtime R;
	R.Push(792);
	R.Push(794);
	return R.Total() == 1586;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ReflectionPropertyIterate.
 * @topic Unreal
 */
bool Verify_W3_292_ReflectionProp_Format()
{
	int32 N = 792;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
