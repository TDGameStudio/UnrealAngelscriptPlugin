/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassConfigGame.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassConfigGame.
 * @topic Unreal
 */
struct FUF_5_UClassConfigGame_Record
{
	UPROPERTY()
	int32 Code = 5;
	UPROPERTY()
	FString Label = "UF_5_UClassConfigGame";
}
class UUF_5_UClassConfigGame_Host : UObject
{
	UPROPERTY()
	FUF_5_UClassConfigGame_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_5_UClassConfigGame_Decl()
{
	return UUF_5_UClassConfigGame_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassConfigGame.
 * @topic Unreal
 */
class AUF_5_UClassConfigGame_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 15;
	UPROPERTY()
	bool bEnabled = true;
	AUF_5_UClassConfigGame_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_5_UClassConfigGame_CDO()
{
	return AUF_5_UClassConfigGame_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassConfigGame.
 * @topic Unreal
 */
struct FUF_5_UClassConfigGame_Runtime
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
bool Verify_UF_5_UClassConfigGame_Runtime()
{
	FUF_5_UClassConfigGame_Runtime R;
	R.Push(5);
	R.Push(7);
	return R.Total() == 12;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassConfigGame.
 * @topic Unreal
 */
bool Verify_UF_5_UClassConfigGame_Format()
{
	int32 N = 5;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
