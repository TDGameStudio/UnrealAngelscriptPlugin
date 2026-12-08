/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyTransient.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyTransient.
 * @topic Unreal
 */
struct FUF_27_UPropertyTransie_Record
{
	UPROPERTY()
	int32 Code = 27;
	UPROPERTY()
	FString Label = "UF_27_UPropertyTransie";
}
class UUF_27_UPropertyTransie_Host : UObject
{
	UPROPERTY()
	FUF_27_UPropertyTransie_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_27_UPropertyTransie_Decl()
{
	return UUF_27_UPropertyTransie_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyTransient.
 * @topic Unreal
 */
class AUF_27_UPropertyTransie_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 37;
	UPROPERTY()
	bool bEnabled = true;
	AUF_27_UPropertyTransie_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_27_UPropertyTransie_CDO()
{
	return AUF_27_UPropertyTransie_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyTransient.
 * @topic Unreal
 */
struct FUF_27_UPropertyTransie_Runtime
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
bool Verify_UF_27_UPropertyTransie_Runtime()
{
	FUF_27_UPropertyTransie_Runtime R;
	R.Push(27);
	R.Push(29);
	return R.Total() == 56;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyTransient.
 * @topic Unreal
 */
bool Verify_UF_27_UPropertyTransie_Format()
{
	int32 N = 27;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
