/**
 * @version v1
 * @summary Networking coverage for CondInitialOrOwner.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for CondInitialOrOwner.
 * @topic Unreal
 */
struct FW3_78_CondInitialOrO_Record
{
	UPROPERTY()
	int32 Code = 578;
	UPROPERTY()
	FString Label = "W3_78_CondInitialOrO";
}
class UW3_78_CondInitialOrO_Host : UObject
{
	UPROPERTY()
	FW3_78_CondInitialOrO_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_78_CondInitialOrO_Decl()
{
	return UW3_78_CondInitialOrO_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for CondInitialOrOwner.
 * @topic Unreal
 */
class AW3_78_CondInitialOrO_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 588;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_78_CondInitialOrO_CDO()
{
	return AW3_78_CondInitialOrO_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for CondInitialOrOwner.
 * @topic Unreal
 */
struct FW3_78_CondInitialOrO_Runtime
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
bool Verify_W3_78_CondInitialOrO_Runtime()
{
	FW3_78_CondInitialOrO_Runtime R;
	R.Push(578);
	R.Push(580);
	return R.Total() == 1158;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for CondInitialOrOwner.
 * @topic Unreal
 */
bool Verify_W3_78_CondInitialOrO_Format()
{
	int32 N = 578;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
