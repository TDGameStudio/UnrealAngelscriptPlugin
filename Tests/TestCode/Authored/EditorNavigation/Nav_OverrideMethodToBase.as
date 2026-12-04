/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_OverrideMethodToBase.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_OverrideMethodToBase.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_9_Nav_OverrideMe_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 9;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_OverrideMethodToBase.
 * @topic EditorNavigation
 */
namespace NS_NAV_9_Nav_OverrideMe
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 9; }
}
bool Use_NAV_9_Nav_OverrideMe() { return NS_NAV_9_Nav_OverrideMe::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 16; }
/** @end */
