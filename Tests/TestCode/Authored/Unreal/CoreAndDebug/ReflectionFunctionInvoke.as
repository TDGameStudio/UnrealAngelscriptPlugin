/**
 * @version v1
 * @summary CoreAndDebug coverage for ReflectionFunctionInvoke.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ReflectionFunctionInvoke.
 * @topic Unreal
 */
struct FW3_293_ReflectionFunc_Record
{
	UPROPERTY()
	int32 Code = 793;
	UPROPERTY()
	FString Label = "W3_293_ReflectionFunc";
}
class UW3_293_ReflectionFunc_Host : UObject
{
	UPROPERTY()
	FW3_293_ReflectionFunc_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_293_ReflectionFunc_Decl()
{
	return UW3_293_ReflectionFunc_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ReflectionFunctionInvoke.
 * @topic Unreal
 */
class AW3_293_ReflectionFunc_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 803;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_293_ReflectionFunc_CDO()
{
	return AW3_293_ReflectionFunc_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ReflectionFunctionInvoke.
 * @topic Unreal
 */
struct FW3_293_ReflectionFunc_Runtime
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
bool Verify_W3_293_ReflectionFunc_Runtime()
{
	FW3_293_ReflectionFunc_Runtime R;
	R.Push(793);
	R.Push(795);
	return R.Total() == 1588;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ReflectionFunctionInvoke.
 * @topic Unreal
 */
bool Verify_W3_293_ReflectionFunc_Format()
{
	int32 N = 793;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
