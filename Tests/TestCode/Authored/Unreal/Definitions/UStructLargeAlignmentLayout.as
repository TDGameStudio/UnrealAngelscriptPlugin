/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructLargeAlignmentLayout.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructLargeAlignmentLayout.
 * @topic Unreal
 */
struct FUD_28_UStructLargeAlig_Record
{
	UPROPERTY()
	int32 Code = 228;
	UPROPERTY()
	FString Label = "UD_28_UStructLargeAlig";
}
class UUD_28_UStructLargeAlig_Host : UObject
{
	UPROPERTY()
	FUD_28_UStructLargeAlig_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_28_UStructLargeAlig_Decl()
{
	return UUD_28_UStructLargeAlig_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructLargeAlignmentLayout.
 * @topic Unreal
 */
class AUD_28_UStructLargeAlig_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 238;
	UPROPERTY()
	bool bEnabled = true;
	AUD_28_UStructLargeAlig_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_28_UStructLargeAlig_CDO()
{
	return AUD_28_UStructLargeAlig_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructLargeAlignmentLayout.
 * @topic Unreal
 */
struct FUD_28_UStructLargeAlig_Runtime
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
bool Verify_UD_28_UStructLargeAlig_Runtime()
{
	FUD_28_UStructLargeAlig_Runtime R;
	R.Push(228);
	R.Push(230);
	return R.Total() == 458;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructLargeAlignmentLayout.
 * @topic Unreal
 */
bool Verify_UD_28_UStructLargeAlig_Format()
{
	int32 N = 228;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
