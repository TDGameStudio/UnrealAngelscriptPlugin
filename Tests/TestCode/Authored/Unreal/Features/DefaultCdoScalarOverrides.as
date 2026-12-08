/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultCdoScalarOverrides.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DefaultCdoScalarOverrides.
 * @topic Unreal
 */
struct FUF_86_DefaultCdoScalar_Record
{
	UPROPERTY()
	int32 Code = 86;
	UPROPERTY()
	FString Label = "UF_86_DefaultCdoScalar";
}
class UUF_86_DefaultCdoScalar_Host : UObject
{
	UPROPERTY()
	FUF_86_DefaultCdoScalar_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_86_DefaultCdoScalar_Decl()
{
	return UUF_86_DefaultCdoScalar_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DefaultCdoScalarOverrides.
 * @topic Unreal
 */
class AUF_86_DefaultCdoScalar_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 96;
	UPROPERTY()
	bool bEnabled = true;
	AUF_86_DefaultCdoScalar_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_86_DefaultCdoScalar_CDO()
{
	return AUF_86_DefaultCdoScalar_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DefaultCdoScalarOverrides.
 * @topic Unreal
 */
struct FUF_86_DefaultCdoScalar_Runtime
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
bool Verify_UF_86_DefaultCdoScalar_Runtime()
{
	FUF_86_DefaultCdoScalar_Runtime R;
	R.Push(86);
	R.Push(88);
	return R.Total() == 174;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DefaultCdoScalarOverrides.
 * @topic Unreal
 */
bool Verify_UF_86_DefaultCdoScalar_Format()
{
	int32 N = 86;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
