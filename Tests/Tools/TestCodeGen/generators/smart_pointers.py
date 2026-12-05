"""Offline generator for SmartPointers (G3, GeneratedUE).

Covers UE smart pointer & asset reference types:
- TSubclassOf<UObject> / TSubclassOf<AActor>
- TWeakObjectPtr<UObject>
- TSoftObjectPtr<UObject>
- TSoftClassPtr<UObject>
- FSoftObjectPath / FSoftClassPath
- TObjectPtr<UObject> (UPROPERTY field)
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_smart_pointers_group() -> PositiveGroup:
    helpers = """\
UCLASS()
class UGenSmartPtrHost : UObject
{
\tUPROPERTY()
\tTSubclassOf<UObject> SubClassRef;

\tUPROPERTY()
\tTWeakObjectPtr<UObject> WeakRef;

\tUPROPERTY()
\tTSoftObjectPtr<UObject> SoftObjRef;

\tUPROPERTY()
\tTSoftClassPtr<UObject> SoftClassRef;

\tUPROPERTY()
\tFSoftObjectPath ObjPath;

\tUPROPERTY()
\tFSoftClassPath ClassPath;
}"""

    cases = (
        PositiveCase(
            "SmartPtrTSubclassOf",
            """\
int SmartPtrTSubclassOf()
{
\tTSubclassOf<UObject> Sub = UGenSmartPtrHost::StaticClass();
\treturn Sub.IsValid() ? 10 : 0;
}""",
            "10",
        ),
        PositiveCase(
            "SmartPtrTWeakObjectPtr",
            """\
int SmartPtrTWeakObjectPtr()
{
\tUGenSmartPtrHost Obj = Cast<UGenSmartPtrHost>(NewObject(nullptr, UGenSmartPtrHost::StaticClass()));
\tTWeakObjectPtr<UObject> Weak = Obj;
\treturn Weak.IsValid() ? 20 : 0;
}""",
            "20",
        ),
        PositiveCase(
            "SmartPtrSoftObjectAndClassPaths",
            """\
int SmartPtrSoftObjectAndClassPaths()
{
\tFSoftObjectPath P("/Engine/BasicShapes/Cube.Cube");
\tFSoftClassPath CP("/Script/CoreUObject.Object");
\treturn (P.IsValid() ? 1 : 0) + (CP.IsValid() ? 10 : 0);
}""",
            "11",
        ),
        PositiveCase(
            "SmartPtrSoftObjectAndClassPtrs",
            """\
int SmartPtrSoftObjectAndClassPtrs()
{
\tUGenSmartPtrHost Host = Cast<UGenSmartPtrHost>(NewObject(nullptr, UGenSmartPtrHost::StaticClass()));
\tHost.SubClassRef = UGenSmartPtrHost::StaticClass();
\tHost.WeakRef = Host;
\tbool bNullSoftObj = Host.SoftObjRef.IsNull();
\tbool bNullSoftCls = Host.SoftClassRef.IsNull();
\treturn (Host.SubClassRef.IsValid() ? 10 : 0)
\t\t+ (Host.WeakRef.IsValid() ? 20 : 0)
\t\t+ (bNullSoftObj ? 5 : 0)
\t\t+ (bNullSoftCls ? 7 : 0);
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="ue-smart-pointers-and-soft-paths",
        summary="TSubclassOf, TWeakObjectPtr, TSoftObjectPtr, TSoftClassPtr, FSoftObjectPath, and FSoftClassPath.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("SmartPointers", "SoftPaths"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="SmartPointers",
        summary="UE smart pointers (TSubclassOf, TWeakObjectPtr, TSoftObjectPtr, TSoftClassPtr) and soft paths.",
        positive_groups=[_build_smart_pointers_group()],
        domain_topic="GeneratedUE",
    )
