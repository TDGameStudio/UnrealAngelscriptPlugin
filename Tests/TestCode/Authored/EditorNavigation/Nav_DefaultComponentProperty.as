/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_DefaultComponentProperty.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_DefaultComponentProperty.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_11_Nav_DefaultCom_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 11;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_DefaultComponentProperty.
 * @topic EditorNavigation
 */
namespace NS_NAV_11_Nav_DefaultCom
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 11; }
}
bool Use_NAV_11_Nav_DefaultCom() { return NS_NAV_11_Nav_DefaultCom::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 18; }
/** @end */
