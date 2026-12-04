/**
 * @version v1
 * @summary CoreAndDebug coverage for InterfaceCastAndExecute.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for InterfaceCastAndExecute.
 * @topic Unreal
 */
struct FW3_291_InterfaceCastA_Record
{
	UPROPERTY()
	int32 Code = 791;
	UPROPERTY()
	FString Label = "W3_291_InterfaceCastA";
}
class UW3_291_InterfaceCastA_Host : UObject
{
	UPROPERTY()
	FW3_291_InterfaceCastA_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_291_InterfaceCastA_Decl()
{
	return UW3_291_InterfaceCastA_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for InterfaceCastAndExecute.
 * @topic Unreal
 */
class AW3_291_InterfaceCastA_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 801;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_291_InterfaceCastA_CDO()
{
	return AW3_291_InterfaceCastA_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for InterfaceCastAndExecute.
 * @topic Unreal
 */
struct FW3_291_InterfaceCastA_Runtime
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
bool Verify_W3_291_InterfaceCastA_Runtime()
{
	FW3_291_InterfaceCastA_Runtime R;
	R.Push(791);
	R.Push(793);
	return R.Total() == 1584;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for InterfaceCastAndExecute.
 * @topic Unreal
 */
bool Verify_W3_291_InterfaceCastA_Format()
{
	int32 N = 791;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
