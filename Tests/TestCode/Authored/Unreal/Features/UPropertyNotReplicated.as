/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyNotReplicated.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyNotReplicated.
 * @topic Unreal
 */
struct FUF_26_UPropertyNotRepl_Record
{
	UPROPERTY()
	int32 Code = 26;
	UPROPERTY()
	FString Label = "UF_26_UPropertyNotRepl";
}
class UUF_26_UPropertyNotRepl_Host : UObject
{
	UPROPERTY()
	FUF_26_UPropertyNotRepl_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_26_UPropertyNotRepl_Decl()
{
	return UUF_26_UPropertyNotRepl_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyNotReplicated.
 * @topic Unreal
 */
class AUF_26_UPropertyNotRepl_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 36;
	UPROPERTY()
	bool bEnabled = true;
	AUF_26_UPropertyNotRepl_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_26_UPropertyNotRepl_CDO()
{
	return AUF_26_UPropertyNotRepl_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyNotReplicated.
 * @topic Unreal
 */
struct FUF_26_UPropertyNotRepl_Runtime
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
bool Verify_UF_26_UPropertyNotRepl_Runtime()
{
	FUF_26_UPropertyNotRepl_Runtime R;
	R.Push(26);
	R.Push(28);
	return R.Total() == 54;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyNotReplicated.
 * @topic Unreal
 */
bool Verify_UF_26_UPropertyNotRepl_Format()
{
	int32 N = 26;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
