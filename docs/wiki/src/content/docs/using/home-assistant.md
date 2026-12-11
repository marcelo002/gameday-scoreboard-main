---
title: "Home Assistant (optional)"
description: "The panel is an ESPHome device: add it to Home Assistant to see the game status and automate power, brightness, the team and updates."
sidebar:
  order: 16
---

Nothing about the panel needs Home Assistant. It reads ESPN, runs its own device page and updates itself over Wi-Fi. If you already use Home Assistant, you can add the panel to it, because the firmware is an ordinary ESPHome device.

## Adding it

The panel joins Home Assistant through the ESPHome integration, which comes with Home Assistant. Put the panel on your Wi-Fi first (see [Set up your panel](/get-started/setup/)).

1. With Home Assistant on the same network, it discovers the panel as a new ESPHome device. A notification says a new device was discovered, and **Settings → Devices & services** lists it under **Discovered**.
2. Press **Add** (or **Configure**) and confirm. The prebuilt firmware has no API encryption key, so there is no key to enter.
3. Pick an area for the panel if you like, and finish.

This button opens Home Assistant at **Settings → Devices & services**, where a discovered panel waits:

[![Open your Home Assistant instance and show your integrations.](https://my.home-assistant.io/badges/integrations.svg)](https://my.home-assistant.io/redirect/integrations/)

Not discovered? Add it by its address instead. Press **Add integration**, pick **ESPHome**, and enter the panel's `gameday-xxxxxx.local` name (with your panel's six characters) or its IP address. Leave the port at 6053. This button opens the same window:

[![Open your Home Assistant instance and start setting up a new integration.](https://my.home-assistant.io/badges/config_flow_start.svg)](https://my.home-assistant.io/redirect/config_flow_start/?domain=esphome)

Once it's added, the panel shows up as a device under the ESPHome integration, with the entities below. This button opens that integration:

[![Open your Home Assistant instance and show an integration.](https://my.home-assistant.io/badges/integration.svg)](https://my.home-assistant.io/redirect/integration/?domain=esphome)

Home Assistant names the device **Game Day Scoreboard** and the panel's six characters, like `Game Day Scoreboard 2f6a70`, and its entities' names start with it, like **Game Day Scoreboard 2f6a70 Team**. That's the panel's name from before it was called Apollo Pulse: it's the same panel, and you can rename the device in Home Assistant.

Picking a team or a mode from Home Assistant counts as setting the panel up, the same as the device page, so the ticker stops asking you to pick a team.

Want to change the firmware itself, for example to add your own API key? Adopt the panel in [ESPHome Device Builder](#adopting-it-in-esphome-device-builder), or build it from the YAML with ESPHome (see [Build it yourself](/diy/build-from-source/)).

## Adopting it in ESPHome Device Builder

If you run ESPHome Device Builder (the ESPHome add-on in Home Assistant, or ESPHome's dashboard running on a computer), it can adopt the panel. You then build and install the panel's firmware from Device Builder, and you can add your own lines to it. You don't need this to use the panel in Home Assistant.

1. Open Device Builder with the panel on the same network. It shows the panel as discovered, with an **Adopt** button.
2. Press **Adopt** and confirm. Device Builder writes a short configuration that pulls the panel's firmware from the [firmware repo](https://github.com/ApolloAutomation/gameday-scoreboard-main), and adds your Wi-Fi from its secrets and a new encryption key for the ESPHome API.
3. Install it when Device Builder offers to, and pick the wireless install. Device Builder builds the firmware and sends it to the panel, which restarts with the same name.

The adopted firmware has an API key, so Home Assistant needs that key to stay connected. With Device Builder running as a Home Assistant add-on, Home Assistant gets the key from it. Otherwise Home Assistant asks for it: the key is in the panel's configuration in Device Builder, under `api:`.

Device Builder builds from the firmware repo's `main` branch, which the releases come from. It uses its own ESPHome version, so keep Device Builder up to date. To update an adopted panel, install it again from Device Builder. Leave **Install updates automatically** off (see [Firmware updates](/using/updates/)): a release installed from the device page or from Home Assistant's **Firmware** entity puts the prebuilt firmware back, without the key or your changes, and Home Assistant then asks you to set up the connection again.

## What appears

| Entity | What it is |
| --- | --- |
| **Team** | The team the panel follows in My team. Every league except men's college basketball and minor league baseball, whose lists would make it too long for one entity; pick those teams on the device page. AHL and ECHL teams are in it, like "AHL: Syracuse Crunch" and "ECHL: Rapid City Rush". The golf tours, **Golf: PGA Tour** and **Golf: LPGA Tour**, come after the NHL teams, then the racing series, **Racing: Formula 1** and **Racing: NASCAR Cup Series**, and the AHL and ECHL teams at the end of the list. |
| **Mode** | My team, Favorite teams or Live games, plus the older Live NFL, Live college and Live anything. |
| **Power** | The panel's lights on or off. |
| **Brightness** | 1 to 255. |
| **Scroll Speed** | The ticker speed, 1 to 10. |
| **Select Page** | The Scoreboard or the Clock page, with **Page Next** and **Page Previous** buttons. |
| **Game Status** | The game in one line: the matchup, whether it's upcoming, live or final, and the score. For a golf tour or a racing series, the tournament or the race weekend (below). |
| **Last Play** | ESPN's latest play. Empty for a golf tour or a racing series, and for a minor league baseball, AHL or ECHL team, since the panel gets no plays from MLB or HockeyTech. |
| **Firmware** | The firmware update, so Home Assistant shows when a new release is out. |
| **Install Updates Automatically** | The same switch as on the device page. See [Firmware updates](/using/updates/). |
| **Play Animations** | The Celebrations card's switch for the pixel-art play before a touchdown's, a field goal's, an extra point's, a two-point conversion's, a home run's or a goal's splash. See [Play animations](/using/football/#play-animations). |
| **Field View** | The Panel card's **Game board**: on for the [Field view](/using/football/#field-view), a football game in progress drawn as a field, and off for the scoreboard, where a panel starts. |
| **Ticker Game Leaders**, **Ticker Live Odds**, **Ticker Other Scores** | The Ticker card's switches for the game leaders, the live odds and the other live scores during play. See [The switches](/using/ticker/#the-switches). |
| **Check for Updates**, **Refresh Now**, **Reboot** | The device page's buttons. |
| **Reset Wi-Fi**, **Factory Reset** | The resets. See [The boot button and resets](/using/buttons-and-resets/). |
| **WizMote Auto-Discovery**, **WizMote MAC Address**, **WizMote Status**, **Clear WizMote Pairing** | Pairing a WizMote. See [WizMote remote](/using/remote/). |
| **IP**, **ESPN Data** | The panel's IP address, and how much it has downloaded since it started: from ESPN, from MLB and HockeyTech for minor league baseball, AHL and ECHL teams, and what F1, Stocks & Crypto, the Flight Tracker and Weather read. It keeps its name, though the device page calls it **Data used**. |
| **Chip Temperature** | The controller's temperature, the reading the panel uses to dim itself when it runs hot. See [Heat and power protection](/using/brightness-and-clock/#heat-and-power-protection). |

For a minor league baseball, AHL or ECHL team, **Game Status** follows the game the same way. See [Baseball: minor leagues](/using/minor-league-baseball/) and [Hockey: AHL and ECHL](/using/minor-league-hockey/).

While a golf tour is the team, **Game Status** is the tournament in one line, like "TOTO Japan Classic | Round 3 | Leader: Iwai -12", "World Wide Technology Championship | Final | James wins at -20" or "The RSM Classic | Nov 19-22". See [Golf](/using/golf/).

While a racing series is the team, **Game Status** is the race weekend in one line, like "MSC Cruises Sao Paulo Grand Prix | Practice 2 final | Fastest: Antonelli", "MSC Cruises United States Grand Prix | Race | Leader: Antonelli", "MSC Cruises United States Grand Prix | Final | Antonelli wins" or "NASCAR Cup Series at Miami | Race Sun 3:00p". It changes with the leader or the session, not on every lap. See [Racing](/using/racing/).

A few diagnostic sensors, the Wi-Fi signal and the free memory readings, are there but turned off until you turn them on in Home Assistant.

The firmware for the MoonHub75 pinout, on an Apollo M-1 or a board you built, also shows a **Microphone Enabled** switch, because the M-1 and the MoonHub75 carry a microphone. The panel doesn't use it.

Favorites, the timezone, the other ticker switches, the celebrations, the Live games leagues, the panel layout and the newer settings, like the idle display, the night hours, the second area and its **Full screen** switch, favorite players, bets and [Weather](/using/weather/) with its **Weather warnings in the ticker** switch, have no entities. Set them on the device page. Game Status leaves out bets, favorite players' stat lines and the address line the ticker shows after joining Wi-Fi.

## What you can automate

Game Status changes when a game starts, when someone scores and when it ends, not on every play, so it makes a good trigger and keeps your history small. Some ideas:

- Flash the room lights or play a sound when Game Status changes during your team's game.
- Turn the panel on before game time and off at bedtime with **Power**, or turn **Brightness** down at night.
- Switch **Team** or **Mode** for the evening's game.
- Install updates on your own schedule with the **Firmware** entity.

If you want room lighting to celebrate with the score, the separate [gameday-matrix](https://github.com/bharvey88/gameday-matrix) project does the same game tracking through a Home Assistant blueprint, using the same splash rules.

## Messages, alerts, timers, tiles and calendar

:::note[Coming in the next release]
Home Assistant can put things on the panel too: a message from an automation, an alert that stays in the ticker, a timer counting down, a page of values like the temperature inside, and today's calendar. They come through **actions** the panel adds to Home Assistant. In **Settings → Automations & scenes**, or under **Developer tools → Actions**, they're listed as `esphome.` and the panel's name, like `esphome.gameday_2f6a70_show_message`.

Nothing from Home Assistant shows during the [night hours](/using/brightness-and-clock/#night-hours): a message that comes in then is dropped, a timer runs on without lighting the panel, and alerts wait for the morning.

### Messages

| Action | What it does |
| --- | --- |
| `show_message` | Shows `message` (up to 64 characters) for 10 seconds. |
| `show_styled_message` | The same, with an `icon` (bell, door, washer, car, warning, check, info, timer, mail, trash, home or none), a `color` (a name like red, green, blue, yellow, orange, purple, cyan, pink, gray or white, or a hex color like `#FF8C1E`) and `seconds`, up to 600 (0 for 10). |
| `clear_message` | Takes the message down early, with any waiting behind it. |

The message fills the board, icon on top, in the biggest letters that fit it. Up to four wait their turn; a fifth drops the oldest, and the same text again replaces itself instead of showing twice. While a game you follow is on, or a big play has the board, the message goes in the ticker instead, for at least 30 seconds, and the score stays up. A message covers whatever the board shows, another display like Weather too, and the panel goes back to it afterwards.

For example, an automation for a doorbell:

```yaml
triggers:
  - trigger: state
    entity_id: binary_sensor.front_door_ding
    to: "on"
actions:
  - action: esphome.gameday_2f6a70_show_styled_message
    data:
      message: Someone's at the door
      icon: door
      color: orange
      seconds: 15
```

### Alerts

An alert stays in the ticker until Home Assistant takes it down, for things that stay true until someone deals with them: a package out front, the washer done, the garage door open.

| Action | What it does |
| --- | --- |
| `set_alert` | Puts up an alert: a `name` to clear it by (like `package`), a `message` (up to 32 characters), an `icon` (package, washer, garage, battery, ac, door, bell, warning, trash, mail, car, home, check, info, timer, water or none) and a `color`, as for messages. The same name again changes that alert. |
| `clear_alert` | Takes the alert with that `name` down, or every alert with an empty name. |

- Each alert leads the ticker in its color, with its small icon in front, like **Package out front**, on the game board and on every page with a ticker. Two or more go newest first.
- While one or more is up, a small dot in the newest alert's color sits at the right end of the ticker, and the ticker stops just short of it.
- During play in a game you follow, the ticker keeps the game and only the dot shows. The alert's words come back at a break, between periods, at halftime and before and after the game.
- Pages that use the bottom row for their own words, like **My teams** with its next game, leave alerts and the dot off while they show.
- Up to four can be up at once; a fifth takes the place of the oldest.
- Alerts don't show during the night hours, and come back after them if they're still up.
- The [device page](/using/device-page/#home-assistant-alerts) lists them, each with a **Clear** button.
- The panel keeps alerts until it restarts.

The blueprint keeps an alert up while an entity is on, like an `input_boolean` for a package or a garage door sensor, and takes it down when the entity turns off. It sends it again when Home Assistant starts and every 15 minutes, so a panel that restarted gets it back. It can also show a message once when the entity turns on.

[![Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled.](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FApolloAutomation%2Fgameday-scoreboard-main%2Fblob%2Fmain%2Fdocs%2Fwiki%2Fpublic%2Fblueprints%2Fpanel-alert.yaml)

For an alert with no entity to follow, call the actions from your own automation, like this one for a washer that's done, taken down when the washer starts again:

```yaml
actions:
  - action: esphome.gameday_2f6a70_set_alert
    data:
      name: washer
      message: Washer done
      icon: washer
      color: cyan
```

### Timers

`show_timer` counts a timer down: its `name` (up to 12 characters), the `seconds` left and whether it's `paused`. The panel counts on its own clock, so Home Assistant only calls it when the timer starts, pauses or changes. With 0 seconds it shows **DONE**, flashing, for 30 seconds. `clear_timer` takes one down by name, or every one with an empty name.

A running timer fills the board in big digits, like `12:34`, with its name above; a paused one stands still in yellow. Two at once share the board, the one ending first on top. While a game you follow is on, the board keeps the game, and a timer that ends says so in the ticker, like "Pasta done".

The easiest way to show a timer helper is the blueprint. It follows one timer: it shows it when it starts, holds it while it's paused, shows DONE when it finishes and takes it down when it's cancelled.

[![Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled.](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FApolloAutomation%2Fgameday-scoreboard-main%2Fblob%2Fmain%2Fdocs%2Fwiki%2Fpublic%2Fblueprints%2Fpanel-timer.yaml)

Voice assistant timers ("set a timer for 10 minutes") aren't timer helpers, so the blueprint can't follow them.

### Tiles

`set_tile` fills one of four tiles: its `slot` (1 to 4), a `label` and a `value` (up to 12 characters each) and the value's `color`. `clear_tile` empties one, or all four with slot 0.

The tiles have their own page. Pick **Home Assistant** for the [idle display](/using/modes/#when-nothing-is-on-the-idle-display), or turn it on under **Rotating**. One tile shows in big digits; two, three or four share the board, each with its label above its value. The panel keeps the tiles until it restarts, and skips the page while Home Assistant isn't connected or hasn't sent one.

The blueprint keeps up to four entities on the tiles. It sends them when one changes, when Home Assistant starts and every 15 minutes, so a panel that restarted gets them back.

[![Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled.](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FApolloAutomation%2Fgameday-scoreboard-main%2Fblob%2Fmain%2Fdocs%2Fwiki%2Fpublic%2Fblueprints%2Fpanel-tiles.yaml)

### Calendar

The **Calendar** page shows today's events from your Home Assistant calendars. Pick **Calendar** for the [idle display](/using/modes/#when-nothing-is-on-the-idle-display), or turn it on under **Rotating**.

- The date sits on top, like THU DEC 10.
- Each all-day event takes one line, with a small square in its calendar's color.
- A timed event takes two lines: its time in its calendar's color, like 3:30-5:00P, and its name under it. A name too long for the line scrolls in place.
- An event that's on now says so in green, like NOW to 5:00P. An event that has ended drops off.
- A busy day pages through, a page every 8 seconds, with dots in the top right for the page you're on. It shows at most three all-day lines (the third says "+2 all-day" when there are more) and four pages. Past that, the last page says how many are left and when the next one starts, like "+3 more" and "next 6:30P".
- With nothing today it says **Nothing today**, or **All done for today** once the last event ends, and shows the next event after today.
- The page stays clear of the ticker's rows at the bottom.

`set_calendar` sends today's list. `events` has one line per event, `color|start|end|title`, with start and end like `15:30` (24-hour, `24:00` for an event that runs past midnight) and both left empty for an all-day event, like `orange|||Dentist`. `next` is the next event after today, `when|title`, like `Sat 8:30A|Swim lesson`. Each call replaces the list. The panel drops it at midnight and shows the clock until the new day's list comes, and skips the page in Rotating until then.

The blueprint does all of it: pick your calendars and a color for each. It sends the list every 15 minutes, just after midnight, when Home Assistant starts and when an event starts or ends.

[![Open your Home Assistant instance and show the blueprint import dialog with a specific blueprint pre-filled.](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FApolloAutomation%2Fgameday-scoreboard-main%2Fblob%2Fmain%2Fdocs%2Fwiki%2Fpublic%2Fblueprints%2Fpanel-calendar.yaml)

The blueprints ask for the panel's name as it appears in its actions: for `esphome.gameday_2f6a70_show_timer`, it's `gameday_2f6a70`.
:::

## On your network

The panel treats your home network as trusted: Home Assistant, the app and the device page all connect without a password. Anyone on your Wi-Fi can change its settings. Don't expose it to the internet.
