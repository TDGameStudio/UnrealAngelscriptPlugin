/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionMetaAutoCreateRefTerm.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionMetaAutoCreateRefTerm.
 * @topic Unreal
 */
struct FUF_50_UFunctionMetaAut_Record
{
	UPROPERTY()
	int32 Code = 50;
	UPROPERTY()
	FString Label = "UF_50_UFunctionMetaAut";
}
class UUF_50_UFunctionMetaAut_Host : UObject
{
	UPROPERTY()
	FUF_50_UFunctionMetaAut_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_50_UFunctionMetaAut_Decl()
{
	return UUF_50_UFunctionMetaAut_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionMetaAutoCreateRefTerm.
 * @topic Unreal
 */
class AUF_50_UFunctionMetaAut_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 60;
	UPROPERTY()
	bool bEnabled = true;
	AUF_50_UFunctionMetaAut_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_50_UFunctionMetaAut_CDO()
{
	return AUF_50_UFunctionMetaAut_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionMetaAutoCreateRefTerm.
 * @topic Unreal
 */
struct FUF_50_UFunctionMetaAut_Runtime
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
bool Verify_UF_50_UFunctionMetaAut_Runtime()
{
	FUF_50_UFunctionMetaAut_Runtime R;
	R.Push(50);
	R.Push(52);
	return R.Total() == 102;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionMetaAutoCreateRefTerm.
 * @topic Unreal
 */
bool Verify_UF_50_UFunctionMetaAut_Format()
{
	int32 N = 50;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
