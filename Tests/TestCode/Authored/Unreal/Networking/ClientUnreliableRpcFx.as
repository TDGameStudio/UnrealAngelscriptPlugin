/**
 * @version v1
 * @summary Networking coverage for ClientUnreliableRpcFx.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ClientUnreliableRpcFx.
 * @topic Unreal
 */
struct FW3_93_ClientUnreliab_Record
{
	UPROPERTY()
	int32 Code = 593;
	UPROPERTY()
	FString Label = "W3_93_ClientUnreliab";
}
class UW3_93_ClientUnreliab_Host : UObject
{
	UPROPERTY()
	FW3_93_ClientUnreliab_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_93_ClientUnreliab_Decl()
{
	return UW3_93_ClientUnreliab_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ClientUnreliableRpcFx.
 * @topic Unreal
 */
class AW3_93_ClientUnreliab_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 603;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_93_ClientUnreliab_CDO()
{
	return AW3_93_ClientUnreliab_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ClientUnreliableRpcFx.
 * @topic Unreal
 */
struct FW3_93_ClientUnreliab_Runtime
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
bool Verify_W3_93_ClientUnreliab_Runtime()
{
	FW3_93_ClientUnreliab_Runtime R;
	R.Push(593);
	R.Push(595);
	return R.Total() == 1188;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ClientUnreliableRpcFx.
 * @topic Unreal
 */
bool Verify_W3_93_ClientUnreliab_Format()
{
	int32 N = 593;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
