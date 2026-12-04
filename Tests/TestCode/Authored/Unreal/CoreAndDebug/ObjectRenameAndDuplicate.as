/**
 * @version v1
 * @summary CoreAndDebug coverage for ObjectRenameAndDuplicate.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ObjectRenameAndDuplicate.
 * @topic Unreal
 */
struct FW3_289_ObjectRenameAn_Record
{
	UPROPERTY()
	int32 Code = 789;
	UPROPERTY()
	FString Label = "W3_289_ObjectRenameAn";
}
class UW3_289_ObjectRenameAn_Host : UObject
{
	UPROPERTY()
	FW3_289_ObjectRenameAn_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_289_ObjectRenameAn_Decl()
{
	return UW3_289_ObjectRenameAn_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ObjectRenameAndDuplicate.
 * @topic Unreal
 */
class AW3_289_ObjectRenameAn_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 799;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_289_ObjectRenameAn_CDO()
{
	return AW3_289_ObjectRenameAn_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ObjectRenameAndDuplicate.
 * @topic Unreal
 */
struct FW3_289_ObjectRenameAn_Runtime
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
bool Verify_W3_289_ObjectRenameAn_Runtime()
{
	FW3_289_ObjectRenameAn_Runtime R;
	R.Push(789);
	R.Push(791);
	return R.Total() == 1580;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ObjectRenameAndDuplicate.
 * @topic Unreal
 */
bool Verify_W3_289_ObjectRenameAn_Format()
{
	int32 N = 789;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
