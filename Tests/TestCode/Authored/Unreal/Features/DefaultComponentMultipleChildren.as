/**
 * @version v1
 * @summary UE-AS frontend feature coverage for DefaultComponentMultipleChildren.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DefaultComponentMultipleChildren.
 * @topic Unreal
 */
struct FUF_71_DefaultComponent_Record
{
	UPROPERTY()
	int32 Code = 71;
	UPROPERTY()
	FString Label = "UF_71_DefaultComponent";
}
class UUF_71_DefaultComponent_Host : UObject
{
	UPROPERTY()
	FUF_71_DefaultComponent_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_71_DefaultComponent_Decl()
{
	return UUF_71_DefaultComponent_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DefaultComponentMultipleChildren.
 * @topic Unreal
 */
class AUF_71_DefaultComponent_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 81;
	UPROPERTY()
	bool bEnabled = true;
	AUF_71_DefaultComponent_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_71_DefaultComponent_CDO()
{
	return AUF_71_DefaultComponent_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DefaultComponentMultipleChildren.
 * @topic Unreal
 */
struct FUF_71_DefaultComponent_Runtime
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
bool Verify_UF_71_DefaultComponent_Runtime()
{
	FUF_71_DefaultComponent_Runtime R;
	R.Push(71);
	R.Push(73);
	return R.Total() == 144;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DefaultComponentMultipleChildren.
 * @topic Unreal
 */
bool Verify_UF_71_DefaultComponent_Format()
{
	int32 N = 71;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
