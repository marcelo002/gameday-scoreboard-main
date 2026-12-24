---
title: "Home Assistant (optional)"
description: "Add the panel to Home Assistant through ESPHome in a few clicks, then see the game status, control power, brightness, the team and the mode, install updates and build automations."
sidebar:
  order: 16
---

Nothing about the panel needs Home Assistant. It reads the scores itself, runs its own device page and updates itself over Wi-Fi. If you already run Home Assistant, adding the panel gets you:

- **Game Status** and **Last Play** as sensors, so you can see the game and react to it
- control of **Power**, **Brightness**, **Team**, **Mode** and the page the panel shows
- firmware updates from Home Assistant's own update screen
- automations: dim the panel at sunset, turn it off at bedtime, flash a light when your team's game ends

The panel is an ordinary ESPHome device, so it joins through the ESPHome integration that comes with Home Assistant. Everything stays on your own network: no cloud, no account and nothing to install.

## Before you start

- The panel is on your Wi-Fi and shows the scoreboard or asks you to pick a team. Not yet? See [Connect your panel to Wi-Fi](/get-started/setup/). Home Assistant can also do that step over Bluetooth; see [Bluetooth setup from Home Assistant](#bluetooth-setup-from-home-assistant).
- Home Assistant is on the same network as the panel.

## Add the panel

1. Open Home Assistant. It finds the panel on its own and lists it in **Settings → Devices & services**. This button opens that page:

   [![Open your Home Assistant instance and show your integrations.](https://my.home-assistant.io/badges/integrations.svg)](https://my.home-assistant.io/redirect/integrations/)

2. Under **Discovered**, find the **ESPHome** card named **Apollo Automation Pulse** and the panel's six characters, like `Apollo Automation Pulse 2f6a70`. Press **Add**.

3. Home Assistant asks whether to add the device. Press **Submit**. There's no encryption key to enter: the panel's firmware doesn't use one.

4. Pick an area for the panel if you like, and press **Finish**.

The panel now shows up as a device under the ESPHome integration. This button opens that integration:

[![Open your Home Assistant instance and show an integration.](https://my.home-assistant.io/badges/integration.svg)](https://my.home-assistant.io/redirect/integration/?domain=esphome)

On the panel's device page in Home Assistant, the device card lists **ApolloAutomation** as the maker and **gameday-scoreboard** as the model. **Visit** opens the panel's own device page, where every setting is.

Picking a team or a mode from Home Assistant counts as setting the panel up, the same as on the device page, so the ticker stops asking you to pick a team.

## Not discovered? Add it by address

1. Find the panel's address. The panel shows its IP address, like `192.168.1.50`, each time it starts lit, and when you hold its button for about 2 seconds, which also turns a dark panel on. Its name, like `gameday-2f6a70.local` with your panel's six characters, works too.
2. In Home Assistant, open **Settings → Devices & services** and press **Add integration**. Search for **ESPHome** and pick it. This button opens the same window:

   [![Open your Home Assistant instance and start setting up a new integration.](https://my.home-assistant.io/badges/config_flow_start.svg)](https://my.home-assistant.io/redirect/config_flow_start/?domain=esphome)

3. Enter the IP address or the `.local` name as the **Host**. Leave the **Port** at 6053. Press **Submit**.

4. Pick an area if you like, and press **Finish**.

Discovery usually fails because Home Assistant and the panel are on different networks or VLANs, or because the router or a firewall blocks mDNS, the way devices announce themselves. Adding by address works through both. The IP address is the safer pick, since a blocked mDNS also stops `.local` names. Reserve the address in your router so it stays the same; see [The address can change](/using/wifi/#the-address-can-change).

## What you get in Home Assistant

Home Assistant sorts the panel's entities into four groups on its device page.

### Controls

| Entity | What it does |
| --- | --- |
| **Power** | Turns the panel's lights off and on. The panel keeps following the game while it's off, and stays off through a restart, an update or a crash when you turned it off. Plugging the panel in, or the power coming back after a cut, turns it back on. See [Panel on](/using/brightness-and-clock/#turning-the-panel-off-and-on). |
| **Brightness** | 1 (dimmest) to 255 (brightest). A new panel starts at 128. |
| **Team** | The team the panel follows in My team, like `NFL: Kansas City Chiefs`. Every league is in it except men's college basketball and minor league baseball, whose lists would make it too long; pick those teams on the device page. The golf tours (**Golf: PGA Tour**, **Golf: LPGA Tour**) come after the NHL teams, then the racing series (**Racing: Formula 1**, **Racing: NASCAR Cup Series**), and the AHL and ECHL teams at the end, like `AHL: Syracuse Crunch`. |
| **Mode** | **My team**, **Favorite teams** or **Live games**, plus the older **Live NFL**, **Live college** and **Live anything**. See [Modes](/using/modes/). |
| **Select Page** | **Scoreboard** or **Clock**. |
| **Page Next**, **Page Previous** | Step to the next or the previous page. |
| **Refresh Now** | Reads your team again right away, the same as **Refresh scores** on the device page. |
| **Microphone Enabled** | Only on the firmware for the MoonHub75 pinout, which the Apollo M-1 uses, because that board carries a microphone. The panel doesn't use it. |

<figure class="page-shot">

![The Controls card for the panel in Home Assistant](../../../assets/ha/ha-controls.png)

<figcaption>The panel's Controls card in Home Assistant</figcaption>
</figure>

Changing the team or the mode turns a panel that's off back on, since it means someone wants to look at it.

**Showing**, in Controls, is the display the main board shows: **Scoreboard**, **F1**, **Stocks & Crypto**, **Flight Tracker**, **Weather**, **Golf**, **NASCAR**, **Creator Stats** or **Rocket Launches**, the same as **On the panel** on the device page. Picking one puts it on the main board; with **Rotate Displays** on, it holds there for 5 minutes and rotation goes on after. The panel shows it while **Select Page** is **Scoreboard**; on the Clock page, Showing changes what comes back on the Scoreboard page. With rotation on, Showing changes with every turn, so its history logs each one; leave it out of the recorder if you'd rather not keep them.

**Rotate Displays**, in Configuration, is the device page's **Rotate displays** switch. Which displays take part and their times are set on the device page. See [Rotate displays](/using/device-page/#rotate-displays).

### Sensors

| Entity | What it shows |
| --- | --- |
| **Game Status** | The game in one line: the matchup, whether it's upcoming, live or final, and the score. See [Game Status](#game-status) below. |
| **Last Play** | ESPN's latest play; in soccer, the latest goal or card, so it stays empty until there is one. Empty for a golf tour, a racing series, and a minor league baseball, AHL or ECHL team, since the panel gets no plays for those. |

<figure class="page-shot">

![The Sensors card with Game Status and Last Play](../../../assets/ha/ha-sensors.png)

<figcaption>The Sensors card during a live game</figcaption>
</figure>

### Configuration

| Entity | What it does |
| --- | --- |
| **Firmware** | The firmware update. Shows when a new release is out and installs it. See [Updates from Home Assistant](#updates-from-home-assistant). |
| **Install Updates Automatically** | The device page's switch of the same name: installs a new release overnight. Off unless you turn it on. |
| **Check for Updates** | Checks for a new release right away. |
| **Scroll Speed** | The ticker speed, 1 to 10. The device page calls it **Ticker speed**. |
| **Play Animations** | The Celebrations card's switch for the pixel-art play before a score's splash. See [Play animations](/using/football/#play-animations). |
| **Field View** | The Panel card's **Game board**: on draws a football game in progress as a field, off shows the scoreboard, where a panel starts. See [Field view](/using/football/#field-view). |
| **Ticker Game Leaders**, **Ticker Live Odds**, **Ticker Other Scores** | The Ticker card's switches for the game leaders, the live odds and the other live scores during play. See [The switches](/using/ticker/#the-switches). |
| **WizMote Auto-Discovery**, **WizMote MAC Address**, **Clear WizMote Pairing** | Pairing a WizMote remote: discovery on, the paired remote's address, and forgetting it. See [WizMote remote](/using/remote/). |
| **Reset Wi-Fi** | Restarts the panel into Wi-Fi setup for 15 minutes, for a new router or password. It keeps your settings and saved networks. See [Reset Wi-Fi](/using/buttons-and-resets/#reset-wi-fi). |
| **Factory Reset** | Erases everything, Wi-Fi included, and restarts the panel as it came out of the box. See [Factory reset](/using/buttons-and-resets/#factory-reset). |
| **Can it run DOOM?** | Only on the MoonHub75 firmware, which the Apollo M-1 uses. Starts Pulse Arcade, the Doom engine with Freedoom, on the panel. See [Can it run DOOM?](/using/arcade/). |

<figure class="page-shot">

![The Configuration card for the panel in Home Assistant](../../../assets/ha/ha-configuration.png)

<figcaption>The Configuration card</figcaption>
</figure>

Home Assistant runs **Reset Wi-Fi**, **Factory Reset** and **Can it run DOOM?** the moment you press them, without asking first. Home Assistant loses the panel while it's in setup, after a factory reset until you put it back on your Wi-Fi, and while the arcade runs until the panel is back on Pulse.

**Can it run DOOM?** isn't only in Home Assistant: the device page's **Device** card has a **Start** button for it that asks first. See [From the device page](/using/arcade/#from-the-device-page).

### Diagnostic

| Entity | What it shows |
| --- | --- |
| **Reboot** | Restarts the panel. |
| **IP** | The panel's IP address. |
| **ESPN Data** | How much the panel has downloaded since it started, in MB: the scores, and what F1, Stocks & Crypto, the Flight Tracker and Weather read. The device page calls it **Data used**. |
| **Chip Temperature** | The controller's temperature, the reading the panel uses to dim itself when it runs hot. See [Heat and power protection](/using/brightness-and-clock/#heat-and-power-protection). |
| **WizMote Status** | Whether a remote is paired, or discovery is on. |
| **RSSI** | The Wi-Fi signal. Off by default. |
| **Free Heap (PSRAM)**, **Free Heap (internal)**, **Largest Free Block (internal)** | The panel's free memory, for troubleshooting. Off by default. |

The four marked off by default are there but turned off, so they don't fill your history. To turn one on, open it from the panel's device page in Home Assistant (the Diagnostic card has a link for the entities it hides), open its settings and turn it on. Home Assistant starts showing it after a short wait.

<figure class="page-shot">

![The Diagnostic card with the chip temperature, ESPN data, IP address and Reboot](../../../assets/ha/ha-diagnostic.png)

<figcaption>The Diagnostic card. The IP address here is a sample.</figcaption>
</figure>

### Game Status

**Game Status** changes when a game starts, when someone scores and when it ends, not on every play, so it makes a good trigger and keeps your history small. For a team it reads like:

| When | Game Status |
| --- | --- |
| Before the game | `KC vs BUF \| Sun 3:25 PM`, with the game's name in front for a bowl or a playoff game |
| During it | `Live \| KC 14, BUF 10` |
| At halftime | `Halftime \| KC 14, BUF 10` |
| After it | `Final \| KC 27, BUF 24` |
| Nothing ahead | `No upcoming game` |

Your team comes first. A few things come in front of that line: **Pick a team at** and the address until you've picked one, and in Live games a line like `No live NFL games, showing KC`. While the panel can't read the scores, `| not updating` goes on the end. In Live games it also changes each time the panel moves to another game. Write automations that look for a part of it, like `Live |` or `Final`, rather than matching the whole line.

For a minor league baseball, AHL or ECHL team, **Game Status** follows the game the same way. See [Baseball: minor leagues](/using/minor-league-baseball/) and [Hockey: AHL and ECHL](/using/minor-league-hockey/).

While a golf tour is the team, it's the tournament in one line, like `TOTO Japan Classic | Round 3 | Leader: Iwai -12`, `World Wide Technology Championship | Final | James wins at -20` or `The RSM Classic | Nov 19-22`. See [Golf](/using/golf/).

While a racing series is the team, it's the race weekend in one line, like `MSC Cruises United States Grand Prix | Race | Leader: Antonelli`, `MSC Cruises United States Grand Prix | Final | Antonelli wins` or `NASCAR Cup Series at Miami | Race Sun 3:00p`. It changes with the leader or the session, not on every lap. See [Racing](/using/racing/).

**Game Status** leaves out bets, favorite players' stat lines and the address line the ticker shows after joining Wi-Fi.

<figure class="page-shot">

![Home Assistant's activity list of Game Status changes as a panel in Live games moves between live soccer games](../../../assets/ha/ha-activity.png)

<figcaption>Home Assistant keeps each change of Game Status, which is what an automation reacts to. This panel is in Live games, moving between live matches.</figcaption>
</figure>

### Settings only on the device page

Favorites, the timezone, the other ticker switches, the celebrations, the Live games leagues, the panel layout, **Follow beta** and the newer settings, like the idle display, the night hours, the second area and its **Full screen** switch, favorite players, bets and [Weather](/using/weather/) with its **Weather warnings in the ticker** switch, have no entities. Set them on the device page; **Visit** opens it.

## Names and entity ids

Home Assistant names the device **Apollo Automation Pulse** and the panel's six characters, like `Apollo Automation Pulse 2f6a70`, and each entity's name starts with it, like **Apollo Automation Pulse 2f6a70 Team**. A panel added under that name gets entity ids from it:

| Entity | Entity id |
| --- | --- |
| Power | `switch.apollo_automation_pulse_2f6a70_power` |
| Brightness | `number.apollo_automation_pulse_2f6a70_brightness` |
| Team | `select.apollo_automation_pulse_2f6a70_team` |
| Mode | `select.apollo_automation_pulse_2f6a70_mode` |
| Showing | `select.apollo_automation_pulse_2f6a70_showing` |
| Rotate Displays | `switch.apollo_automation_pulse_2f6a70_rotate_displays` |
| Game Status | `sensor.apollo_automation_pulse_2f6a70_game_status` |
| Last Play | `sensor.apollo_automation_pulse_2f6a70_last_play` |

Use your panel's six characters in place of `2f6a70`. To check an id, open the entity in Home Assistant and look in its settings.

A panel added under its old name, `Game Day Scoreboard 2f6a70`, is renamed `Apollo Automation Pulse 2f6a70` once it updates, unless you renamed it yourself, and its entity ids stay the same, so your automations and dashboards keep working. A panel adopted in ESPHome Device Builder keeps the name Device Builder wrote into its configuration until you change `friendly_name` there.

You can rename the device in Home Assistant at any time. When you do, Home Assistant offers to rename the entity ids to match; renaming them means updating automations that use the old ids.

## Automation ideas

Each example is a whole automation. In Home Assistant, open **Settings → Automations & scenes**, create a new automation, switch it to YAML from its menu, paste the example in, and change `2f6a70` to your panel's six characters. Lights and phones in the examples, like `light.living_room`, are placeholders for your own.

### Turn the panel off at bedtime and on in the morning

A panel you turned off stays off through a restart or an update, but the power coming back after a cut turns it on, so the second trigger turns it off again if that happens in the night.

```yaml
alias: Panel off at night
triggers:
  - trigger: time
    at: "23:00:00"
    id: "off"
  - trigger: time
    at: "07:00:00"
    id: "on"
  - trigger: state
    entity_id: switch.apollo_automation_pulse_2f6a70_power
    to: "on"
    id: restarted
conditions:
  - condition: or
    conditions:
      - condition: trigger
        id: ["off", "on"]
      - condition: time
        after: "23:00:00"
        before: "07:00:00"
actions:
  - choose:
      - conditions:
          - condition: trigger
            id: "on"
        sequence:
          - action: switch.turn_on
            target:
              entity_id: switch.apollo_automation_pulse_2f6a70_power
    default:
      - action: switch.turn_off
        target:
          entity_id: switch.apollo_automation_pulse_2f6a70_power
mode: single
```

With this one on, turning the panel on by hand at night lasts only a moment. To dim the panel at night without Home Assistant, use the device page's **Night hours**; see [Night hours](/using/brightness-and-clock/#night-hours).

### Dim the panel at sunset

```yaml
alias: Panel dim after dark
triggers:
  - trigger: sun
    event: sunset
    id: sunset
  - trigger: sun
    event: sunrise
    id: sunrise
actions:
  - action: number.set_value
    target:
      entity_id: number.apollo_automation_pulse_2f6a70_brightness
    data:
      value: "{{ 40 if trigger.id == 'sunset' else 160 }}"
mode: single
```

A change during the panel's night hours holds until they end, the same as a change on the device page.

### Rotate displays in the evening

Turns **Rotate Displays** on at 5 PM and off at 10 PM. A game you follow still takes the panel while it's on.

```yaml
alias: Panel rotates displays in the evening
triggers:
  - trigger: time
    at: "17:00:00"
    id: "on"
  - trigger: time
    at: "22:00:00"
    id: "off"
actions:
  - action: "switch.turn_{{ trigger.id }}"
    target:
      entity_id: switch.apollo_automation_pulse_2f6a70_rotate_displays
mode: single
```

To put one display up when something happens, like Weather when rain starts, pick it under **Showing** with `select.select_option`. With rotation on, it holds for 5 minutes.

```yaml
alias: Panel shows the weather when it rains
triggers:
  - trigger: state
    entity_id: weather.home
    to: rainy
actions:
  - action: select.select_option
    target:
      entity_id: select.apollo_automation_pulse_2f6a70_showing
    data:
      option: Weather
mode: single
```

### Tell your phone when the game ends

```yaml
alias: Final score to my phone
triggers:
  - trigger: state
    entity_id: sensor.apollo_automation_pulse_2f6a70_game_status
    not_from: ["unavailable", "unknown"]
    not_to: ["unavailable", "unknown"]
conditions:
  - condition: template
    value_template: >
      {% set final = '(^|[|] )Final( [|]|$)' %}
      {% set playing = '(^|[|] )(Live|Halftime) [|]|[|] Leader: ' %}
      {{ trigger.to_state.state is search(final)
         and trigger.from_state.state is search(playing) }}
actions:
  - action: notify.mobile_app_your_phone
    data:
      title: Final
      message: "{{ trigger.to_state.state }}"
mode: queued
```

It looks for `Final` as a part of the line on its own, so a game called the Final Four or a Cup Final doesn't set it off before it starts. The line before must show the game in play, so a panel that restarts after the game, for an overnight update, doesn't send it again. It works for a golf tour or a racing series too, whose line shows a leader during play and says `Final` once the event is over.

### Flash a light when the score changes

```yaml
alias: Flash on a score
triggers:
  - trigger: state
    entity_id: sensor.apollo_automation_pulse_2f6a70_game_status
    not_from: ["unavailable", "unknown"]
    not_to: ["unavailable", "unknown"]
conditions:
  - condition: template
    value_template: >
      {% set new = trigger.to_state.state %}
      {% set old = trigger.from_state.state %}
      {{ 'Live |' in new and 'Live |' in old
         and new | regex_replace('[0-9]+', '#') == old | regex_replace('[0-9]+', '#') }}
actions:
  - action: light.turn_on
    target:
      entity_id: light.living_room
    data:
      flash: short
mode: single
```

Both lines must say `Live` and differ only in their numbers, so the light flashes for a score during play, not when the game starts, when the panel moves to another game in Live games, or when `| not updating` comes and goes. It flashes for either team's score. `flash` only works on a light that can flash.

### Watch every live game on Sundays

```yaml
alias: Live games on Sunday
triggers:
  - trigger: time
    at: "12:00:00"
    id: sunday
  - trigger: time
    at: "23:30:00"
    id: back
conditions:
  - condition: time
    weekday: sun
actions:
  - action: select.select_option
    target:
      entity_id: select.apollo_automation_pulse_2f6a70_mode
    data:
      option: "{{ 'Live games' if trigger.id == 'sunday' else 'My team' }}"
mode: single
```

The options must be written exactly as the **Mode** list has them. Changing the mode turns the panel on if it was off. To switch the team in My team instead, use `select.apollo_automation_pulse_2f6a70_team` with an option like `NFL: Kansas City Chiefs`.

## Updates from Home Assistant

The **Firmware** entity is the same update the device page offers. The panel checks for a new release every 6 hours, and Home Assistant then shows it as an update for the panel, with an **Install** button. Installing from Home Assistant is the same as **Install** on the device page: the panel downloads the release, restarts on it, and keeps your settings.

- **Install Updates Automatically** installs new releases overnight, between 3 and 5 AM, never during a live game you follow.
- **Check for Updates** checks right away, instead of waiting for the next check.
- With **Follow beta** on in the device page's Device card, **Firmware** offers the latest beta instead.

See [Firmware updates](/using/updates/) for how updates install and what happens if one fails.

## Bluetooth setup from Home Assistant

If Home Assistant has Bluetooth, built in or through a Bluetooth proxy near the panel, it can put a new panel on your Wi-Fi: **Improv via BLE** lists the panel under **Discovered** while it shows its setup steps. Once the panel is on your Wi-Fi, Home Assistant discovers it as an ESPHome device; carry on from [Add the panel](#add-the-panel). See [Or set it up from Home Assistant over Bluetooth](/get-started/setup/#or-set-it-up-from-home-assistant-over-bluetooth).

## Adopting it in ESPHome Device Builder

You don't need this to use the panel in Home Assistant. If you run ESPHome Device Builder (the ESPHome add-on in Home Assistant, or ESPHome's dashboard on a computer) and want to add your own lines to the firmware, it can adopt the panel. You then build and install the panel's firmware from Device Builder.

1. Open Device Builder with the panel on the same network. It shows the panel as discovered, with a button to adopt it (newer versions word it as taking control).
2. Press that button and confirm. Device Builder writes a short configuration that pulls the panel's firmware from the [firmware repo](https://github.com/ApolloAutomation/gameday-scoreboard-main), and adds your Wi-Fi from its secrets and a new encryption key for the ESPHome API.
3. Install it when Device Builder offers to, and pick the wireless install. Device Builder builds the firmware and sends it to the panel, which restarts with the same name.

The adopted firmware has an API key, so Home Assistant needs that key to stay connected. With Device Builder running as a Home Assistant add-on, Home Assistant gets the key from it. Otherwise Home Assistant asks for it: the key is in the panel's configuration in Device Builder, under `api:`.

Device Builder builds from the firmware repo's `main` branch, which the releases come from, with its own ESPHome version, so keep Device Builder up to date. To update an adopted panel, install it again from Device Builder. Leave **Install updates automatically** off (see [Firmware updates](/using/updates/)): a release installed from the device page or from the **Firmware** entity puts the prebuilt firmware back, without the key or your changes, and Home Assistant then asks you to set up the connection again.

To build the firmware yourself from its YAML instead, see [Build it yourself](/diy/build-from-source/).

## Messages, alerts, timers, tiles and calendar

:::note[Coming in the next release]
Home Assistant can put things on the panel too: a message from an automation, an alert that stays in the ticker, a timer counting down, a page of values like the temperature inside, and today's calendar. They come through **actions** the panel adds to Home Assistant. In **Settings → Automations & scenes**, or under **Developer tools → Actions**, they're listed as `esphome.` and the panel's name, like `esphome.gameday_2f6a70_show_message`.

None of these light a panel you turned off with **Power**, and a restart or an update leaves it dark too. Turn **Power** on first if an automation's message has to be seen.

During the [night hours](/using/brightness-and-clock/#night-hours) only an alert sent with `set_night_alert` shows: a message that comes in then is dropped, a timer runs on without lighting the panel, and other alerts wait for the morning.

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
| `set_night_alert` | The same as `set_alert`, for something you can't miss: it shows during the night hours too, and keeps the panel lit for it. |
| `clear_alert` | Takes the alert with that `name` down, or every alert with an empty name. |

- Each alert leads the ticker in its color, with its small icon in front, like **Package out front**, on the game board and on every page with a ticker. Two or more go newest first.
- While one or more is up, a small dot in the newest alert's color sits at the right end of the ticker, and the ticker stops just short of it.
- During play in a game you follow, the ticker keeps the game and only the dot shows. The alert's words come back at a break, between periods, at halftime and before and after the game.
- Pages that use the bottom row for their own words, like **My teams** with its next game, leave alerts and the dot off while they show.
- Up to four can be up at once; a fifth takes the place of the oldest.
- Alerts don't show during the night hours, and come back after them if they're still up. One sent with `set_night_alert` does show: with **Dark at night** on, the panel stays lit at the night brightness, with the clock and the alert, until the alert is cleared, then goes dark. The clock's ticker leaves out the next game meanwhile, so the alert has it to itself. It doesn't light a panel you turned off with **Power**. Sending the same name with `set_alert` makes it a usual alert again.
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

The panel treats your home network as trusted: Home Assistant and the device page both connect without a password or a key. Anyone on your Wi-Fi can change its settings. Don't expose it to the internet or forward a port to it.

## Troubleshooting

### The panel shows as unavailable

Home Assistant can't reach the panel. Check that it's plugged in and on your Wi-Fi: it shows its address each time it starts lit. A panel you turned off with **Power** starts dark, so hold its button for about 2 seconds to light it and see the address. Turning it off with **Power** doesn't do this, since it stays connected with its lights off.

If your router gave the panel a new address, Home Assistant usually finds it again by its name within a few minutes. If it doesn't, for example because mDNS is blocked on your network, add it by its new address the way [Not discovered?](#not-discovered-add-it-by-address) describes: Home Assistant recognizes the panel and points the one it already has at the new address. Reserving the address in your router stops it changing; see [The address can change](/using/wifi/#the-address-can-change).

### It asks for an encryption key

The prebuilt firmware has no key, so Home Assistant only asks for one if the panel runs firmware you built or adopted with a key. The key is in that configuration, under `api:`. See [Adopting it in ESPHome Device Builder](#adopting-it-in-esphome-device-builder).

### Improv via BLE shows up under Discovered

The panel is waiting for Wi-Fi, for example after **Reset Wi-Fi**, and Home Assistant can see it over Bluetooth. Use it to put the panel on your Wi-Fi, or ignore it: it goes once the panel is back on.

### The panel shows its old name

A panel added under its old name keeps it until it updates; see [Names and entity ids](#names-and-entity-ids).

### Entities are missing

**RSSI** and the three free memory sensors are off by default; see [Diagnostic](#diagnostic) to turn them on. **Microphone Enabled** is only on the MoonHub75 firmware, and so is **Can it run DOOM?**. Many settings have no entity at all; see [Settings only on the device page](#settings-only-on-the-device-page). An entity that showed up after an update appears once Home Assistant reconnects to the panel.

### Removing the panel from Home Assistant

Open **Settings → Devices & services**, then **ESPHome**, open the menu (three dots) next to the panel's entry, and delete it. The panel itself keeps working as before. If Home Assistant discovers it again later, ignore the card or add it back.
