/**
 * @version v1
 * @summary FunctionLibraries coverage for GameplayStaticsActors.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for GameplayStaticsActors.
 * @topic Unreal
 */
struct FW3_243_GameplayStatic_Record
{
	UPROPERTY()
	int32 Code = 743;
	UPROPERTY()
	FString Label = "W3_243_GameplayStatic";
}
class UW3_243_GameplayStatic_Host : UObject
{
	UPROPERTY()
	FW3_243_GameplayStatic_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_243_GameplayStatic_Decl()
{
	return UW3_243_GameplayStatic_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for GameplayStaticsActors.
 * @topic Unreal
 */
class AW3_243_GameplayStatic_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 753;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_243_GameplayStatic_CDO()
{
	return AW3_243_GameplayStatic_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for GameplayStaticsActors.
 * @topic Unreal
 */
struct FW3_243_GameplayStatic_Runtime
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
bool Verify_W3_243_GameplayStatic_Runtime()
{
	FW3_243_GameplayStatic_Runtime R;
	R.Push(743);
	R.Push(745);
	return R.Total() == 1488;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for GameplayStaticsActors.
 * @topic Unreal
 */
bool Verify_W3_243_GameplayStatic_Format()
{
	int32 N = 743;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
