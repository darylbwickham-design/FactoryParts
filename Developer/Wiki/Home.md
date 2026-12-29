# Factory Parts for mod authors

**Item API 1.1 · schema 1 · 0.4.2-dev candidate · Satisfactory CL 588266 · SML ^3.12.1**

Use `^0.4.2` as the FactoryParts dependency for new consumers. The branch keeps its original name, `development-0.4.1`. The pinned plugin declares version 0.4.2-dev. All 532 native class paths and 492 aliases are unchanged.

[Pinned 0.4.2 source and PartsLab at 0b0ab08](https://github.com/darylbwickham-design/FactoryParts/tree/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41) · [Development branch](https://github.com/darylbwickham-design/FactoryParts/tree/development-0.4.1) · [Verification record](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/Verification.md)

Use one of 532 native item classes in a recipe you own. Each has an icon, a mesh, a display name, a description, a resource form and a stack size. The plugin does not register recipes or unlocks, replace machines or activate a campaign. It requires only the game and SML. The same item classes work for a small recipe mod and for a campaign.

| Goal | Start here |
|---|---|
| Install developer source or try the independent mod | [Setup](Setup) |
| Find IDs, native paths or aliases | [Search the catalogue](Catalogue) · [Full JSON](https://github.com/darylbwickham-design/FactoryParts/blob/0b0ab08d09c7c8d9373675a423b8c97e4ed3cc41/Developer/items.json) |
| Make a recipe in Blueprint or C++ | [From rods to gears](Recipes) |
| Read consumer data or supply an extension | [Data and extensions](Data) |
| Check parameters, versions and failure cases | [Item API](Reference) |
| Connect a campaign or an Industry machine | [Integration and migration](Integration) |
| Use fittings, mounts, plans or settings | [Shared contracts](Contracts) |
| Verify your build and save | [Test checklist](Verification) |

The [0.4.2 changes](Changes) include paged settings, draft recovery after failed edits and consistent campaign ID validation. Source checks passed. Unreal builds, cooking and live tests for this revision are pending. No binary release accompanies these pages.
