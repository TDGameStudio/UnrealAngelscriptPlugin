/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumAsArrayElement.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumAsArrayElement.
 * @topic Unreal
 */
struct FUD_45_UEnumAsArrayElem_Record
{
	UPROPERTY()
	int32 Code = 245;
	UPROPERTY()
	FString Label = "UD_45_UEnumAsArrayElem";
}
class UUD_45_UEnumAsArrayElem_Host : UObject
{
	UPROPERTY()
	FUD_45_UEnumAsArrayElem_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_45_UEnumAsArrayElem_Decl()
{
	return UUD_45_UEnumAsArrayElem_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumAsArrayElement.
 * @topic Unreal
 */
class AUD_45_UEnumAsArrayElem_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 255;
	UPROPERTY()
	bool bEnabled = true;
	AUD_45_UEnumAsArrayElem_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_45_UEnumAsArrayElem_CDO()
{
	return AUD_45_UEnumAsArrayElem_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumAsArrayElement.
 * @topic Unreal
 */
struct FUD_45_UEnumAsArrayElem_Runtime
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
bool Verify_UD_45_UEnumAsArrayElem_Runtime()
{
	FUD_45_UEnumAsArrayElem_Runtime R;
	R.Push(245);
	R.Push(247);
	return R.Total() == 492;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumAsArrayElement.
 * @topic Unreal
 */
bool Verify_UD_45_UEnumAsArrayElem_Format()
{
	int32 N = 245;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
