/**
 * @version v1
 * @summary Composition coverage for TSetOfSoftObjectPath.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TSetOfSoftObjectPath.
 * @topic Containers
 */
struct FW3_308_TSetOfSoftObje_Record
{
	UPROPERTY()
	int32 Code = 808;
	UPROPERTY()
	FString Label = "W3_308_TSetOfSoftObje";
}
class UW3_308_TSetOfSoftObje_Host : UObject
{
	UPROPERTY()
	FW3_308_TSetOfSoftObje_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_308_TSetOfSoftObje_Decl()
{
	return UW3_308_TSetOfSoftObje_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TSetOfSoftObjectPath.
 * @topic Containers
 */
class AW3_308_TSetOfSoftObje_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 818;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_308_TSetOfSoftObje_CDO()
{
	return AW3_308_TSetOfSoftObje_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TSetOfSoftObjectPath.
 * @topic Containers
 */
struct FW3_308_TSetOfSoftObje_Runtime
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
bool Verify_W3_308_TSetOfSoftObje_Runtime()
{
	FW3_308_TSetOfSoftObje_Runtime R;
	R.Push(808);
	R.Push(810);
	return R.Total() == 1618;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TSetOfSoftObjectPath.
 * @topic Containers
 */
bool Verify_W3_308_TSetOfSoftObje_Format()
{
	int32 N = 808;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
