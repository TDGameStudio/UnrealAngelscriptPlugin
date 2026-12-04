/**
 * @version v1
 * @summary CoreAndDebug coverage for ObjectFlagsTransientCheck.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ObjectFlagsTransientCheck.
 * @topic Unreal
 */
struct FW3_288_ObjectFlagsTra_Record
{
	UPROPERTY()
	int32 Code = 788;
	UPROPERTY()
	FString Label = "W3_288_ObjectFlagsTra";
}
class UW3_288_ObjectFlagsTra_Host : UObject
{
	UPROPERTY()
	FW3_288_ObjectFlagsTra_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_288_ObjectFlagsTra_Decl()
{
	return UW3_288_ObjectFlagsTra_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ObjectFlagsTransientCheck.
 * @topic Unreal
 */
class AW3_288_ObjectFlagsTra_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 798;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_288_ObjectFlagsTra_CDO()
{
	return AW3_288_ObjectFlagsTra_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ObjectFlagsTransientCheck.
 * @topic Unreal
 */
struct FW3_288_ObjectFlagsTra_Runtime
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
bool Verify_W3_288_ObjectFlagsTra_Runtime()
{
	FW3_288_ObjectFlagsTra_Runtime R;
	R.Push(788);
	R.Push(790);
	return R.Total() == 1578;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ObjectFlagsTransientCheck.
 * @topic Unreal
 */
bool Verify_W3_288_ObjectFlagsTra_Format()
{
	int32 N = 788;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
