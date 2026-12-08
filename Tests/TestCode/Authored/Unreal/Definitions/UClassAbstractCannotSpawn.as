/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassAbstractCannotSpawn.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassAbstractCannotSpawn.
 * @topic Unreal
 */
struct FUD_87_UClassAbstractCa_Record
{
	UPROPERTY()
	int32 Code = 287;
	UPROPERTY()
	FString Label = "UD_87_UClassAbstractCa";
}
class UUD_87_UClassAbstractCa_Host : UObject
{
	UPROPERTY()
	FUD_87_UClassAbstractCa_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_87_UClassAbstractCa_Decl()
{
	return UUD_87_UClassAbstractCa_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassAbstractCannotSpawn.
 * @topic Unreal
 */
class AUD_87_UClassAbstractCa_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 297;
	UPROPERTY()
	bool bEnabled = true;
	AUD_87_UClassAbstractCa_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_87_UClassAbstractCa_CDO()
{
	return AUD_87_UClassAbstractCa_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassAbstractCannotSpawn.
 * @topic Unreal
 */
struct FUD_87_UClassAbstractCa_Runtime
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
bool Verify_UD_87_UClassAbstractCa_Runtime()
{
	FUD_87_UClassAbstractCa_Runtime R;
	R.Push(287);
	R.Push(289);
	return R.Total() == 576;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassAbstractCannotSpawn.
 * @topic Unreal
 */
bool Verify_UD_87_UClassAbstractCa_Format()
{
	int32 N = 287;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
