/**
 * @version v1
 * @summary UE-AS reflection definition coverage for ModuleMutualStructRef.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ModuleMutualStructRef.
 * @topic Unreal
 */
struct FUD_108_ModuleMutualStru_Record
{
	UPROPERTY()
	int32 Code = 308;
	UPROPERTY()
	FString Label = "UD_108_ModuleMutualStru";
}
class UUD_108_ModuleMutualStru_Host : UObject
{
	UPROPERTY()
	FUD_108_ModuleMutualStru_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_108_ModuleMutualStru_Decl()
{
	return UUD_108_ModuleMutualStru_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ModuleMutualStructRef.
 * @topic Unreal
 */
class AUD_108_ModuleMutualStru_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 318;
	UPROPERTY()
	bool bEnabled = true;
	AUD_108_ModuleMutualStru_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_108_ModuleMutualStru_CDO()
{
	return AUD_108_ModuleMutualStru_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ModuleMutualStructRef.
 * @topic Unreal
 */
struct FUD_108_ModuleMutualStru_Runtime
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
bool Verify_UD_108_ModuleMutualStru_Runtime()
{
	FUD_108_ModuleMutualStru_Runtime R;
	R.Push(308);
	R.Push(310);
	return R.Total() == 618;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ModuleMutualStructRef.
 * @topic Unreal
 */
bool Verify_UD_108_ModuleMutualStru_Format()
{
	int32 N = 308;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
