/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_UStructDeclarationLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_UStructDeclarationLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_4_Nav_UStructDec_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 4;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_UStructDeclarationLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_4_Nav_UStructDec
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 4; }
}
bool Use_NAV_4_Nav_UStructDec() { return NS_NAV_4_Nav_UStructDec::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 11; }
/** @end */
