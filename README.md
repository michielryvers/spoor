# Spoor · Belgian trains on Pebble Round 2

Give Spoor your home and work stations once. It shows the next three trains
to work before noon and the return journey from noon, Belgian time.

![Sample boards rendered in the gabbro emulator](mobile/boards.png)

**[Download the latest PBW](../../releases/latest)** and open it in Pebble
mobile 2.0 or later. In Spoor’s settings, choose two stations, then tap
**Save commute**. No station is selected on a fresh install.

## Out the window

| Spring dawn | Summer noon | Autumn dusk |
|---|---|---|
| ![MS96](mobile/ride.gif) | ![Desiro](mobile/desiro.gif) | ![M7](mobile/m7.gif) |
| Rain | Snow | Night |
| ![Rain](mobile/rain.gif) | ![Snow](mobile/snow.gif) | ![Night](mobile/night.gif) |

The loader cycles through three trains against seasonal countryside.
With optional **Location** permission, Spoor reads `weather/location` from
your Pebble weather provider. It uses the first location's condition code
and sunrise/sunset when available. Only these values go to the watch;
Spoor does not request GPS coordinates or send weather data to iRail.
The watch caches readings for up to an hour so the scene can start immediately.
If data is missing, the watch uses its clock, the season and approximate
Belgian daylight hours. The first launch may finish before weather arrives.
The browser demo offers eight sample animations with simulated weather.

`python fleet.py` regenerates the three train sprites with Pillow.
`python countryside.py` draws the seasonal canal, village and viaduct backdrops.
The watch animates glints on the Atomium and canal, moving the fields and
hedgerows past the window at different speeds.
Photo references: [MS96 unit 450](https://commons.wikimedia.org/wiki/File:20240601_NMBS_450.jpg),
[MS08 Desiro](https://commons.wikimedia.org/wiki/File:SNCB_EMU08004_R01.jpg)
and [M7 BDx](https://commons.wikimedia.org/wiki/File:24.10.23_Hasselt_76007_(53302536719).jpg).

The scenery runs only while waiting for a board. As soon as trains arrive,
the board slides in over 250 ms. Background refreshes keep the board visible.
`python ride_preview.py` records eight examples using a temporary
frame-stepped emulator build and restores the normal build afterwards.

## On the watch

![Switching between a departure and journey details, using sample data](mobile/journey.gif)

- **Up/down** expand one of three visible trains, scrolling through up to
  five departures. Compact rows show departure, arrival (or delay), and platform.
- Enable vibrations in settings for a short pulse at five minutes and a double
  pulse on platform changes for the selected train while the app is open.
- **Select** shows expected journey duration and the train's destination
  or first transfer. The miniature train is a decoration, not a location marker.
  Press **Back** or **Select** to return to the same departure.
  Hold **Select** to reverse the route for this session.
- The large time includes departure delay. Red shows the scheduled time
  and delay. Arrival is calculated separately. Yellow marks platform changes.
- The board refreshes every minute while open. If refresh fails, a recent
  cached board can be marked offline for up to five minutes. Check station
  signs, especially for cancellations and journeys with multiple changes.

## Data

Unofficial app using [iRail](https://docs.irail.be/). The offline station
catalogue is a snapshot of `/stations/` in NL, FR and EN, filtered to
Belgian NMBS identifiers. Search accepts alternate names without accents.
The watch uses Dutch station names. The phone stores the chosen route
and sends station IDs to the iRail connections endpoint. No GPS required.
After running `python prepare.py`, open `mobile/index.html` for a standalone preview with illustrative
trains. It saves only in browser storage, separately from Pebble.

## Plugin

The bundled source `transit/commute` returns the next scheduled
train that hasn't departed and isn't cancelled, or an empty instance list.
It follows the automatic direction, independent of temporary watch overrides.
Requested refresh: 60 seconds. Example consumer for a manifest v2 watchface:

```js
Pebble.subscribeToSource({
  plugin: '69fdde57-dc41-4cf8-bbf5-8d0349d286bc',
  category: 'transit', item: 'commute',
  onData: function (event) {
    var instance = event.instances[0];
    console.log(instance ? instance.properties.summary.shortText.text : 'No train');
  },
  onError: function (err) { console.log(err.code); }
});
```

`name`, `departure`, `arrival`, `train`, `platform` and `summary` are
short text. `delay` and `minutes` also have numeric values in minutes.

## Development

Use the [Pebble SDK](https://developer.repebble.com/sdk/) with `gabbro`
support, Python 3 and Node.js. The first build needs `prepare.py` to
generate the bundled settings page. Pillow is only needed to regenerate
artwork and emulator previews.

```sh
node --test rail.test.cjs
python prepare.py
pebble build
pebble install --emulator gabbro
pebble emu-app-config --emulator gabbro --uuid 69fdde57-dc41-4cf8-bbf5-8d0349d286bc
pebble plugins --emulator gabbro list
python prepare.py --publish
```

`digits.py` generates the watch time glyphs from Liberation Sans Bold using Pillow.
`prepare.py` embeds the catalogue in `config.html` from the template.
`--publish` also copies the build without its debug map to `mobile/`.
`capture.py` injects sample data and captures the four emulator states
using Pillow, then reinstalls the watchapp.
