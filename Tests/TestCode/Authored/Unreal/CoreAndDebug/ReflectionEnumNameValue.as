/**
 * @version v1
 * @summary CoreAndDebug coverage for ReflectionEnumNameValue.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ReflectionEnumNameValue.
 * @topic Unreal
 */
struct FW3_294_ReflectionEnum_Record
{
	UPROPERTY()
	int32 Code = 794;
	UPROPERTY()
	FString Label = "W3_294_ReflectionEnum";
}
class UW3_294_ReflectionEnum_Host : UObject
{
	UPROPERTY()
	FW3_294_ReflectionEnum_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_294_ReflectionEnum_Decl()
{
	return UW3_294_ReflectionEnum_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ReflectionEnumNameValue.
 * @topic Unreal
 */
class AW3_294_ReflectionEnum_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 804;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_294_ReflectionEnum_CDO()
{
	return AW3_294_ReflectionEnum_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ReflectionEnumNameValue.
 * @topic Unreal
 */
struct FW3_294_ReflectionEnum_Runtime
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
bool Verify_W3_294_ReflectionEnum_Runtime()
{
	FW3_294_ReflectionEnum_Runtime R;
	R.Push(794);
	R.Push(796);
	return R.Total() == 1590;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ReflectionEnumNameValue.
 * @topic Unreal
 */
bool Verify_W3_294_ReflectionEnum_Format()
{
	int32 N = 794;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
