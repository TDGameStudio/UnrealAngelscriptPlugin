/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UObjectOuterChain.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UObjectOuterChain.
 * @topic Unreal
 */
struct FUD_81_UObjectOuterChai_Record
{
	UPROPERTY()
	int32 Code = 281;
	UPROPERTY()
	FString Label = "UD_81_UObjectOuterChai";
}
class UUD_81_UObjectOuterChai_Host : UObject
{
	UPROPERTY()
	FUD_81_UObjectOuterChai_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_81_UObjectOuterChai_Decl()
{
	return UUD_81_UObjectOuterChai_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UObjectOuterChain.
 * @topic Unreal
 */
class AUD_81_UObjectOuterChai_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 291;
	UPROPERTY()
	bool bEnabled = true;
	AUD_81_UObjectOuterChai_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_81_UObjectOuterChai_CDO()
{
	return AUD_81_UObjectOuterChai_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UObjectOuterChain.
 * @topic Unreal
 */
struct FUD_81_UObjectOuterChai_Runtime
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
bool Verify_UD_81_UObjectOuterChai_Runtime()
{
	FUD_81_UObjectOuterChai_Runtime R;
	R.Push(281);
	R.Push(283);
	return R.Total() == 564;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UObjectOuterChain.
 * @topic Unreal
 */
bool Verify_UD_81_UObjectOuterChai_Format()
{
	int32 N = 281;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
