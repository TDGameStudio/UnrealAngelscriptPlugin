"""Offline generator for UnrealMacroRejections (G2, GeneratedUE).

Covers macro/specifier/metadata rejection matrix across UCLASS, USTRUCT, UENUM, UPROPERTY,
UFUNCTION, UMETA, retired `asset` syntax, and invalid annotation placements.
"""

from __future__ import annotations

from .common import NegativeCase, ThemeOutput


def _build_rejections() -> list[NegativeCase]:
    raw: list[tuple[str, str, str]] = [
        ("rej-global-ufunc-bpevent", "Global UFUNCTION cannot be BlueprintEvent.", "UFUNCTION(BlueprintEvent)\nvoid BadGlobalEvent() {}"),
        ("rej-uenum-on-struct", "UENUM on struct.", "UENUM()\nstruct FBadEnumStruct { int32 X; }"),
        ("rej-uclass-on-enum", "UCLASS on enum.", "UCLASS()\nenum EBadClassEnum { A }"),
        ("rej-global-ufunc-bpoverride", "Global UFUNCTION cannot be BlueprintOverride.", "UFUNCTION(BlueprintOverride)\nvoid BadGlobalOverride() {}"),
        ("rej-uprop-showonactor-noncomp", "ShowOnActor on non-DefaultComponent property.", "UCLASS()\nclass UBadShow : AActor { UPROPERTY(ShowOnActor) int32 X; }"),
        ("rej-ufunc-event-and-override", "UFUNCTION cannot be both BlueprintEvent and BlueprintOverride.", "UCLASS()\nclass UBadEvOv : UObject { UFUNCTION(BlueprintEvent, BlueprintOverride) void F() {} }"),
        ("rej-ufunc-on-ustruct", "UFUNCTION inside USTRUCT.", "USTRUCT()\nstruct FBadFnStruct { UFUNCTION() void F() {} }"),
        ("rej-retired-asset-syntax", "Retired asset declaration syntax.", "asset MyAsset of UDataAsset {}"),
        ("rej-uenum-unknown-spec", "Unknown UENUM specifier.", "UENUM(NoSuchEnumSpec)\nenum EBadEnum { A }"),
        ("rej-duplicate-uprop", "Duplicate UPROPERTY macro on single field.", "UCLASS()\nclass UDupProp : UObject { UPROPERTY() UPROPERTY() int32 X; }"),
        ("rej-duplicate-ufunc", "Duplicate UFUNCTION macro on single method.", "UCLASS()\nclass UDupFunc : UObject { UFUNCTION() UFUNCTION() void F() {} }"),
        ("rej-malformed-meta-empty", "Malformed Meta=() without closing paren.", "UCLASS(Meta = (DisplayName = \"A\"\nclass UBadMeta : UObject {}"),
        ("rej-uprop-rep-conflict", "Conflicting Replicated and NotReplicated.", "UCLASS()\nclass URepConf : UObject { UPROPERTY(Replicated, NotReplicated) int32 X; }"),
        ("rej-uprop-notreplicated-class", "NotReplicated on UCLASS property.", "UCLASS()\nclass UNotRepCls : UObject { UPROPERTY(NotReplicated) int32 X; }"),
        ("rej-uprop-unknown-spec", "Unknown UPROPERTY specifier.", "UCLASS()\nclass UUnkProp : UObject { UPROPERTY(NoSuchPropSpec) int32 X; }"),
        ("rej-uprop-rep-using-empty", "ReplicatedUsing without callback function.", "UCLASS()\nclass URepEmpty : AActor { UPROPERTY(ReplicatedUsing) int32 X; }"),
        ("rej-ufunc-override-network", "BlueprintOverride combined with Server RPC.", "UCLASS()\nclass URpcOv : AActor { UFUNCTION(BlueprintOverride, Server) void BadRpc() {} }"),
        ("rej-ufunc-pure-rpc-conflict", "BlueprintPure combined with NetMulticast RPC.", "UCLASS()\nclass URpcPure : AActor { UFUNCTION(BlueprintPure, NetMulticast) void BadRpc() {} }"),
        ("rej-uclass-access-ann", "Annotation placed on access policy.", "UCLASS()\nclass UAccAnn : UObject { UPROPERTY() access P = private; }"),
        ("rej-dangling-uprop", "Dangling UPROPERTY before semicolon.", "UCLASS()\nclass UDang : UObject { UPROPERTY() ; }"),
    ]
    return [NegativeCase(tag, summary, src, extra_topics=("MacroRejection",)) for tag, summary, src in raw]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealMacroRejections",
        summary="UE reflection macro, specifier conflict, placement, and retired syntax rejection matrix.",
        compile_fail_cases=_build_rejections(),
        domain_topic="GeneratedUE",
    )
