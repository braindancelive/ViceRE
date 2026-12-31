![ViceRE — Real Estate Bridge](docs/cover.png)

# ViceRE • Real Estate Bridge

A standalone Windows VISE plugin for **Homestead**, **Leonida Local** and **Vice Living**. ViceRE combines the homes these mods report into a single list for other mods to read. It runs without ViceBnB. No phone app or keybind is required.

## Shared bridge 0.3 preview

The generated registry includes the entire Vice Living homes.txt catalogue even before the first purchase, the 26 Homestead 0.5.8 home references and their 13 Leonida Local links. The catalogue field describes known mappings. Check sources and ownedBy separately for actual claims. Base prices are reference values, never quotes. Coordinates use the Homestead origin when linked.

Review nearbyHsId and horizontalMeters for possible matches under 15 m. These have no effect on ownership. After verifying the same building and unit in game, you can add a line in data/vicere-aliases.tsv containing the eight-character Homestead key, one literal tab and the exact vlId. Use only unmatched pairs less than 15 m apart horizontally and within 5 m vertically. Duplicate, unknown, distant or conflicting links invalidate the Vice Living input. Remove the file to reset. The offline offer tool also honors these links. No deeds are written.

The legacy properties and portfolio events retain the original mapped sites and owned homes. For browsing, listen to `vicere.catalog.v1` and assemble all 1-based parts for one sequence before replacing your view. Each event has sequence, part, total and rows. Rows are arrays of ID, display name, mapped providers, HS base price, VL base price, district, x, y, z, nearby HS name and horizontal distance in metres. Zero prices mean unknown. Ignore stale or partial batches.

**Install once.** ViceBnB 0.8 includes this plugin. Use the standalone ZIP only without the bundle. aVIary may reject duplicate file ownership. Close the game and remove a separately managed ViceRE before installing the bundle.

Each release includes a `vicere.lock` with its tag and SHA-256 of the ASI. Copy this one file to the ViceBnB repo root to package the same binary. No bridge sources are copied or recompiled there.

The `vicere.portfolio.v1` event contains `registry` plus validated `ll`, `hs` and `vl` records from the same scan. Each property includes `llSite` (0 if unlinked). Invalid inputs yield "offline" for the affected provider. Events are emitted once per scan. Never treat a repeated frame as fresh evidence of payment.

## Try the development build

1. Open [Windows builds](https://github.com/braindancelive/ViceRE/actions/workflows/build.yml) while signed into GitHub. Choose a successful run and download **ViceRE-LARP** under Artifacts.
2. With the game closed, extract the ZIP into the LARP `bin` folder. Check for `bin/plugins/ViceRE.asi`. VISE and at least one source mod with saved data are needed for meaningful results.
3. Launch the game and check `data/vicere-properties.json` beside the bin folder. It is a generated snapshot. The last copy remains after the game exits. Remove the ASI to uninstall.

This is an early developer build. No in-game validation yet. Existing apps need an adapter to consume the shared list. ViceBnB 0.7.0 still uses its own reader.

## Registry 0.1.1

Each property now includes `providerCount` and `overlap`. The top-level `counts` object gives the number of unique owned homes, overlaps and homes rented via Vice Living as `owned`, `overlaps` and `rentedViaVL`. Overlap means more than one mod reports ownership. It does not imply a duplicate purchase. Invalid or absent sources do not contribute claims.

The ViceBnB 0.7.1 preview can display this event under Explore → Properties. ViceRE remains optional. It does not replace the ViceBnB reader used to verify payments.

## What gets matched

| Source | Current coverage |
| --- | --- |
| Homestead | 26 mapped homes. Owned rows need a matching purchase sequence and paying inventory in the ledger. Unknown keys stay separate. |
| Leonida Local | 13 explicit residence aliases, sites 13–25, checked against saved receipts. |
| Vice Living | Owned homes in the active world, excluding test homes. A unique match within 2 m horizontally and 2 m vertically shares the Homestead key. Unmatched homes retain separate IDs. |

Proximity can misidentify neighbours. Check the names before acting. Business properties, custom Vice Living packs and vacant plots are outside this first version.

## For mod authors

Subscribe to **vicere.properties.v1** through VISE. About once a second the plugin emits the latest JSON object. The file is updated when the data changes. Disk reads happen on a worker thread. Treat the event as informational and discard stale snapshots.

```json
{
  "schema": 1,
  "sources": {"ll":"ok","hs":"ok","vl":"ok"},
  "properties": [
    {"id":"4c4e5260","name":"10th Ave Apartment","ownedBy":["ll","hs"],"viceLivingRented":null}
  ]
}
```

Source states are `ok`, `absent` or `invalid`. An empty ownership list means no verified claim. It does not imply availability. Multiple claims name providers, not multiple payouts. A null rent flag means unknown. If an event contains `error: too_large`, use the current file instead. Never grant keys, charge a player or transfer a deed from this snapshot alone.

## Optional Homestead offer filtering

Download **ViceREOffers** separately. Save and close the game, back up your data and drag the LARP root folder onto ViceREOffers.exe. Review the proposed changes. Press Enter to cancel or type APPLY to hide matching Leonida Local and Vice Living purchases in Homestead. Repeat after sales, purchases or world changes. This filter applies across worlds. Run `ViceREOffers.exe "path-to-LARP" --undo` to remove its unchanged generated file. Custom offers and files managed by ViceBnBSync are left alone. Use one offer manager at a time.

## Roadmap

The goal is full support for Homestead, Leonida Local and Vice Living. We plan to let each app reflect purchases, sales and rentals from the others through a single property list, with conflict checks and explicit mappings. The current plugin writes only its own snapshot. The optional utility changes Homestead offers only. Two-way deed and tenancy updates are planned.

Derived from the [ViceBnB](https://github.com/braindancelive/vicebnb) readers. Build steps and the pinned VISE SDK are in [the workflow](.github/workflows/build.yml).
