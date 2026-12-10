/**
 * @summary Unbounded mutual recursion hits the VM call stack limit.
 * @topic Language, Execution, RuntimeFail, CoreTest
 */

/**
 * @begin StackOverflowRecursionRuntimeFail
 * @summary Unbounded mutual recursion hits the VM call stack limit.
 * @expect EntryStackOverflow = throw
 */
int RecurseA(int Depth) { return RecurseB(Depth + 1) + 1; }
int RecurseB(int Depth) { return RecurseA(Depth + 1) + 1; }
int EntryStackOverflow() { return RecurseA(0); }
/** @end */
