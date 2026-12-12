---
name: crazy-sailors
description: Project architecture and coding guardrails for CrazySailorsDuel (UE 5.9 FPP 2v2 Twin-Ship Broadside Duel).
---
# CrazySailorsDuel — Engineering Guardrails
- **Perspective (FPP):** First-Person (*RV There Yet?* style) with center-camera `IShipInteractable` raycasts, dual multiplayer meshes (`OnlyOwnerSee` 1P arms + `OwnerNoSee` 3P body), and horizon-locked camera during Overboard/Grapple.
- **Smart Hybrid Split:** C++ owns server-authoritative state, RPCs, `UCrazySailorsTuningDataAsset` (`DA_DuelTuning`), `UInterface`s (`IShipInteractable`, `IReflectableProjectile`, `IGrappleTarget`), and reusable `UActorComponent`s (`UShipHullComponent`, `UCannonComponent`, `UReflectComponent`, `UGrappleComponent`, `URepairComponent`). Child Blueprints own meshes, Niagara VFX, audio, montages, HUD, and `BlueprintImplementableEvent` hooks.
- **Arena & Physics:** Two 100% static parallel walkable ships (visual-only child-mesh rocking/recoil). Zero melee, zero loot farming, zero match timer (ends strictly at 0% Core Hull).
- **Core Rules:** 2-Layer Ship Health (Repairable Outer Planks 100% + Permanent Core Hull 100%->0% + once/match 1% Close-Call rule). Zero player HP (Knockback/Stun/Overboard). Captain (Reflect 0.35s/2.8s CD/+20% rally + 3-in-1 Elastic Grapple) & Shipwright (2.2s Cannon + 3 Fixed Kegs/team + 2.5s Hammer Repair w/ 1.5x Interrupt Punish).
- **Discipline:** Zero logic on `Event Tick`; no hard Blueprint casts; follow 5-Step Surgical Fixing and 5-Checkpoint Git Commits (`CP1` backup -> `CP2` feat -> `CP3` fix -> `CP4` level -> `CP5` refactor/merge).
