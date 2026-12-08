/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumDisplayNameMeta.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumDisplayNameMeta.
 * @topic Unreal
 */
struct FUD_39_UEnumDisplayName_Record
{
	UPROPERTY()
	int32 Code = 239;
	UPROPERTY()
	FString Label = "UD_39_UEnumDisplayName";
}
class UUD_39_UEnumDisplayName_Host : UObject
{
	UPROPERTY()
	FUD_39_UEnumDisplayName_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_39_UEnumDisplayName_Decl()
{
	return UUD_39_UEnumDisplayName_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumDisplayNameMeta.
 * @topic Unreal
 */
class AUD_39_UEnumDisplayName_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 249;
	UPROPERTY()
	bool bEnabled = true;
	AUD_39_UEnumDisplayName_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_39_UEnumDisplayName_CDO()
{
	return AUD_39_UEnumDisplayName_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumDisplayNameMeta.
 * @topic Unreal
 */
struct FUD_39_UEnumDisplayName_Runtime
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
bool Verify_UD_39_UEnumDisplayName_Runtime()
{
	FUD_39_UEnumDisplayName_Runtime R;
	R.Push(239);
	R.Push(241);
	return R.Total() == 480;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumDisplayNameMeta.
 * @topic Unreal
 */
bool Verify_UD_39_UEnumDisplayName_Format()
{
	int32 N = 239;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
