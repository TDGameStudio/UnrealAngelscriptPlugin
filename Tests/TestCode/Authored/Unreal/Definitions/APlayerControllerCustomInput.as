/**
 * @version v1
 * @summary UE-AS reflection definition coverage for APlayerControllerCustomInput.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for APlayerControllerCustomInput.
 * @topic Unreal
 */
struct FUD_67_APlayerControlle_Record
{
	UPROPERTY()
	int32 Code = 267;
	UPROPERTY()
	FString Label = "UD_67_APlayerControlle";
}
class UUD_67_APlayerControlle_Host : UObject
{
	UPROPERTY()
	FUD_67_APlayerControlle_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_67_APlayerControlle_Decl()
{
	return UUD_67_APlayerControlle_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for APlayerControllerCustomInput.
 * @topic Unreal
 */
class AUD_67_APlayerControlle_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 277;
	UPROPERTY()
	bool bEnabled = true;
	AUD_67_APlayerControlle_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_67_APlayerControlle_CDO()
{
	return AUD_67_APlayerControlle_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for APlayerControllerCustomInput.
 * @topic Unreal
 */
struct FUD_67_APlayerControlle_Runtime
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
bool Verify_UD_67_APlayerControlle_Runtime()
{
	FUD_67_APlayerControlle_Runtime R;
	R.Push(267);
	R.Push(269);
	return R.Total() == 536;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for APlayerControllerCustomInput.
 * @topic Unreal
 */
bool Verify_UD_67_APlayerControlle_Format()
{
	int32 N = 267;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
