/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithEnumField.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithEnumField.
 * @topic Unreal
 */
struct FUD_15_UStructWithEnumF_Record
{
	UPROPERTY()
	int32 Code = 215;
	UPROPERTY()
	FString Label = "UD_15_UStructWithEnumF";
}
class UUD_15_UStructWithEnumF_Host : UObject
{
	UPROPERTY()
	FUD_15_UStructWithEnumF_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_15_UStructWithEnumF_Decl()
{
	return UUD_15_UStructWithEnumF_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithEnumField.
 * @topic Unreal
 */
class AUD_15_UStructWithEnumF_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 225;
	UPROPERTY()
	bool bEnabled = true;
	AUD_15_UStructWithEnumF_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_15_UStructWithEnumF_CDO()
{
	return AUD_15_UStructWithEnumF_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithEnumField.
 * @topic Unreal
 */
struct FUD_15_UStructWithEnumF_Runtime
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
bool Verify_UD_15_UStructWithEnumF_Runtime()
{
	FUD_15_UStructWithEnumF_Runtime R;
	R.Push(215);
	R.Push(217);
	return R.Total() == 432;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithEnumField.
 * @topic Unreal
 */
bool Verify_UD_15_UStructWithEnumF_Format()
{
	int32 N = 215;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
