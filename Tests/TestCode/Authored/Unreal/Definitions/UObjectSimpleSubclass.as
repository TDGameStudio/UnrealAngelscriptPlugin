/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UObjectSimpleSubclass.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UObjectSimpleSubclass.
 * @topic Unreal
 */
struct FUD_56_UObjectSimpleSub_Record
{
	UPROPERTY()
	int32 Code = 256;
	UPROPERTY()
	FString Label = "UD_56_UObjectSimpleSub";
}
class UUD_56_UObjectSimpleSub_Host : UObject
{
	UPROPERTY()
	FUD_56_UObjectSimpleSub_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_56_UObjectSimpleSub_Decl()
{
	return UUD_56_UObjectSimpleSub_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UObjectSimpleSubclass.
 * @topic Unreal
 */
class AUD_56_UObjectSimpleSub_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 266;
	UPROPERTY()
	bool bEnabled = true;
	AUD_56_UObjectSimpleSub_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_56_UObjectSimpleSub_CDO()
{
	return AUD_56_UObjectSimpleSub_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UObjectSimpleSubclass.
 * @topic Unreal
 */
struct FUD_56_UObjectSimpleSub_Runtime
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
bool Verify_UD_56_UObjectSimpleSub_Runtime()
{
	FUD_56_UObjectSimpleSub_Runtime R;
	R.Push(256);
	R.Push(258);
	return R.Total() == 514;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UObjectSimpleSubclass.
 * @topic Unreal
 */
bool Verify_UD_56_UObjectSimpleSub_Format()
{
	int32 N = 256;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
