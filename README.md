# Factory Parts · 0.4.1-dev

Shared artwork and integration contracts.

[Download the Steam ZIP](https://github.com/darylbwickham-design/FactoryParts/releases/download/v0.4.1-dev/FactoryParts-0.4.1-dev-Steam.zip) · [Release notes](https://github.com/darylbwickham-design/FactoryParts/releases/tag/v0.4.1-dev) · [Developer guide](DEVELOPERS.md)

**Development build · Windows Steam build 588266 · tested with SML 3.12.1**

## In a vanilla world

This is the shared library. Install it once for any combination of the other Factory modules. On its own it adds no production chain, building unlock or campaign. A new world that still looks like vanilla is the expected result.

Parts gives mods a common way to identify assets, attach equipment to hosts and agree on the active world configuration.

## Install

1. Close the game. Use a clean test profile with SML 3.12.1. Start with a disposable save.
2. This module has no other mod dependency.
3. Extract the Steam ZIP into `FactoryGame/Mods`. Check for `Mods/FactoryParts/FactoryParts.uplugin`. Remove any Highwater campaign selection for vanilla play.
4. Launch with `-d3d12` and confirm Factory Parts 0.4.1 in the mod list. Vulkan shutdown remains unreliable in our SML tests.

## Using the full campaign

[Overtime Modular 8.7.4](https://github.com/darylbwickham-design/OvertimeModular) includes this version. Use its complete bundle in a separate profile for the combined experience. Avoid duplicate plugin folders.

| Component | What it provides | Steam build |
|---|---|---|
| [Factory Parts](https://github.com/darylbwickham-design/FactoryParts) | Shared artwork and integration contracts | [0.4.1](https://github.com/darylbwickham-design/FactoryParts/releases/tag/v0.4.1-dev) |
| [Factory Industry](https://github.com/darylbwickham-design/FactoryIndustry) | An optional processing line alongside vanilla production | [0.4.1](https://github.com/darylbwickham-design/FactoryIndustry/releases/tag/v0.4.1-dev) |
| [Factory Anomalies](https://github.com/darylbwickham-design/FactoryAnomalies) | Collectible appearances and optional discovery rewards | [0.4.1](https://github.com/darylbwickham-design/FactoryAnomalies/releases/tag/v0.4.1-dev) |
| [Factory Sounds](https://github.com/darylbwickham-design/FactorySounds) | Optional machine audio and event captions | [0.4.1](https://github.com/darylbwickham-design/FactorySounds/releases/tag/v0.4.1-dev) |
| [Factory Outpost](https://github.com/darylbwickham-design/FactoryOutpost) | A new home for the HUB and Space Elevator | [0.11.4](https://github.com/darylbwickham-design/FactoryOutpost/releases/tag/v0.11.4-dev) |

## Development history

[Build timeline and source checksums](HISTORY.md)

## Source and artwork

The [plugin directory](Plugin/FactoryParts) contains the release source, descriptor and editable Unreal packages. [Tools](Tools) contains authoring or build helpers. The original scripts assume the development workspace layout and local SDK paths. Supply your own matching Satisfactory SDK, SML and dependencies. Do not install this checkout as a Steam build. Use the release ZIP for play.

[Original art and audio inputs](ArtSource) for this module are stored separately from the editable plugin.

## Support

[Report an issue](https://github.com/darylbwickham-design/FactoryParts/issues/new) with the game build, plugin versions, renderer, reproduction steps and relevant log lines. Remove personal paths and account details.
