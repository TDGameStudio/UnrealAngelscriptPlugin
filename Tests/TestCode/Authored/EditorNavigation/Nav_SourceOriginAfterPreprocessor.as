/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_SourceOriginAfterPreprocessor.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_SourceOriginAfterPreprocessor.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_25_Nav_SourceOrig_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 25;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_SourceOriginAfterPreprocessor.
 * @topic EditorNavigation
 */
namespace NS_NAV_25_Nav_SourceOrig
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 25; }
}
bool Use_NAV_25_Nav_SourceOrig() { return NS_NAV_25_Nav_SourceOrig::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 32; }
/** @end */
