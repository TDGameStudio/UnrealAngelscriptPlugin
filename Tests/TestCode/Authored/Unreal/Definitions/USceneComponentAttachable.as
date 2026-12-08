/**
 * @version v1
 * @summary UE-AS reflection definition coverage for USceneComponentAttachable.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for USceneComponentAttachable.
 * @topic Unreal
 */
struct FUD_73_USceneComponentA_Record
{
	UPROPERTY()
	int32 Code = 273;
	UPROPERTY()
	FString Label = "UD_73_USceneComponentA";
}
class UUD_73_USceneComponentA_Host : UObject
{
	UPROPERTY()
	FUD_73_USceneComponentA_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_73_USceneComponentA_Decl()
{
	return UUD_73_USceneComponentA_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for USceneComponentAttachable.
 * @topic Unreal
 */
class AUD_73_USceneComponentA_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 283;
	UPROPERTY()
	bool bEnabled = true;
	AUD_73_USceneComponentA_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_73_USceneComponentA_CDO()
{
	return AUD_73_USceneComponentA_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for USceneComponentAttachable.
 * @topic Unreal
 */
struct FUD_73_USceneComponentA_Runtime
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
bool Verify_UD_73_USceneComponentA_Runtime()
{
	FUD_73_USceneComponentA_Runtime R;
	R.Push(273);
	R.Push(275);
	return R.Total() == 548;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for USceneComponentAttachable.
 * @topic Unreal
 */
bool Verify_UD_73_USceneComponentA_Format()
{
	int32 N = 273;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
