/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassCastHierarchy.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassCastHierarchy.
 * @topic Unreal
 */
struct FUD_85_UClassCastHierar_Record
{
	UPROPERTY()
	int32 Code = 285;
	UPROPERTY()
	FString Label = "UD_85_UClassCastHierar";
}
class UUD_85_UClassCastHierar_Host : UObject
{
	UPROPERTY()
	FUD_85_UClassCastHierar_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_85_UClassCastHierar_Decl()
{
	return UUD_85_UClassCastHierar_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassCastHierarchy.
 * @topic Unreal
 */
class AUD_85_UClassCastHierar_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 295;
	UPROPERTY()
	bool bEnabled = true;
	AUD_85_UClassCastHierar_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_85_UClassCastHierar_CDO()
{
	return AUD_85_UClassCastHierar_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassCastHierarchy.
 * @topic Unreal
 */
struct FUD_85_UClassCastHierar_Runtime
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
bool Verify_UD_85_UClassCastHierar_Runtime()
{
	FUD_85_UClassCastHierar_Runtime R;
	R.Push(285);
	R.Push(287);
	return R.Total() == 572;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassCastHierarchy.
 * @topic Unreal
 */
bool Verify_UD_85_UClassCastHierar_Format()
{
	int32 N = 285;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
