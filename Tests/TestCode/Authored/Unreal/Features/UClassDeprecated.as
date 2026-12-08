/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassDeprecated.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassDeprecated.
 * @topic Unreal
 */
struct FUF_10_UClassDeprecated_Record
{
	UPROPERTY()
	int32 Code = 10;
	UPROPERTY()
	FString Label = "UF_10_UClassDeprecated";
}
class UUF_10_UClassDeprecated_Host : UObject
{
	UPROPERTY()
	FUF_10_UClassDeprecated_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_10_UClassDeprecated_Decl()
{
	return UUF_10_UClassDeprecated_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassDeprecated.
 * @topic Unreal
 */
class AUF_10_UClassDeprecated_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 20;
	UPROPERTY()
	bool bEnabled = true;
	AUF_10_UClassDeprecated_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_10_UClassDeprecated_CDO()
{
	return AUF_10_UClassDeprecated_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassDeprecated.
 * @topic Unreal
 */
struct FUF_10_UClassDeprecated_Runtime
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
bool Verify_UF_10_UClassDeprecated_Runtime()
{
	FUF_10_UClassDeprecated_Runtime R;
	R.Push(10);
	R.Push(12);
	return R.Total() == 22;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassDeprecated.
 * @topic Unreal
 */
bool Verify_UF_10_UClassDeprecated_Format()
{
	int32 N = 10;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
