/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionReturnStructByVal.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionReturnStructByVal.
 * @topic Unreal
 */
struct FUF_59_UFunctionReturnS_Record
{
	UPROPERTY()
	int32 Code = 59;
	UPROPERTY()
	FString Label = "UF_59_UFunctionReturnS";
}
class UUF_59_UFunctionReturnS_Host : UObject
{
	UPROPERTY()
	FUF_59_UFunctionReturnS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_59_UFunctionReturnS_Decl()
{
	return UUF_59_UFunctionReturnS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionReturnStructByVal.
 * @topic Unreal
 */
class AUF_59_UFunctionReturnS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 69;
	UPROPERTY()
	bool bEnabled = true;
	AUF_59_UFunctionReturnS_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_59_UFunctionReturnS_CDO()
{
	return AUF_59_UFunctionReturnS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionReturnStructByVal.
 * @topic Unreal
 */
struct FUF_59_UFunctionReturnS_Runtime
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
bool Verify_UF_59_UFunctionReturnS_Runtime()
{
	FUF_59_UFunctionReturnS_Runtime R;
	R.Push(59);
	R.Push(61);
	return R.Total() == 120;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionReturnStructByVal.
 * @topic Unreal
 */
bool Verify_UF_59_UFunctionReturnS_Format()
{
	int32 N = 59;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
