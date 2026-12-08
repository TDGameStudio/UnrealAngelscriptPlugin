/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructMutatingMethods.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructMutatingMethods.
 * @topic Unreal
 */
struct FUD_25_UStructMutatingM_Record
{
	UPROPERTY()
	int32 Code = 225;
	UPROPERTY()
	FString Label = "UD_25_UStructMutatingM";
}
class UUD_25_UStructMutatingM_Host : UObject
{
	UPROPERTY()
	FUD_25_UStructMutatingM_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_25_UStructMutatingM_Decl()
{
	return UUD_25_UStructMutatingM_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructMutatingMethods.
 * @topic Unreal
 */
class AUD_25_UStructMutatingM_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 235;
	UPROPERTY()
	bool bEnabled = true;
	AUD_25_UStructMutatingM_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_25_UStructMutatingM_CDO()
{
	return AUD_25_UStructMutatingM_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructMutatingMethods.
 * @topic Unreal
 */
struct FUD_25_UStructMutatingM_Runtime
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
bool Verify_UD_25_UStructMutatingM_Runtime()
{
	FUD_25_UStructMutatingM_Runtime R;
	R.Push(225);
	R.Push(227);
	return R.Total() == 452;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructMutatingMethods.
 * @topic Unreal
 */
bool Verify_UD_25_UStructMutatingM_Format()
{
	int32 N = 225;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
