/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultCdoComponentSubfield.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DefaultCdoComponentSubfield.
 * @topic Unreal
 */
struct FUF_89_DefaultCdoCompon_Record
{
	UPROPERTY()
	int32 Code = 89;
	UPROPERTY()
	FString Label = "UF_89_DefaultCdoCompon";
}
class UUF_89_DefaultCdoCompon_Host : UObject
{
	UPROPERTY()
	FUF_89_DefaultCdoCompon_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_89_DefaultCdoCompon_Decl()
{
	return UUF_89_DefaultCdoCompon_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DefaultCdoComponentSubfield.
 * @topic Unreal
 */
class AUF_89_DefaultCdoCompon_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 99;
	UPROPERTY()
	bool bEnabled = true;
	AUF_89_DefaultCdoCompon_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_89_DefaultCdoCompon_CDO()
{
	return AUF_89_DefaultCdoCompon_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DefaultCdoComponentSubfield.
 * @topic Unreal
 */
struct FUF_89_DefaultCdoCompon_Runtime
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
bool Verify_UF_89_DefaultCdoCompon_Runtime()
{
	FUF_89_DefaultCdoCompon_Runtime R;
	R.Push(89);
	R.Push(91);
	return R.Total() == 180;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DefaultCdoComponentSubfield.
 * @topic Unreal
 */
bool Verify_UF_89_DefaultCdoCompon_Format()
{
	int32 N = 89;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
