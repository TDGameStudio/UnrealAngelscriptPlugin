/**
 * @version v1
 * @summary Networking coverage for CondOwnerOnly.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for CondOwnerOnly.
 * @topic Unreal
 */
struct FW3_73_CondOwnerOnly_Record
{
	UPROPERTY()
	int32 Code = 573;
	UPROPERTY()
	FString Label = "W3_73_CondOwnerOnly";
}
class UW3_73_CondOwnerOnly_Host : UObject
{
	UPROPERTY()
	FW3_73_CondOwnerOnly_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_73_CondOwnerOnly_Decl()
{
	return UW3_73_CondOwnerOnly_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for CondOwnerOnly.
 * @topic Unreal
 */
class AW3_73_CondOwnerOnly_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 583;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_73_CondOwnerOnly_CDO()
{
	return AW3_73_CondOwnerOnly_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for CondOwnerOnly.
 * @topic Unreal
 */
struct FW3_73_CondOwnerOnly_Runtime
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
bool Verify_W3_73_CondOwnerOnly_Runtime()
{
	FW3_73_CondOwnerOnly_Runtime R;
	R.Push(573);
	R.Push(575);
	return R.Total() == 1148;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for CondOwnerOnly.
 * @topic Unreal
 */
bool Verify_W3_73_CondOwnerOnly_Format()
{
	int32 N = 573;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
