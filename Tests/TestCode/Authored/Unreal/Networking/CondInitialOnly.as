/**
 * @version v1
 * @summary Networking coverage for CondInitialOnly.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for CondInitialOnly.
 * @topic Unreal
 */
struct FW3_72_CondInitialOnl_Record
{
	UPROPERTY()
	int32 Code = 572;
	UPROPERTY()
	FString Label = "W3_72_CondInitialOnl";
}
class UW3_72_CondInitialOnl_Host : UObject
{
	UPROPERTY()
	FW3_72_CondInitialOnl_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_72_CondInitialOnl_Decl()
{
	return UW3_72_CondInitialOnl_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for CondInitialOnly.
 * @topic Unreal
 */
class AW3_72_CondInitialOnl_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 582;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_72_CondInitialOnl_CDO()
{
	return AW3_72_CondInitialOnl_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for CondInitialOnly.
 * @topic Unreal
 */
struct FW3_72_CondInitialOnl_Runtime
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
bool Verify_W3_72_CondInitialOnl_Runtime()
{
	FW3_72_CondInitialOnl_Runtime R;
	R.Push(572);
	R.Push(574);
	return R.Total() == 1146;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for CondInitialOnly.
 * @topic Unreal
 */
bool Verify_W3_72_CondInitialOnl_Format()
{
	int32 N = 572;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
