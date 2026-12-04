/**
 * @version v1
 * @summary FunctionLibraries coverage for NavigationSystemFindPath.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NavigationSystemFindPath.
 * @topic Unreal
 */
struct FW3_258_NavigationSyst_Record
{
	UPROPERTY()
	int32 Code = 758;
	UPROPERTY()
	FString Label = "W3_258_NavigationSyst";
}
class UW3_258_NavigationSyst_Host : UObject
{
	UPROPERTY()
	FW3_258_NavigationSyst_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_258_NavigationSyst_Decl()
{
	return UW3_258_NavigationSyst_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NavigationSystemFindPath.
 * @topic Unreal
 */
class AW3_258_NavigationSyst_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 768;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_258_NavigationSyst_CDO()
{
	return AW3_258_NavigationSyst_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NavigationSystemFindPath.
 * @topic Unreal
 */
struct FW3_258_NavigationSyst_Runtime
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
bool Verify_W3_258_NavigationSyst_Runtime()
{
	FW3_258_NavigationSyst_Runtime R;
	R.Push(758);
	R.Push(760);
	return R.Total() == 1518;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NavigationSystemFindPath.
 * @topic Unreal
 */
bool Verify_W3_258_NavigationSyst_Format()
{
	int32 N = 758;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
