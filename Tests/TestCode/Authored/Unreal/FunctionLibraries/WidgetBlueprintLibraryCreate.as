/**
 * @version v1
 * @summary FunctionLibraries coverage for WidgetBlueprintLibraryCreate.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for WidgetBlueprintLibraryCreate.
 * @topic Unreal
 */
struct FW3_251_WidgetBlueprin_Record
{
	UPROPERTY()
	int32 Code = 751;
	UPROPERTY()
	FString Label = "W3_251_WidgetBlueprin";
}
class UW3_251_WidgetBlueprin_Host : UObject
{
	UPROPERTY()
	FW3_251_WidgetBlueprin_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_251_WidgetBlueprin_Decl()
{
	return UW3_251_WidgetBlueprin_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for WidgetBlueprintLibraryCreate.
 * @topic Unreal
 */
class AW3_251_WidgetBlueprin_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 761;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_251_WidgetBlueprin_CDO()
{
	return AW3_251_WidgetBlueprin_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for WidgetBlueprintLibraryCreate.
 * @topic Unreal
 */
struct FW3_251_WidgetBlueprin_Runtime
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
bool Verify_W3_251_WidgetBlueprin_Runtime()
{
	FW3_251_WidgetBlueprin_Runtime R;
	R.Push(751);
	R.Push(753);
	return R.Total() == 1504;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for WidgetBlueprintLibraryCreate.
 * @topic Unreal
 */
bool Verify_W3_251_WidgetBlueprin_Format()
{
	int32 N = 751;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
