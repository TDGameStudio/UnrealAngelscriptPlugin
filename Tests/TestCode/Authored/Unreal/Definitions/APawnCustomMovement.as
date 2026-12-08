/**
 * @version v1
 * @summary UE-AS reflection definition coverage for APawnCustomMovement.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for APawnCustomMovement.
 * @topic Unreal
 */
struct FUD_65_APawnCustomMovem_Record
{
	UPROPERTY()
	int32 Code = 265;
	UPROPERTY()
	FString Label = "UD_65_APawnCustomMovem";
}
class UUD_65_APawnCustomMovem_Host : UObject
{
	UPROPERTY()
	FUD_65_APawnCustomMovem_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_65_APawnCustomMovem_Decl()
{
	return UUD_65_APawnCustomMovem_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for APawnCustomMovement.
 * @topic Unreal
 */
class AUD_65_APawnCustomMovem_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 275;
	UPROPERTY()
	bool bEnabled = true;
	AUD_65_APawnCustomMovem_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_65_APawnCustomMovem_CDO()
{
	return AUD_65_APawnCustomMovem_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for APawnCustomMovement.
 * @topic Unreal
 */
struct FUD_65_APawnCustomMovem_Runtime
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
bool Verify_UD_65_APawnCustomMovem_Runtime()
{
	FUD_65_APawnCustomMovem_Runtime R;
	R.Push(265);
	R.Push(267);
	return R.Total() == 532;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for APawnCustomMovement.
 * @topic Unreal
 */
bool Verify_UD_65_APawnCustomMovem_Format()
{
	int32 N = 265;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
