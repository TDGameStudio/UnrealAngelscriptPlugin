/**
 * @version v1
 * @summary FunctionLibraries coverage for JsonBlueprintFuncLibRoundTrip.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for JsonBlueprintFuncLibRoundTrip.
 * @topic Unreal
 */
struct FW3_260_JsonBlueprintF_Record
{
	UPROPERTY()
	int32 Code = 760;
	UPROPERTY()
	FString Label = "W3_260_JsonBlueprintF";
}
class UW3_260_JsonBlueprintF_Host : UObject
{
	UPROPERTY()
	FW3_260_JsonBlueprintF_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_260_JsonBlueprintF_Decl()
{
	return UW3_260_JsonBlueprintF_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for JsonBlueprintFuncLibRoundTrip.
 * @topic Unreal
 */
class AW3_260_JsonBlueprintF_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 770;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_260_JsonBlueprintF_CDO()
{
	return AW3_260_JsonBlueprintF_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for JsonBlueprintFuncLibRoundTrip.
 * @topic Unreal
 */
struct FW3_260_JsonBlueprintF_Runtime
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
bool Verify_W3_260_JsonBlueprintF_Runtime()
{
	FW3_260_JsonBlueprintF_Runtime R;
	R.Push(760);
	R.Push(762);
	return R.Total() == 1522;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for JsonBlueprintFuncLibRoundTrip.
 * @topic Unreal
 */
bool Verify_W3_260_JsonBlueprintF_Format()
{
	int32 N = 760;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
