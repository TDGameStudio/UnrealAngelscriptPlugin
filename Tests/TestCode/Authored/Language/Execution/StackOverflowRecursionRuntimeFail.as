/**
 * @summary Unbounded mutual recursion hits the VM call stack limit.
 * @topic Language, Execution, CoreHost, RuntimeFail
 */

/**
 * @begin StackOverflowRecursionRuntimeFail
 * @summary Unbounded mutual recursion hits the VM call stack limit.
 */
int32 RecurseA(int32 Depth) { return RecurseB(Depth + 1) + 1; }
int32 RecurseB(int32 Depth) { return RecurseA(Depth + 1) + 1; }
int32 EntryStackOverflow() { return RecurseA(0); }
/** @end */
