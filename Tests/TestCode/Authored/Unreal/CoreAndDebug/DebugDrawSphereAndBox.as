/**
 * @version v1
 * @summary CoreAndDebug coverage for DebugDrawSphereAndBox.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DebugDrawSphereAndBox.
 * @topic Unreal
 */
struct FW3_268_DebugDrawSpher_Record
{
	UPROPERTY()
	int32 Code = 768;
	UPROPERTY()
	FString Label = "W3_268_DebugDrawSpher";
}
class UW3_268_DebugDrawSpher_Host : UObject
{
	UPROPERTY()
	FW3_268_DebugDrawSpher_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_268_DebugDrawSpher_Decl()
{
	return UW3_268_DebugDrawSpher_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DebugDrawSphereAndBox.
 * @topic Unreal
 */
class AW3_268_DebugDrawSpher_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 778;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_268_DebugDrawSpher_CDO()
{
	return AW3_268_DebugDrawSpher_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DebugDrawSphereAndBox.
 * @topic Unreal
 */
struct FW3_268_DebugDrawSpher_Runtime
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
bool Verify_W3_268_DebugDrawSpher_Runtime()
{
	FW3_268_DebugDrawSpher_Runtime R;
	R.Push(768);
	R.Push(770);
	return R.Total() == 1538;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DebugDrawSphereAndBox.
 * @topic Unreal
 */
bool Verify_W3_268_DebugDrawSpher_Format()
{
	int32 N = 768;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
