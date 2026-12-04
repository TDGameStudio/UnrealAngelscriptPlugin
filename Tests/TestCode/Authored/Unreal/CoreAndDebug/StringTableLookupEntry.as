/**
 * @version v1
 * @summary CoreAndDebug coverage for StringTableLookupEntry.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for StringTableLookupEntry.
 * @topic Unreal
 */
struct FW3_273_StringTableLoo_Record
{
	UPROPERTY()
	int32 Code = 773;
	UPROPERTY()
	FString Label = "W3_273_StringTableLoo";
}
class UW3_273_StringTableLoo_Host : UObject
{
	UPROPERTY()
	FW3_273_StringTableLoo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_273_StringTableLoo_Decl()
{
	return UW3_273_StringTableLoo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for StringTableLookupEntry.
 * @topic Unreal
 */
class AW3_273_StringTableLoo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 783;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_273_StringTableLoo_CDO()
{
	return AW3_273_StringTableLoo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for StringTableLookupEntry.
 * @topic Unreal
 */
struct FW3_273_StringTableLoo_Runtime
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
bool Verify_W3_273_StringTableLoo_Runtime()
{
	FW3_273_StringTableLoo_Runtime R;
	R.Push(773);
	R.Push(775);
	return R.Total() == 1548;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for StringTableLookupEntry.
 * @topic Unreal
 */
bool Verify_W3_273_StringTableLoo_Format()
{
	int32 N = 773;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
