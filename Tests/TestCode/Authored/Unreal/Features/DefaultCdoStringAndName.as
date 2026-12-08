/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultCdoStringAndName.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DefaultCdoStringAndName.
 * @topic Unreal
 */
struct FUF_91_DefaultCdoString_Record
{
	UPROPERTY()
	int32 Code = 91;
	UPROPERTY()
	FString Label = "UF_91_DefaultCdoString";
}
class UUF_91_DefaultCdoString_Host : UObject
{
	UPROPERTY()
	FUF_91_DefaultCdoString_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_91_DefaultCdoString_Decl()
{
	return UUF_91_DefaultCdoString_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DefaultCdoStringAndName.
 * @topic Unreal
 */
class AUF_91_DefaultCdoString_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 101;
	UPROPERTY()
	bool bEnabled = true;
	AUF_91_DefaultCdoString_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_91_DefaultCdoString_CDO()
{
	return AUF_91_DefaultCdoString_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DefaultCdoStringAndName.
 * @topic Unreal
 */
struct FUF_91_DefaultCdoString_Runtime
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
bool Verify_UF_91_DefaultCdoString_Runtime()
{
	FUF_91_DefaultCdoString_Runtime R;
	R.Push(91);
	R.Push(93);
	return R.Total() == 184;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DefaultCdoStringAndName.
 * @topic Unreal
 */
bool Verify_UF_91_DefaultCdoString_Format()
{
	int32 N = 91;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
