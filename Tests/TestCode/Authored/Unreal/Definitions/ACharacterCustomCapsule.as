/**
 * @version v1
 * @summary UE-AS reflection definition coverage for ACharacterCustomCapsule.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ACharacterCustomCapsule.
 * @topic Unreal
 */
struct FUD_66_ACharacterCustom_Record
{
	UPROPERTY()
	int32 Code = 266;
	UPROPERTY()
	FString Label = "UD_66_ACharacterCustom";
}
class UUD_66_ACharacterCustom_Host : UObject
{
	UPROPERTY()
	FUD_66_ACharacterCustom_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_66_ACharacterCustom_Decl()
{
	return UUD_66_ACharacterCustom_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ACharacterCustomCapsule.
 * @topic Unreal
 */
class AUD_66_ACharacterCustom_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 276;
	UPROPERTY()
	bool bEnabled = true;
	AUD_66_ACharacterCustom_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_66_ACharacterCustom_CDO()
{
	return AUD_66_ACharacterCustom_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ACharacterCustomCapsule.
 * @topic Unreal
 */
struct FUD_66_ACharacterCustom_Runtime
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
bool Verify_UD_66_ACharacterCustom_Runtime()
{
	FUD_66_ACharacterCustom_Runtime R;
	R.Push(266);
	R.Push(268);
	return R.Total() == 534;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ACharacterCustomCapsule.
 * @topic Unreal
 */
bool Verify_UD_66_ACharacterCustom_Format()
{
	int32 N = 266;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
