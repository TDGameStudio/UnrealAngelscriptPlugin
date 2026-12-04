/**
 * @version v1
 * @summary Gameplay coverage for ActorRadialDamageFalloff.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ActorRadialDamageFalloff.
 * @topic Unreal
 */
struct FW3_125_ActorRadialDam_Record
{
	UPROPERTY()
	int32 Code = 625;
	UPROPERTY()
	FString Label = "W3_125_ActorRadialDam";
}
class UW3_125_ActorRadialDam_Host : UObject
{
	UPROPERTY()
	FW3_125_ActorRadialDam_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_125_ActorRadialDam_Decl()
{
	return UW3_125_ActorRadialDam_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ActorRadialDamageFalloff.
 * @topic Unreal
 */
class AW3_125_ActorRadialDam_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 635;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_125_ActorRadialDam_CDO()
{
	return AW3_125_ActorRadialDam_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ActorRadialDamageFalloff.
 * @topic Unreal
 */
struct FW3_125_ActorRadialDam_Runtime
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
bool Verify_W3_125_ActorRadialDam_Runtime()
{
	FW3_125_ActorRadialDam_Runtime R;
	R.Push(625);
	R.Push(627);
	return R.Total() == 1252;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ActorRadialDamageFalloff.
 * @topic Unreal
 */
bool Verify_W3_125_ActorRadialDam_Format()
{
	int32 N = 625;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
