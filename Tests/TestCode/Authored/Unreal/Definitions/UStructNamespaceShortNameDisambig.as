/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructNamespaceShortNameDisambig.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructNamespaceShortNameDisambig.
 * @topic Unreal
 */
struct FUD_27_UStructNamespace_Record
{
	UPROPERTY()
	int32 Code = 227;
	UPROPERTY()
	FString Label = "UD_27_UStructNamespace";
}
class UUD_27_UStructNamespace_Host : UObject
{
	UPROPERTY()
	FUD_27_UStructNamespace_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_27_UStructNamespace_Decl()
{
	return UUD_27_UStructNamespace_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructNamespaceShortNameDisambig.
 * @topic Unreal
 */
class AUD_27_UStructNamespace_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 237;
	UPROPERTY()
	bool bEnabled = true;
	AUD_27_UStructNamespace_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_27_UStructNamespace_CDO()
{
	return AUD_27_UStructNamespace_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructNamespaceShortNameDisambig.
 * @topic Unreal
 */
struct FUD_27_UStructNamespace_Runtime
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
bool Verify_UD_27_UStructNamespace_Runtime()
{
	FUD_27_UStructNamespace_Runtime R;
	R.Push(227);
	R.Push(229);
	return R.Total() == 456;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructNamespaceShortNameDisambig.
 * @topic Unreal
 */
bool Verify_UD_27_UStructNamespace_Format()
{
	int32 N = 227;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
