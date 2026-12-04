/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportCrossModuleSubsystem.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportCrossModuleSubsystem.
 * @topic MultiModule
 */
namespace NS_MM_17_ImportCrossModul
{
	int32 ExportedValue(int32 V) { return V + 17; }
}
bool Run_MM_17_ImportCrossModul_Export() { return NS_MM_17_ImportCrossModul::ExportedValue(10) == 27; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportCrossModuleSubsystem.
 * @topic MultiModule
 */
struct FMM_17_ImportCrossModul_Shared
{
	int32 Key = 17;
	FString Name = "MM_17_ImportCrossModul";
}
bool Run_MM_17_ImportCrossModul_Consume()
{
	FMM_17_ImportCrossModul_Shared S;
	return S.Key == 17 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportCrossModuleSubsystem.
 * @topic MultiModule
 */
class UMM_17_ImportCrossModul_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 17;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_17_ImportCrossModul_Class() { return UMM_17_ImportCrossModul_Provider::StaticClass() != nullptr; }
/** @end */
