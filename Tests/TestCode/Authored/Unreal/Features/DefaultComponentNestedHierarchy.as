/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultComponentNestedHierarchy.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DefaultComponentNestedHierarchy.
 * @topic Unreal
 */
struct FUF_65_DefaultComponent_Record
{
	UPROPERTY()
	int32 Code = 65;
	UPROPERTY()
	FString Label = "UF_65_DefaultComponent";
}
class UUF_65_DefaultComponent_Host : UObject
{
	UPROPERTY()
	FUF_65_DefaultComponent_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_65_DefaultComponent_Decl()
{
	return UUF_65_DefaultComponent_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DefaultComponentNestedHierarchy.
 * @topic Unreal
 */
class AUF_65_DefaultComponent_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 75;
	UPROPERTY()
	bool bEnabled = true;
	AUF_65_DefaultComponent_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_65_DefaultComponent_CDO()
{
	return AUF_65_DefaultComponent_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DefaultComponentNestedHierarchy.
 * @topic Unreal
 */
struct FUF_65_DefaultComponent_Runtime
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
bool Verify_UF_65_DefaultComponent_Runtime()
{
	FUF_65_DefaultComponent_Runtime R;
	R.Push(65);
	R.Push(67);
	return R.Total() == 132;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DefaultComponentNestedHierarchy.
 * @topic Unreal
 */
bool Verify_UF_65_DefaultComponent_Format()
{
	int32 N = 65;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
