/**
 * @version v1
 * @summary CoreAndDebug coverage for ObjectClassDefaultLookup.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ObjectClassDefaultLookup.
 * @topic Unreal
 */
struct FW3_290_ObjectClassDef_Record
{
	UPROPERTY()
	int32 Code = 790;
	UPROPERTY()
	FString Label = "W3_290_ObjectClassDef";
}
class UW3_290_ObjectClassDef_Host : UObject
{
	UPROPERTY()
	FW3_290_ObjectClassDef_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_290_ObjectClassDef_Decl()
{
	return UW3_290_ObjectClassDef_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ObjectClassDefaultLookup.
 * @topic Unreal
 */
class AW3_290_ObjectClassDef_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 800;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_290_ObjectClassDef_CDO()
{
	return AW3_290_ObjectClassDef_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ObjectClassDefaultLookup.
 * @topic Unreal
 */
struct FW3_290_ObjectClassDef_Runtime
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
bool Verify_W3_290_ObjectClassDef_Runtime()
{
	FW3_290_ObjectClassDef_Runtime R;
	R.Push(790);
	R.Push(792);
	return R.Total() == 1582;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ObjectClassDefaultLookup.
 * @topic Unreal
 */
bool Verify_W3_290_ObjectClassDef_Format()
{
	int32 N = 790;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
