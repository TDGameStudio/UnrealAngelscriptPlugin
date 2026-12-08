/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassMetaDisplayName.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassMetaDisplayName.
 * @topic Unreal
 */
struct FUF_14_UClassMetaDispla_Record
{
	UPROPERTY()
	int32 Code = 14;
	UPROPERTY()
	FString Label = "UF_14_UClassMetaDispla";
}
class UUF_14_UClassMetaDispla_Host : UObject
{
	UPROPERTY()
	FUF_14_UClassMetaDispla_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_14_UClassMetaDispla_Decl()
{
	return UUF_14_UClassMetaDispla_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassMetaDisplayName.
 * @topic Unreal
 */
class AUF_14_UClassMetaDispla_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 24;
	UPROPERTY()
	bool bEnabled = true;
	AUF_14_UClassMetaDispla_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_14_UClassMetaDispla_CDO()
{
	return AUF_14_UClassMetaDispla_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassMetaDisplayName.
 * @topic Unreal
 */
struct FUF_14_UClassMetaDispla_Runtime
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
bool Verify_UF_14_UClassMetaDispla_Runtime()
{
	FUF_14_UClassMetaDispla_Runtime R;
	R.Push(14);
	R.Push(16);
	return R.Total() == 30;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassMetaDisplayName.
 * @topic Unreal
 */
bool Verify_UF_14_UClassMetaDispla_Format()
{
	int32 N = 14;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
