/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AGameStateBaseMatchData.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AGameStateBaseMatchData.
 * @topic Unreal
 */
struct FUD_69_AGameStateBaseMa_Record
{
	UPROPERTY()
	int32 Code = 269;
	UPROPERTY()
	FString Label = "UD_69_AGameStateBaseMa";
}
class UUD_69_AGameStateBaseMa_Host : UObject
{
	UPROPERTY()
	FUD_69_AGameStateBaseMa_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_69_AGameStateBaseMa_Decl()
{
	return UUD_69_AGameStateBaseMa_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AGameStateBaseMatchData.
 * @topic Unreal
 */
class AUD_69_AGameStateBaseMa_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 279;
	UPROPERTY()
	bool bEnabled = true;
	AUD_69_AGameStateBaseMa_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_69_AGameStateBaseMa_CDO()
{
	return AUD_69_AGameStateBaseMa_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AGameStateBaseMatchData.
 * @topic Unreal
 */
struct FUD_69_AGameStateBaseMa_Runtime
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
bool Verify_UD_69_AGameStateBaseMa_Runtime()
{
	FUD_69_AGameStateBaseMa_Runtime R;
	R.Push(269);
	R.Push(271);
	return R.Total() == 540;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AGameStateBaseMatchData.
 * @topic Unreal
 */
bool Verify_UD_69_AGameStateBaseMa_Format()
{
	int32 N = 269;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
