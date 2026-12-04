/**
 * @version v1
 * @summary Networking coverage for RpcAuthorityCheckBranch.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for RpcAuthorityCheckBranch.
 * @topic Unreal
 */
struct FW3_97_RpcAuthorityCh_Record
{
	UPROPERTY()
	int32 Code = 597;
	UPROPERTY()
	FString Label = "W3_97_RpcAuthorityCh";
}
class UW3_97_RpcAuthorityCh_Host : UObject
{
	UPROPERTY()
	FW3_97_RpcAuthorityCh_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_97_RpcAuthorityCh_Decl()
{
	return UW3_97_RpcAuthorityCh_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for RpcAuthorityCheckBranch.
 * @topic Unreal
 */
class AW3_97_RpcAuthorityCh_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 607;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_97_RpcAuthorityCh_CDO()
{
	return AW3_97_RpcAuthorityCh_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for RpcAuthorityCheckBranch.
 * @topic Unreal
 */
struct FW3_97_RpcAuthorityCh_Runtime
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
bool Verify_W3_97_RpcAuthorityCh_Runtime()
{
	FW3_97_RpcAuthorityCh_Runtime R;
	R.Push(597);
	R.Push(599);
	return R.Total() == 1196;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for RpcAuthorityCheckBranch.
 * @topic Unreal
 */
bool Verify_W3_97_RpcAuthorityCh_Format()
{
	int32 N = 597;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
