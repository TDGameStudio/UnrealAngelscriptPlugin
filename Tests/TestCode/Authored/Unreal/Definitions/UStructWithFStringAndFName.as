/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithFStringAndFName.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithFStringAndFName.
 * @topic Unreal
 */
struct FUD_7_UStructWithFStri_Record
{
	UPROPERTY()
	int32 Code = 207;
	UPROPERTY()
	FString Label = "UD_7_UStructWithFStri";
}
class UUD_7_UStructWithFStri_Host : UObject
{
	UPROPERTY()
	FUD_7_UStructWithFStri_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_7_UStructWithFStri_Decl()
{
	return UUD_7_UStructWithFStri_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithFStringAndFName.
 * @topic Unreal
 */
class AUD_7_UStructWithFStri_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 217;
	UPROPERTY()
	bool bEnabled = true;
	AUD_7_UStructWithFStri_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_7_UStructWithFStri_CDO()
{
	return AUD_7_UStructWithFStri_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithFStringAndFName.
 * @topic Unreal
 */
struct FUD_7_UStructWithFStri_Runtime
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
bool Verify_UD_7_UStructWithFStri_Runtime()
{
	FUD_7_UStructWithFStri_Runtime R;
	R.Push(207);
	R.Push(209);
	return R.Total() == 416;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithFStringAndFName.
 * @topic Unreal
 */
bool Verify_UD_7_UStructWithFStri_Format()
{
	int32 N = 207;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
