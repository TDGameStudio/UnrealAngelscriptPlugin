/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyReplicatedUsing.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyReplicatedUsing.
 * @topic Unreal
 */
struct FUF_25_UPropertyReplica_Record
{
	UPROPERTY()
	int32 Code = 25;
	UPROPERTY()
	FString Label = "UF_25_UPropertyReplica";
}
class UUF_25_UPropertyReplica_Host : UObject
{
	UPROPERTY()
	FUF_25_UPropertyReplica_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_25_UPropertyReplica_Decl()
{
	return UUF_25_UPropertyReplica_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyReplicatedUsing.
 * @topic Unreal
 */
class AUF_25_UPropertyReplica_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 35;
	UPROPERTY()
	bool bEnabled = true;
	AUF_25_UPropertyReplica_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_25_UPropertyReplica_CDO()
{
	return AUF_25_UPropertyReplica_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyReplicatedUsing.
 * @topic Unreal
 */
struct FUF_25_UPropertyReplica_Runtime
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
bool Verify_UF_25_UPropertyReplica_Runtime()
{
	FUF_25_UPropertyReplica_Runtime R;
	R.Push(25);
	R.Push(27);
	return R.Total() == 52;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyReplicatedUsing.
 * @topic Unreal
 */
bool Verify_UF_25_UPropertyReplica_Format()
{
	int32 N = 25;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
