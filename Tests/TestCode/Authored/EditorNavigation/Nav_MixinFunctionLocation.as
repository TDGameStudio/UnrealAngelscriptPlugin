/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_MixinFunctionLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_MixinFunctionLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_7_Nav_MixinFunct_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 7;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_MixinFunctionLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_7_Nav_MixinFunct
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 7; }
}
bool Use_NAV_7_Nav_MixinFunct() { return NS_NAV_7_Nav_MixinFunct::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 14; }
/** @end */
