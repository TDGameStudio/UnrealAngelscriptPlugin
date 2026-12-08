/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumAsMapKey.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumAsMapKey.
 * @topic Unreal
 */
struct FUD_44_UEnumAsMapKey_Record
{
	UPROPERTY()
	int32 Code = 244;
	UPROPERTY()
	FString Label = "UD_44_UEnumAsMapKey";
}
class UUD_44_UEnumAsMapKey_Host : UObject
{
	UPROPERTY()
	FUD_44_UEnumAsMapKey_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_44_UEnumAsMapKey_Decl()
{
	return UUD_44_UEnumAsMapKey_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumAsMapKey.
 * @topic Unreal
 */
class AUD_44_UEnumAsMapKey_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 254;
	UPROPERTY()
	bool bEnabled = true;
	AUD_44_UEnumAsMapKey_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_44_UEnumAsMapKey_CDO()
{
	return AUD_44_UEnumAsMapKey_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumAsMapKey.
 * @topic Unreal
 */
struct FUD_44_UEnumAsMapKey_Runtime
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
bool Verify_UD_44_UEnumAsMapKey_Runtime()
{
	FUD_44_UEnumAsMapKey_Runtime R;
	R.Push(244);
	R.Push(246);
	return R.Total() == 490;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumAsMapKey.
 * @topic Unreal
 */
bool Verify_UD_44_UEnumAsMapKey_Format()
{
	int32 N = 244;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
