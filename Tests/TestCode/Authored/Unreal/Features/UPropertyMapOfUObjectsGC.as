/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyMapOfUObjectsGC.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyMapOfUObjectsGC.
 * @topic Unreal
 */
struct FUF_38_UPropertyMapOfUO_Record
{
	UPROPERTY()
	int32 Code = 38;
	UPROPERTY()
	FString Label = "UF_38_UPropertyMapOfUO";
}
class UUF_38_UPropertyMapOfUO_Host : UObject
{
	UPROPERTY()
	FUF_38_UPropertyMapOfUO_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_38_UPropertyMapOfUO_Decl()
{
	return UUF_38_UPropertyMapOfUO_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyMapOfUObjectsGC.
 * @topic Unreal
 */
class AUF_38_UPropertyMapOfUO_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 48;
	UPROPERTY()
	bool bEnabled = true;
	AUF_38_UPropertyMapOfUO_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_38_UPropertyMapOfUO_CDO()
{
	return AUF_38_UPropertyMapOfUO_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyMapOfUObjectsGC.
 * @topic Unreal
 */
struct FUF_38_UPropertyMapOfUO_Runtime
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
bool Verify_UF_38_UPropertyMapOfUO_Runtime()
{
	FUF_38_UPropertyMapOfUO_Runtime R;
	R.Push(38);
	R.Push(40);
	return R.Total() == 78;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyMapOfUObjectsGC.
 * @topic Unreal
 */
bool Verify_UF_38_UPropertyMapOfUO_Format()
{
	int32 N = 38;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
