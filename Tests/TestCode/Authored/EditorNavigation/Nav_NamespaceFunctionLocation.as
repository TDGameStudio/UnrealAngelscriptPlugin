/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_NamespaceFunctionLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_NamespaceFunctionLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_8_Nav_NamespaceF_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 8;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_NamespaceFunctionLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_8_Nav_NamespaceF
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 8; }
}
bool Use_NAV_8_Nav_NamespaceF() { return NS_NAV_8_Nav_NamespaceF::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 15; }
/** @end */
