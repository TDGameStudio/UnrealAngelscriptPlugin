/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportConditionalIfEditor.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportConditionalIfEditor.
 * @topic MultiModule
 */
namespace NS_MM_23_ImportConditiona
{
	int32 ExportedValue(int32 V) { return V + 23; }
}
bool Run_MM_23_ImportConditiona_Export() { return NS_MM_23_ImportConditiona::ExportedValue(10) == 33; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportConditionalIfEditor.
 * @topic MultiModule
 */
struct FMM_23_ImportConditiona_Shared
{
	int32 Key = 23;
	FString Name = "MM_23_ImportConditiona";
}
bool Run_MM_23_ImportConditiona_Consume()
{
	FMM_23_ImportConditiona_Shared S;
	return S.Key == 23 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportConditionalIfEditor.
 * @topic MultiModule
 */
class UMM_23_ImportConditiona_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 23;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_23_ImportConditiona_Class() { return UMM_23_ImportConditiona_Provider::StaticClass() != nullptr; }
/** @end */
