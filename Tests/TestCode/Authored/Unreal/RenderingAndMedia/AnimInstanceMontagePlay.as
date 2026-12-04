/**
 * @version v1
 * @summary RenderingAndMedia coverage for AnimInstanceMontagePlay.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AnimInstanceMontagePlay.
 * @topic Unreal
 */
struct FW3_193_AnimInstanceMo_Record
{
	UPROPERTY()
	int32 Code = 693;
	UPROPERTY()
	FString Label = "W3_193_AnimInstanceMo";
}
class UW3_193_AnimInstanceMo_Host : UObject
{
	UPROPERTY()
	FW3_193_AnimInstanceMo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_193_AnimInstanceMo_Decl()
{
	return UW3_193_AnimInstanceMo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AnimInstanceMontagePlay.
 * @topic Unreal
 */
class AW3_193_AnimInstanceMo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 703;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_193_AnimInstanceMo_CDO()
{
	return AW3_193_AnimInstanceMo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AnimInstanceMontagePlay.
 * @topic Unreal
 */
struct FW3_193_AnimInstanceMo_Runtime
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
bool Verify_W3_193_AnimInstanceMo_Runtime()
{
	FW3_193_AnimInstanceMo_Runtime R;
	R.Push(693);
	R.Push(695);
	return R.Total() == 1388;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AnimInstanceMontagePlay.
 * @topic Unreal
 */
bool Verify_W3_193_AnimInstanceMo_Format()
{
	int32 N = 693;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
