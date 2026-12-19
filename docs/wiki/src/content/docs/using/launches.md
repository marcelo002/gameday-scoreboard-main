---
title: "Rocket launches"
description: "The next rocket launch from the site you pick, as an idle page or a display, and a countdown that takes over the board before liftoff, with which way to look from home."
sidebar:
  order: 10.95
---

:::note[Coming in the next release]
Rocket launches is new in the next release.
:::

Rocket launches shows the next launch from a launch site you pick, like Cape Canaveral and Kennedy in Florida. It can be a page between games, a display on the main board or in the second area, and a countdown that takes over the board before liftoff so you can go outside and watch. The schedule comes from [The Space Devs](https://thespacedevs.com/llapi)' free Launch Library 2. There's nothing to sign up for.

## Set it up

The device page has a **Rocket launches** card:

| Setting | What it does |
| --- | --- |
| **Launch site** | Where the launches you follow lift off: **Florida: Cape Canaveral and Kennedy** (to start with), **California: Vandenberg**, **Texas: Starbase and Van Horn**, **Virginia: Wallops**, or **Anywhere in the world**. |
| **Countdown on the board** | How long before liftoff the countdown takes over the board: **Off** (to start with), **10 minutes**, **30 minutes**, **1 hour** or **2 hours before**. Only launches that are Go with a time to the minute. |
| **Only launches that are Go** | On to start with: launches still marked TBD (to be determined) or TBC (to be confirmed) are skipped. Holds and scrubs still show. |
| **During a game** | When a game you follow is on: **The ticker only** (to start with) puts the countdown in the ticker, and **Take over the board** shows it in place of the game. |
| **After liftoff, show for** | How long "LIFTOFF" stays up after T-0, with the direction to look: **2**, **5** (to start with) or **10 minutes**. |
| **Light the panel at night** | On to start with: the countdown lights the panel during the night hours, even with **Dark at night** on, at the night brightness. Off: the countdown waits for the night hours to end. |
| **Launch day in the ticker** | Off to start with. On launch day, the ticker mentions the launch, like **Falcon 9 tonight 3:53 AM, Go**. |
| **In Rotating, show the page** | How close the next launch has to be before Rotating shows the page: **1 day before**, **2 days before** (to start with), **3 days before** or **1 week before**. Until then, Rotating skips the page. |

The line at the bottom of the card says what comes next, like **Next: Falcon 9, Amazon Leo from CCSFS SLC-40, Sat 3:53AM, GO. 48 miles E of home.** The direction and the distance need the home you set for the [Flight Tracker](/using/flights/) or [Weather](/using/weather/).

To put the page on the panel between games, pick **Rocket launches** under **Idle display**, or turn on **Rocket launches** under **Rotating**. See [When nothing is on](/using/modes/). You can also pick **Rocket Launches** under **Showing**, or under **Shows** for the second area.

## The page

The page shows the next launch:

- The rocket, like **FALCON 9**, and its status beside a rocket: **GO** in green, **TBD** in gray, **HOLD** in amber.
- The mission, like **Amazon Leo**.
- When: the day and time within six days, like **Sat 3:53AM**, or the date further out, like **Sat Dec 19**. A launch with only a rough date shows what's known, like **December** or **2027**.
- How long until then, like **in 9d 1h**, or **NET** ("no earlier than") for a rough date.

The ticker along the bottom names the rocket, the mission, the launch site and the pad, like **Falcon 9, Amazon Leo from CCSFS SLC-40**. **CCSFS SLC-40** is Cape Canaveral Space Force Station's Space Launch Complex 40, and **KSC LC-39A** is Kennedy Space Center's Launch Complex 39A.

With no launch coming up from your site, Rotating skips the page. It also skips the page until the next launch is as close as **In Rotating, show the page** says, 2 days to start with. With **Only launches that are Go** on, that's the next Go launch. Picking **Rocket launches** alone under **Idle display** always shows the page.

With **Rotate displays** on under **On the panel**, **Rocket Launches** takes a turn on the main board too, with its own tick and time. It follows the same rule: it gets a turn only once the next launch is as close as **In Rotating, show the page** says, and it's skipped until then. See [Rotate displays](/using/device-page/#rotate-displays).

## The countdown

With **Countdown on the board** set, a launch that's Go takes over the board for the time you picked before liftoff:

1. **The countdown**: the rocket and **T-42:18**, with **GO** and the direction to look, like **Look ENE**. The ticker below names the mission and the pad.
2. **The last minute**: big yellow seconds, like **0:09**.
3. **Liftoff**: **LIFTOFF**, the direction to look and how far the pad is, like **52 mi away**, for the **After liftoff, show for** time. Then the panel goes back to what it was doing.
4. **Hold or scrub**: when the launch is put on hold, the board says **HOLD**. When its time moves later during the countdown, it says **SCRUB** and the next try, like **Sun 3:53AM**, for 10 minutes, then the new countdown starts in time.

The countdown also leads the ticker, like **Falcon 9 liftoff in 42 min, look ENE**, so you see it during a game with **During a game** on **The ticker only**. Pages that use the bottom row for their own words, like **My teams** with its next game, leave the launch line off while they show. A message or a timer from Home Assistant shows over the countdown while it's up.

## How often the panel checks

The panel reads the schedule once an hour, and every 10 minutes in the 2 hours before a launch with a time to the minute. That stays well under the free service's limit of 15 reads an hour. With **Rocket launches** on under **Rotating**, it keeps reading while the page is skipped, so the page comes up on time.
