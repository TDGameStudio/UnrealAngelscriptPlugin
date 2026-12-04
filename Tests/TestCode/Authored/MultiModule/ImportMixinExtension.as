/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportMixinExtension.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportMixinExtension.
 * @topic MultiModule
 */
namespace NS_MM_10_ImportMixinExten
{
	int32 ExportedValue(int32 V) { return V + 10; }
}
bool Run_MM_10_ImportMixinExten_Export() { return NS_MM_10_ImportMixinExten::ExportedValue(10) == 20; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportMixinExtension.
 * @topic MultiModule
 */
struct FMM_10_ImportMixinExten_Shared
{
	int32 Key = 10;
	FString Name = "MM_10_ImportMixinExten";
}
bool Run_MM_10_ImportMixinExten_Consume()
{
	FMM_10_ImportMixinExten_Shared S;
	return S.Key == 10 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportMixinExtension.
 * @topic MultiModule
 */
class UMM_10_ImportMixinExten_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 10;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_10_ImportMixinExten_Class() { return UMM_10_ImportMixinExten_Provider::StaticClass() != nullptr; }
/** @end */
