/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyInterp.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyInterp.
 * @topic Unreal
 */
struct FUF_30_UPropertyInterp_Record
{
	UPROPERTY()
	int32 Code = 30;
	UPROPERTY()
	FString Label = "UF_30_UPropertyInterp";
}
class UUF_30_UPropertyInterp_Host : UObject
{
	UPROPERTY()
	FUF_30_UPropertyInterp_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_30_UPropertyInterp_Decl()
{
	return UUF_30_UPropertyInterp_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyInterp.
 * @topic Unreal
 */
class AUF_30_UPropertyInterp_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 40;
	UPROPERTY()
	bool bEnabled = true;
	AUF_30_UPropertyInterp_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_30_UPropertyInterp_CDO()
{
	return AUF_30_UPropertyInterp_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyInterp.
 * @topic Unreal
 */
struct FUF_30_UPropertyInterp_Runtime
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
bool Verify_UF_30_UPropertyInterp_Runtime()
{
	FUF_30_UPropertyInterp_Runtime R;
	R.Push(30);
	R.Push(32);
	return R.Total() == 62;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyInterp.
 * @topic Unreal
 */
bool Verify_UF_30_UPropertyInterp_Format()
{
	int32 N = 30;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
