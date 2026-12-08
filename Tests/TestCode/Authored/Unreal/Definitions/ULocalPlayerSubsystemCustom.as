/**
 * @version v1
 * @summary UE-AS reflection definition coverage for ULocalPlayerSubsystemCustom.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ULocalPlayerSubsystemCustom.
 * @topic Unreal
 */
struct FUD_78_ULocalPlayerSubs_Record
{
	UPROPERTY()
	int32 Code = 278;
	UPROPERTY()
	FString Label = "UD_78_ULocalPlayerSubs";
}
class UUD_78_ULocalPlayerSubs_Host : UObject
{
	UPROPERTY()
	FUD_78_ULocalPlayerSubs_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_78_ULocalPlayerSubs_Decl()
{
	return UUD_78_ULocalPlayerSubs_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ULocalPlayerSubsystemCustom.
 * @topic Unreal
 */
class AUD_78_ULocalPlayerSubs_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 288;
	UPROPERTY()
	bool bEnabled = true;
	AUD_78_ULocalPlayerSubs_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_78_ULocalPlayerSubs_CDO()
{
	return AUD_78_ULocalPlayerSubs_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ULocalPlayerSubsystemCustom.
 * @topic Unreal
 */
struct FUD_78_ULocalPlayerSubs_Runtime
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
bool Verify_UD_78_ULocalPlayerSubs_Runtime()
{
	FUD_78_ULocalPlayerSubs_Runtime R;
	R.Push(278);
	R.Push(280);
	return R.Total() == 558;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ULocalPlayerSubsystemCustom.
 * @topic Unreal
 */
bool Verify_UD_78_ULocalPlayerSubs_Format()
{
	int32 N = 278;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
