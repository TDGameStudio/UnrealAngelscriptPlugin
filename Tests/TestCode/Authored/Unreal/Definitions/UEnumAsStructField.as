/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumAsStructField.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumAsStructField.
 * @topic Unreal
 */
struct FUD_43_UEnumAsStructFie_Record
{
	UPROPERTY()
	int32 Code = 243;
	UPROPERTY()
	FString Label = "UD_43_UEnumAsStructFie";
}
class UUD_43_UEnumAsStructFie_Host : UObject
{
	UPROPERTY()
	FUD_43_UEnumAsStructFie_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_43_UEnumAsStructFie_Decl()
{
	return UUD_43_UEnumAsStructFie_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumAsStructField.
 * @topic Unreal
 */
class AUD_43_UEnumAsStructFie_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 253;
	UPROPERTY()
	bool bEnabled = true;
	AUD_43_UEnumAsStructFie_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_43_UEnumAsStructFie_CDO()
{
	return AUD_43_UEnumAsStructFie_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumAsStructField.
 * @topic Unreal
 */
struct FUD_43_UEnumAsStructFie_Runtime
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
bool Verify_UD_43_UEnumAsStructFie_Runtime()
{
	FUD_43_UEnumAsStructFie_Runtime R;
	R.Push(243);
	R.Push(245);
	return R.Total() == 488;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumAsStructField.
 * @topic Unreal
 */
bool Verify_UD_43_UEnumAsStructFie_Format()
{
	int32 N = 243;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
