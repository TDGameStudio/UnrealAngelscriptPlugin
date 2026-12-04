/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportNamespaceQualified.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportNamespaceQualified.
 * @topic MultiModule
 */
namespace NS_MM_7_ImportNamespaceQ
{
	int32 ExportedValue(int32 V) { return V + 7; }
}
bool Run_MM_7_ImportNamespaceQ_Export() { return NS_MM_7_ImportNamespaceQ::ExportedValue(10) == 17; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportNamespaceQualified.
 * @topic MultiModule
 */
struct FMM_7_ImportNamespaceQ_Shared
{
	int32 Key = 7;
	FString Name = "MM_7_ImportNamespaceQ";
}
bool Run_MM_7_ImportNamespaceQ_Consume()
{
	FMM_7_ImportNamespaceQ_Shared S;
	return S.Key == 7 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportNamespaceQualified.
 * @topic MultiModule
 */
class UMM_7_ImportNamespaceQ_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 7;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_7_ImportNamespaceQ_Class() { return UMM_7_ImportNamespaceQ_Provider::StaticClass() != nullptr; }
/** @end */
