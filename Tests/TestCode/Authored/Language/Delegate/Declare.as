/**
 * @version v1
 * @summary Ordinary single-cast and multicast DECLARE_* delegate declarations across arities 0..9.
 * @topic Language
 * @topic Delegate
 *
 * declare-single-void-arity-0-to-9      // Ordinary void DECLARE_DELEGATE across 0..9 parameters.
 * declare-single-retval-arity-0-to-9    // Ordinary RetVal DECLARE_DELEGATE_RetVal across 0..9 parameters.
 * declare-multicast-arity-0-to-9        // Ordinary DECLARE_MULTICAST_DELEGATE across 0..9 parameters.
 */
/**
 * @begin declare-single-void-arity-0-to-9
 * @summary Ordinary void DECLARE_DELEGATE across 0..9 parameters.
 * @topic Delegate
 */
DECLARE_DELEGATE(FVoid0);
DECLARE_DELEGATE_OneParam(FVoid1, int);
DECLARE_DELEGATE_TwoParams(FVoid2, int, float);
DECLARE_DELEGATE_ThreeParams(FVoid3, int, float, bool);
DECLARE_DELEGATE_FourParams(FVoid4, int, int, int, int);
DECLARE_DELEGATE_FiveParams(FVoid5, int, int, int, int, int);
DECLARE_DELEGATE_SixParams(FVoid6, int, int, int, int, int, int);
DECLARE_DELEGATE_SevenParams(FVoid7, int, int, int, int, int, int, int);
DECLARE_DELEGATE_EightParams(FVoid8, int, int, int, int, int, int, int, int);
DECLARE_DELEGATE_NineParams(FVoid9, int, int, int, int, int, int, int, int, int);
/** @end */
/**
 * @begin declare-single-retval-arity-0-to-9
 * @summary Ordinary RetVal DECLARE_DELEGATE_RetVal across 0..9 parameters.
 * @topic Delegate
 */
DECLARE_DELEGATE_RetVal(int, FRet0);
DECLARE_DELEGATE_RetVal_OneParam(int, FRet1, int);
DECLARE_DELEGATE_RetVal_TwoParams(float, FRet2, int, float);
DECLARE_DELEGATE_RetVal_ThreeParams(bool, FRet3, int, float, bool);
DECLARE_DELEGATE_RetVal_FourParams(int, FRet4, int, int, int, int);
DECLARE_DELEGATE_RetVal_FiveParams(int, FRet5, int, int, int, int, int);
DECLARE_DELEGATE_RetVal_SixParams(int, FRet6, int, int, int, int, int, int);
DECLARE_DELEGATE_RetVal_SevenParams(int, FRet7, int, int, int, int, int, int, int);
DECLARE_DELEGATE_RetVal_EightParams(int, FRet8, int, int, int, int, int, int, int, int);
DECLARE_DELEGATE_RetVal_NineParams(int, FRet9, int, int, int, int, int, int, int, int, int);
/** @end */
/**
 * @begin declare-multicast-arity-0-to-9
 * @summary Ordinary DECLARE_MULTICAST_DELEGATE across 0..9 parameters.
 * @topic Delegate
 */
DECLARE_MULTICAST_DELEGATE(FMulti0);
DECLARE_MULTICAST_DELEGATE_OneParam(FMulti1, int);
DECLARE_MULTICAST_DELEGATE_TwoParams(FMulti2, int, float);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FMulti3, int, float, bool);
DECLARE_MULTICAST_DELEGATE_FourParams(FMulti4, int, int, int, int);
DECLARE_MULTICAST_DELEGATE_FiveParams(FMulti5, int, int, int, int, int);
DECLARE_MULTICAST_DELEGATE_SixParams(FMulti6, int, int, int, int, int, int);
DECLARE_MULTICAST_DELEGATE_SevenParams(FMulti7, int, int, int, int, int, int, int);
DECLARE_MULTICAST_DELEGATE_EightParams(FMulti8, int, int, int, int, int, int, int, int);
DECLARE_MULTICAST_DELEGATE_NineParams(FMulti9, int, int, int, int, int, int, int, int, int);
/** @end */
