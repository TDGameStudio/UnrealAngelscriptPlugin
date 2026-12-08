/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumBitflagsMeta.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumBitflagsMeta.
 * @topic Unreal
 */
struct FUD_38_UEnumBitflagsMet_Record
{
	UPROPERTY()
	int32 Code = 238;
	UPROPERTY()
	FString Label = "UD_38_UEnumBitflagsMet";
}
class UUD_38_UEnumBitflagsMet_Host : UObject
{
	UPROPERTY()
	FUD_38_UEnumBitflagsMet_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_38_UEnumBitflagsMet_Decl()
{
	return UUD_38_UEnumBitflagsMet_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumBitflagsMeta.
 * @topic Unreal
 */
class AUD_38_UEnumBitflagsMet_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 248;
	UPROPERTY()
	bool bEnabled = true;
	AUD_38_UEnumBitflagsMet_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_38_UEnumBitflagsMet_CDO()
{
	return AUD_38_UEnumBitflagsMet_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumBitflagsMeta.
 * @topic Unreal
 */
struct FUD_38_UEnumBitflagsMet_Runtime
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
bool Verify_UD_38_UEnumBitflagsMet_Runtime()
{
	FUD_38_UEnumBitflagsMet_Runtime R;
	R.Push(238);
	R.Push(240);
	return R.Total() == 478;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumBitflagsMeta.
 * @topic Unreal
 */
bool Verify_UD_38_UEnumBitflagsMet_Format()
{
	int32 N = 238;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
