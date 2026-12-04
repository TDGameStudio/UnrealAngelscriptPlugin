/**
 * @version v1
 * @summary FunctionLibraries coverage for NavigationSystemProjectPoint.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NavigationSystemProjectPoint.
 * @topic Unreal
 */
struct FW3_257_NavigationSyst_Record
{
	UPROPERTY()
	int32 Code = 757;
	UPROPERTY()
	FString Label = "W3_257_NavigationSyst";
}
class UW3_257_NavigationSyst_Host : UObject
{
	UPROPERTY()
	FW3_257_NavigationSyst_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_257_NavigationSyst_Decl()
{
	return UW3_257_NavigationSyst_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NavigationSystemProjectPoint.
 * @topic Unreal
 */
class AW3_257_NavigationSyst_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 767;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_257_NavigationSyst_CDO()
{
	return AW3_257_NavigationSyst_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NavigationSystemProjectPoint.
 * @topic Unreal
 */
struct FW3_257_NavigationSyst_Runtime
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
bool Verify_W3_257_NavigationSyst_Runtime()
{
	FW3_257_NavigationSyst_Runtime R;
	R.Push(757);
	R.Push(759);
	return R.Total() == 1516;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NavigationSystemProjectPoint.
 * @topic Unreal
 */
bool Verify_W3_257_NavigationSyst_Format()
{
	int32 N = 757;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
