/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportTransitiveThreeHop.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportTransitiveThreeHop.
 * @topic MultiModule
 */
namespace NS_MM_12_ImportTransitive
{
	int32 ExportedValue(int32 V) { return V + 12; }
}
bool Run_MM_12_ImportTransitive_Export() { return NS_MM_12_ImportTransitive::ExportedValue(10) == 22; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportTransitiveThreeHop.
 * @topic MultiModule
 */
struct FMM_12_ImportTransitive_Shared
{
	int32 Key = 12;
	FString Name = "MM_12_ImportTransitive";
}
bool Run_MM_12_ImportTransitive_Consume()
{
	FMM_12_ImportTransitive_Shared S;
	return S.Key == 12 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportTransitiveThreeHop.
 * @topic MultiModule
 */
class UMM_12_ImportTransitive_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 12;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_12_ImportTransitive_Class() { return UMM_12_ImportTransitive_Provider::StaticClass() != nullptr; }
/** @end */
