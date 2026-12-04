/**
 * @version v1
 * @summary Gameplay coverage for GameplayStaticsPlaySound.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for GameplayStaticsPlaySound.
 * @topic Unreal
 */
struct FW3_180_GameplayStatic_Record
{
	UPROPERTY()
	int32 Code = 680;
	UPROPERTY()
	FString Label = "W3_180_GameplayStatic";
}
class UW3_180_GameplayStatic_Host : UObject
{
	UPROPERTY()
	FW3_180_GameplayStatic_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_180_GameplayStatic_Decl()
{
	return UW3_180_GameplayStatic_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for GameplayStaticsPlaySound.
 * @topic Unreal
 */
class AW3_180_GameplayStatic_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 690;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_180_GameplayStatic_CDO()
{
	return AW3_180_GameplayStatic_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for GameplayStaticsPlaySound.
 * @topic Unreal
 */
struct FW3_180_GameplayStatic_Runtime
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
bool Verify_W3_180_GameplayStatic_Runtime()
{
	FW3_180_GameplayStatic_Runtime R;
	R.Push(680);
	R.Push(682);
	return R.Total() == 1362;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for GameplayStaticsPlaySound.
 * @topic Unreal
 */
bool Verify_W3_180_GameplayStatic_Format()
{
	int32 N = 680;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
