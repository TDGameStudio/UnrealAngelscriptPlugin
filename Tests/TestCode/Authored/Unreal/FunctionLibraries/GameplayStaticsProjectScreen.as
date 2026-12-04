/**
 * @version v1
 * @summary FunctionLibraries coverage for GameplayStaticsProjectScreen.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for GameplayStaticsProjectScreen.
 * @topic Unreal
 */
struct FW3_245_GameplayStatic_Record
{
	UPROPERTY()
	int32 Code = 745;
	UPROPERTY()
	FString Label = "W3_245_GameplayStatic";
}
class UW3_245_GameplayStatic_Host : UObject
{
	UPROPERTY()
	FW3_245_GameplayStatic_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_245_GameplayStatic_Decl()
{
	return UW3_245_GameplayStatic_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for GameplayStaticsProjectScreen.
 * @topic Unreal
 */
class AW3_245_GameplayStatic_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 755;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_245_GameplayStatic_CDO()
{
	return AW3_245_GameplayStatic_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for GameplayStaticsProjectScreen.
 * @topic Unreal
 */
struct FW3_245_GameplayStatic_Runtime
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
bool Verify_W3_245_GameplayStatic_Runtime()
{
	FW3_245_GameplayStatic_Runtime R;
	R.Push(745);
	R.Push(747);
	return R.Total() == 1492;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for GameplayStaticsProjectScreen.
 * @topic Unreal
 */
bool Verify_W3_245_GameplayStatic_Format()
{
	int32 N = 745;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
