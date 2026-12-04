/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportTransitiveDiamond.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportTransitiveDiamond.
 * @topic MultiModule
 */
namespace NS_MM_11_ImportTransitive
{
	int32 ExportedValue(int32 V) { return V + 11; }
}
bool Run_MM_11_ImportTransitive_Export() { return NS_MM_11_ImportTransitive::ExportedValue(10) == 21; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportTransitiveDiamond.
 * @topic MultiModule
 */
struct FMM_11_ImportTransitive_Shared
{
	int32 Key = 11;
	FString Name = "MM_11_ImportTransitive";
}
bool Run_MM_11_ImportTransitive_Consume()
{
	FMM_11_ImportTransitive_Shared S;
	return S.Key == 11 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportTransitiveDiamond.
 * @topic MultiModule
 */
class UMM_11_ImportTransitive_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 11;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_11_ImportTransitive_Class() { return UMM_11_ImportTransitive_Provider::StaticClass() != nullptr; }
/** @end */
