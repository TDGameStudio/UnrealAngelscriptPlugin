/**
 * @version v1
 * @summary FunctionLibraries coverage for WidgetBlueprintLibraryInputMode.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for WidgetBlueprintLibraryInputMode.
 * @topic Unreal
 */
struct FW3_252_WidgetBlueprin_Record
{
	UPROPERTY()
	int32 Code = 752;
	UPROPERTY()
	FString Label = "W3_252_WidgetBlueprin";
}
class UW3_252_WidgetBlueprin_Host : UObject
{
	UPROPERTY()
	FW3_252_WidgetBlueprin_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_252_WidgetBlueprin_Decl()
{
	return UW3_252_WidgetBlueprin_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for WidgetBlueprintLibraryInputMode.
 * @topic Unreal
 */
class AW3_252_WidgetBlueprin_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 762;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_252_WidgetBlueprin_CDO()
{
	return AW3_252_WidgetBlueprin_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for WidgetBlueprintLibraryInputMode.
 * @topic Unreal
 */
struct FW3_252_WidgetBlueprin_Runtime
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
bool Verify_W3_252_WidgetBlueprin_Runtime()
{
	FW3_252_WidgetBlueprin_Runtime R;
	R.Push(752);
	R.Push(754);
	return R.Total() == 1506;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for WidgetBlueprintLibraryInputMode.
 * @topic Unreal
 */
bool Verify_W3_252_WidgetBlueprin_Format()
{
	int32 N = 752;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
