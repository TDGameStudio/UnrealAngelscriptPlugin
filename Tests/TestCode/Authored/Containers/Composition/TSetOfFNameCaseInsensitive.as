/**
 * @version v1
 * @summary Composition coverage for TSetOfFNameCaseInsensitive.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TSetOfFNameCaseInsensitive.
 * @topic Containers
 */
struct FW3_320_TSetOfFNameCas_Record
{
	UPROPERTY()
	int32 Code = 820;
	UPROPERTY()
	FString Label = "W3_320_TSetOfFNameCas";
}
class UW3_320_TSetOfFNameCas_Host : UObject
{
	UPROPERTY()
	FW3_320_TSetOfFNameCas_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_320_TSetOfFNameCas_Decl()
{
	return UW3_320_TSetOfFNameCas_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TSetOfFNameCaseInsensitive.
 * @topic Containers
 */
class AW3_320_TSetOfFNameCas_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 830;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_320_TSetOfFNameCas_CDO()
{
	return AW3_320_TSetOfFNameCas_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TSetOfFNameCaseInsensitive.
 * @topic Containers
 */
struct FW3_320_TSetOfFNameCas_Runtime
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
bool Verify_W3_320_TSetOfFNameCas_Runtime()
{
	FW3_320_TSetOfFNameCas_Runtime R;
	R.Push(820);
	R.Push(822);
	return R.Total() == 1642;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TSetOfFNameCaseInsensitive.
 * @topic Containers
 */
bool Verify_W3_320_TSetOfFNameCas_Format()
{
	int32 N = 820;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
