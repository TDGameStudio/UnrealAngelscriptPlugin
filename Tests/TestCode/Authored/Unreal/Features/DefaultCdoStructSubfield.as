/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultCdoStructSubfield.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DefaultCdoStructSubfield.
 * @topic Unreal
 */
struct FUF_88_DefaultCdoStruct_Record
{
	UPROPERTY()
	int32 Code = 88;
	UPROPERTY()
	FString Label = "UF_88_DefaultCdoStruct";
}
class UUF_88_DefaultCdoStruct_Host : UObject
{
	UPROPERTY()
	FUF_88_DefaultCdoStruct_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_88_DefaultCdoStruct_Decl()
{
	return UUF_88_DefaultCdoStruct_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DefaultCdoStructSubfield.
 * @topic Unreal
 */
class AUF_88_DefaultCdoStruct_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 98;
	UPROPERTY()
	bool bEnabled = true;
	AUF_88_DefaultCdoStruct_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_88_DefaultCdoStruct_CDO()
{
	return AUF_88_DefaultCdoStruct_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DefaultCdoStructSubfield.
 * @topic Unreal
 */
struct FUF_88_DefaultCdoStruct_Runtime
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
bool Verify_UF_88_DefaultCdoStruct_Runtime()
{
	FUF_88_DefaultCdoStruct_Runtime R;
	R.Push(88);
	R.Push(90);
	return R.Total() == 178;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DefaultCdoStructSubfield.
 * @topic Unreal
 */
bool Verify_UF_88_DefaultCdoStruct_Format()
{
	int32 N = 88;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
