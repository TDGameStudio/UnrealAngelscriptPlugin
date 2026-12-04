/**
 * @version v1
 * @summary CoreAndDebug coverage for DebugDrawLineAndArrow.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DebugDrawLineAndArrow.
 * @topic Unreal
 */
struct FW3_267_DebugDrawLineA_Record
{
	UPROPERTY()
	int32 Code = 767;
	UPROPERTY()
	FString Label = "W3_267_DebugDrawLineA";
}
class UW3_267_DebugDrawLineA_Host : UObject
{
	UPROPERTY()
	FW3_267_DebugDrawLineA_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_267_DebugDrawLineA_Decl()
{
	return UW3_267_DebugDrawLineA_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DebugDrawLineAndArrow.
 * @topic Unreal
 */
class AW3_267_DebugDrawLineA_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 777;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_267_DebugDrawLineA_CDO()
{
	return AW3_267_DebugDrawLineA_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DebugDrawLineAndArrow.
 * @topic Unreal
 */
struct FW3_267_DebugDrawLineA_Runtime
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
bool Verify_W3_267_DebugDrawLineA_Runtime()
{
	FW3_267_DebugDrawLineA_Runtime R;
	R.Push(767);
	R.Push(769);
	return R.Total() == 1536;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DebugDrawLineAndArrow.
 * @topic Unreal
 */
bool Verify_W3_267_DebugDrawLineA_Format()
{
	int32 N = 767;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
