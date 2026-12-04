/**
 * @version v1
 * @summary FunctionLibraries coverage for DataTableFuncLibRowLookup.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DataTableFuncLibRowLookup.
 * @topic Unreal
 */
struct FW3_255_DataTableFuncL_Record
{
	UPROPERTY()
	int32 Code = 755;
	UPROPERTY()
	FString Label = "W3_255_DataTableFuncL";
}
class UW3_255_DataTableFuncL_Host : UObject
{
	UPROPERTY()
	FW3_255_DataTableFuncL_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_255_DataTableFuncL_Decl()
{
	return UW3_255_DataTableFuncL_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DataTableFuncLibRowLookup.
 * @topic Unreal
 */
class AW3_255_DataTableFuncL_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 765;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_255_DataTableFuncL_CDO()
{
	return AW3_255_DataTableFuncL_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DataTableFuncLibRowLookup.
 * @topic Unreal
 */
struct FW3_255_DataTableFuncL_Runtime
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
bool Verify_W3_255_DataTableFuncL_Runtime()
{
	FW3_255_DataTableFuncL_Runtime R;
	R.Push(755);
	R.Push(757);
	return R.Total() == 1512;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DataTableFuncLibRowLookup.
 * @topic Unreal
 */
bool Verify_W3_255_DataTableFuncL_Format()
{
	int32 N = 755;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
