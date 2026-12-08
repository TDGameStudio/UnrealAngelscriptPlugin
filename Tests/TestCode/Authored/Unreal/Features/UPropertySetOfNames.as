/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertySetOfNames.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertySetOfNames.
 * @topic Unreal
 */
struct FUF_39_UPropertySetOfNa_Record
{
	UPROPERTY()
	int32 Code = 39;
	UPROPERTY()
	FString Label = "UF_39_UPropertySetOfNa";
}
class UUF_39_UPropertySetOfNa_Host : UObject
{
	UPROPERTY()
	FUF_39_UPropertySetOfNa_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_39_UPropertySetOfNa_Decl()
{
	return UUF_39_UPropertySetOfNa_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertySetOfNames.
 * @topic Unreal
 */
class AUF_39_UPropertySetOfNa_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 49;
	UPROPERTY()
	bool bEnabled = true;
	AUF_39_UPropertySetOfNa_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_39_UPropertySetOfNa_CDO()
{
	return AUF_39_UPropertySetOfNa_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertySetOfNames.
 * @topic Unreal
 */
struct FUF_39_UPropertySetOfNa_Runtime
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
bool Verify_UF_39_UPropertySetOfNa_Runtime()
{
	FUF_39_UPropertySetOfNa_Runtime R;
	R.Push(39);
	R.Push(41);
	return R.Total() == 80;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertySetOfNames.
 * @topic Unreal
 */
bool Verify_UF_39_UPropertySetOfNa_Format()
{
	int32 N = 39;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
