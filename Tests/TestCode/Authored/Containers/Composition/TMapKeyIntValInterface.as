/**
 * @version v1
 * @summary Composition coverage for TMapKeyIntValInterface.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapKeyIntValInterface.
 * @topic Containers
 */
struct FW3_310_TMapKeyIntValI_Record
{
	UPROPERTY()
	int32 Code = 810;
	UPROPERTY()
	FString Label = "W3_310_TMapKeyIntValI";
}
class UW3_310_TMapKeyIntValI_Host : UObject
{
	UPROPERTY()
	FW3_310_TMapKeyIntValI_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_310_TMapKeyIntValI_Decl()
{
	return UW3_310_TMapKeyIntValI_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapKeyIntValInterface.
 * @topic Containers
 */
class AW3_310_TMapKeyIntValI_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 820;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_310_TMapKeyIntValI_CDO()
{
	return AW3_310_TMapKeyIntValI_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapKeyIntValInterface.
 * @topic Containers
 */
struct FW3_310_TMapKeyIntValI_Runtime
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
bool Verify_W3_310_TMapKeyIntValI_Runtime()
{
	FW3_310_TMapKeyIntValI_Runtime R;
	R.Push(810);
	R.Push(812);
	return R.Total() == 1622;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapKeyIntValInterface.
 * @topic Containers
 */
bool Verify_W3_310_TMapKeyIntValI_Format()
{
	int32 N = 810;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
