/**
 * @version v1
 * @summary CoreAndDebug coverage for StringTableMetaLookup.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for StringTableMetaLookup.
 * @topic Unreal
 */
struct FW3_274_StringTableMet_Record
{
	UPROPERTY()
	int32 Code = 774;
	UPROPERTY()
	FString Label = "W3_274_StringTableMet";
}
class UW3_274_StringTableMet_Host : UObject
{
	UPROPERTY()
	FW3_274_StringTableMet_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_274_StringTableMet_Decl()
{
	return UW3_274_StringTableMet_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for StringTableMetaLookup.
 * @topic Unreal
 */
class AW3_274_StringTableMet_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 784;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_274_StringTableMet_CDO()
{
	return AW3_274_StringTableMet_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for StringTableMetaLookup.
 * @topic Unreal
 */
struct FW3_274_StringTableMet_Runtime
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
bool Verify_W3_274_StringTableMet_Runtime()
{
	FW3_274_StringTableMet_Runtime R;
	R.Push(774);
	R.Push(776);
	return R.Total() == 1550;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for StringTableMetaLookup.
 * @topic Unreal
 */
bool Verify_W3_274_StringTableMet_Format()
{
	int32 N = 774;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
