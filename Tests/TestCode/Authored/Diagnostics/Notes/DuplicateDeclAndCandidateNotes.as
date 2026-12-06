/**
 * @version v1
 * @summary Hand-authored diagnostic note corpus covering duplicate declaration, did-you-mean, overload candidate, and property access notes.
 * @topic Diagnostics
 * @topic DiagnosticsNotes
 *
 * duplicate-function-previous-note
 * duplicate-local-previous-note
 * typo-did-you-mean-note
 * overload-candidate-notes
 * inaccessible-property-detail-note
 */
/**
 * @begin duplicate-function-previous-note
 * @summary Redeclaring a global function with the same signature emits AS4005 with an AS6001 note pointing to the previous declaration.
 * @topic Diagnostics
 * @topic DiagnosticsNotes
 * @topic AS4005
 * @topic AS6001
 */
int32 ComputeTaxRate(int32 Region) // expected-note[AS6001] {{previous}}
{
    return Region + 5;
}

int32 ComputeTaxRate(int32 Region) // expected-error[AS4005] {{duplicate declaration}}
{
    return Region + 10;
}
/** @end */
/**
 * @begin duplicate-local-previous-note
 * @summary Declaring two local variables with the same name in the same block emits AS4430 and an attached note.
 * @topic Diagnostics
 * @topic DiagnosticsNotes
 * @topic AS4430
 * @topic AS6001
 */
int32 DuplicateLocalScope()
{
    int32 StepCount = 1; // expected-note[AS6001] {{previous}}
    int32 StepCount = 2; // expected-error[AS4430] {{duplicate local}}
    return StepCount;
}
/** @end */
/**
 * @begin typo-did-you-mean-note
 * @summary Misspelling an in-scope variable emits AS4003 with an AS6002 did-you-mean suggestion note.
 * @topic Diagnostics
 * @topic DiagnosticsNotes
 * @topic AS4003
 * @topic AS6002
 */
int32 ComputeStaminaDrain(int32 MaxStamina)
{
    return MaxStamnia - 5; // expected-error[AS4003] {{unresolved reference}} expected-note[AS6002] {{did you mean 'MaxStamina'?}}
}
/** @end */
/**
 * @begin overload-candidate-notes
 * @summary Calling an overloaded function with incompatible argument types emits AS4424 and candidate notes.
 * @topic Diagnostics
 * @topic DiagnosticsNotes
 * @topic AS4424
 * @topic AS6001
 */
int32 FormatMetric(int32 Value) // expected-note[AS6001] {{candidate}}
{
    return Value;
}

int32 FormatMetric(float Value, float Scale) // expected-note[AS6001] {{candidate}}
{
    return int32(Value * Scale);
}

int32 InvokeMismatchedOverload()
{
    return FormatMetric("not-a-number"); // expected-error[AS4424] {{unresolved call}}
}
/** @end */
/**
 * @begin inaccessible-property-detail-note
 * @summary Accessing a private member from outside the class emits AS4427 with AS6003 property access detail note.
 * @topic Diagnostics
 * @topic DiagnosticsNotes
 * @topic AS4427
 * @topic AS6003
 */
class FVaultAccount
{
    private int32 SecretPin = 1234;
}

int32 ReadPrivatePin(FVaultAccount Account)
{
    return Account.SecretPin; // expected-error[AS4427] {{inaccessible member}} expected-note[AS6003] {{Illegal access to}}
}
/** @end */
