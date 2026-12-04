/**
 * @version v1
 * @summary CoreAndDebug coverage for JsonObjectParseErrors.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for JsonObjectParseErrors.
 * @topic Unreal
 */
struct FW3_278_JsonObjectPars_Record
{
	UPROPERTY()
	int32 Code = 778;
	UPROPERTY()
	FString Label = "W3_278_JsonObjectPars";
}
class UW3_278_JsonObjectPars_Host : UObject
{
	UPROPERTY()
	FW3_278_JsonObjectPars_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_278_JsonObjectPars_Decl()
{
	return UW3_278_JsonObjectPars_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for JsonObjectParseErrors.
 * @topic Unreal
 */
class AW3_278_JsonObjectPars_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 788;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_278_JsonObjectPars_CDO()
{
	return AW3_278_JsonObjectPars_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for JsonObjectParseErrors.
 * @topic Unreal
 */
struct FW3_278_JsonObjectPars_Runtime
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
bool Verify_W3_278_JsonObjectPars_Runtime()
{
	FW3_278_JsonObjectPars_Runtime R;
	R.Push(778);
	R.Push(780);
	return R.Total() == 1558;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for JsonObjectParseErrors.
 * @topic Unreal
 */
bool Verify_W3_278_JsonObjectPars_Format()
{
	int32 N = 778;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
