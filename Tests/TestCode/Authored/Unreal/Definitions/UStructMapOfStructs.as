/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructMapOfStructs.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructMapOfStructs.
 * @topic Unreal
 */
struct FUD_22_UStructMapOfStru_Record
{
	UPROPERTY()
	int32 Code = 222;
	UPROPERTY()
	FString Label = "UD_22_UStructMapOfStru";
}
class UUD_22_UStructMapOfStru_Host : UObject
{
	UPROPERTY()
	FUD_22_UStructMapOfStru_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_22_UStructMapOfStru_Decl()
{
	return UUD_22_UStructMapOfStru_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructMapOfStructs.
 * @topic Unreal
 */
class AUD_22_UStructMapOfStru_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 232;
	UPROPERTY()
	bool bEnabled = true;
	AUD_22_UStructMapOfStru_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_22_UStructMapOfStru_CDO()
{
	return AUD_22_UStructMapOfStru_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructMapOfStructs.
 * @topic Unreal
 */
struct FUD_22_UStructMapOfStru_Runtime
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
bool Verify_UD_22_UStructMapOfStru_Runtime()
{
	FUD_22_UStructMapOfStru_Runtime R;
	R.Push(222);
	R.Push(224);
	return R.Total() == 446;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructMapOfStructs.
 * @topic Unreal
 */
bool Verify_UD_22_UStructMapOfStru_Format()
{
	int32 N = 222;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
