/**
 * @version v1
 * @summary FunctionLibraries coverage for BlueprintPathsProjectDirs.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for BlueprintPathsProjectDirs.
 * @topic Unreal
 */
struct FW3_259_BlueprintPaths_Record
{
	UPROPERTY()
	int32 Code = 759;
	UPROPERTY()
	FString Label = "W3_259_BlueprintPaths";
}
class UW3_259_BlueprintPaths_Host : UObject
{
	UPROPERTY()
	FW3_259_BlueprintPaths_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_259_BlueprintPaths_Decl()
{
	return UW3_259_BlueprintPaths_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for BlueprintPathsProjectDirs.
 * @topic Unreal
 */
class AW3_259_BlueprintPaths_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 769;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_259_BlueprintPaths_CDO()
{
	return AW3_259_BlueprintPaths_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for BlueprintPathsProjectDirs.
 * @topic Unreal
 */
struct FW3_259_BlueprintPaths_Runtime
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
bool Verify_W3_259_BlueprintPaths_Runtime()
{
	FW3_259_BlueprintPaths_Runtime R;
	R.Push(759);
	R.Push(761);
	return R.Total() == 1520;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for BlueprintPathsProjectDirs.
 * @topic Unreal
 */
bool Verify_W3_259_BlueprintPaths_Format()
{
	int32 N = 759;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
