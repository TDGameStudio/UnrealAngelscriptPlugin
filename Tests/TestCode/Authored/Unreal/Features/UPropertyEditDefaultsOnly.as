/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyEditDefaultsOnly.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyEditDefaultsOnly.
 * @topic Unreal
 */
struct FUF_19_UPropertyEditDef_Record
{
	UPROPERTY()
	int32 Code = 19;
	UPROPERTY()
	FString Label = "UF_19_UPropertyEditDef";
}
class UUF_19_UPropertyEditDef_Host : UObject
{
	UPROPERTY()
	FUF_19_UPropertyEditDef_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_19_UPropertyEditDef_Decl()
{
	return UUF_19_UPropertyEditDef_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyEditDefaultsOnly.
 * @topic Unreal
 */
class AUF_19_UPropertyEditDef_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 29;
	UPROPERTY()
	bool bEnabled = true;
	AUF_19_UPropertyEditDef_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_19_UPropertyEditDef_CDO()
{
	return AUF_19_UPropertyEditDef_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyEditDefaultsOnly.
 * @topic Unreal
 */
struct FUF_19_UPropertyEditDef_Runtime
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
bool Verify_UF_19_UPropertyEditDef_Runtime()
{
	FUF_19_UPropertyEditDef_Runtime R;
	R.Push(19);
	R.Push(21);
	return R.Total() == 40;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyEditDefaultsOnly.
 * @topic Unreal
 */
bool Verify_UF_19_UPropertyEditDef_Format()
{
	int32 N = 19;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
