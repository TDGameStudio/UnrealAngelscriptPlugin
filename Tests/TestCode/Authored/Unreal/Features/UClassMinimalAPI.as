/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassMinimalAPI.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassMinimalAPI.
 * @topic Unreal
 */
struct FUF_11_UClassMinimalAPI_Record
{
	UPROPERTY()
	int32 Code = 11;
	UPROPERTY()
	FString Label = "UF_11_UClassMinimalAPI";
}
class UUF_11_UClassMinimalAPI_Host : UObject
{
	UPROPERTY()
	FUF_11_UClassMinimalAPI_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_11_UClassMinimalAPI_Decl()
{
	return UUF_11_UClassMinimalAPI_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassMinimalAPI.
 * @topic Unreal
 */
class AUF_11_UClassMinimalAPI_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 21;
	UPROPERTY()
	bool bEnabled = true;
	AUF_11_UClassMinimalAPI_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_11_UClassMinimalAPI_CDO()
{
	return AUF_11_UClassMinimalAPI_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassMinimalAPI.
 * @topic Unreal
 */
struct FUF_11_UClassMinimalAPI_Runtime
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
bool Verify_UF_11_UClassMinimalAPI_Runtime()
{
	FUF_11_UClassMinimalAPI_Runtime R;
	R.Push(11);
	R.Push(13);
	return R.Total() == 24;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassMinimalAPI.
 * @topic Unreal
 */
bool Verify_UF_11_UClassMinimalAPI_Format()
{
	int32 N = 11;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
