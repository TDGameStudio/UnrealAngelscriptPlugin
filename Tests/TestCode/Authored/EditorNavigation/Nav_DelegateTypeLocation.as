/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_DelegateTypeLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_DelegateTypeLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_12_Nav_DelegateTy_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 12;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_DelegateTypeLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_12_Nav_DelegateTy
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 12; }
}
bool Use_NAV_12_Nav_DelegateTy() { return NS_NAV_12_Nav_DelegateTy::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 19; }
/** @end */
