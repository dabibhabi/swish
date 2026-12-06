# Ambition 6: what players and reviewers say, and what Swish should take from it

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **Labels.** *Fact*: scores and quotations as recorded on Wikipedia or a named outlet. *Reported*: secondary
> round-ups of reviews, which I could not check against every original. *Community*: players. Reddit is blocked
> for Claude, so the community evidence here is thin until the owner pastes more
> ([reddit-todo.md](../reddit-todo.md), group 6).

This page builds on, and does not repeat, the forum evidence already gathered one week after GTA VI's launch:
[what players saw](../../research/traffic-ai/community/README.md) (lane discipline, police, density, complaints).

## In plain words

Three games, three lessons. **GTA VI** is the best-reviewed game ever, and reviewers still repeat the same few
complaints: the frame rate, the pacing, missions on rails. **Hot Pursuit** was loved for the feeling of the
chase and criticised for giving no reason to explore its world. **Project Cars** was praised when it simulated
deeply, punished for bugs, and lost most of its buyers when its third game dropped the simulation.

For Swish the pattern is clear: people forgive a small game that does one feeling very well, and they notice
when the systems under the picture are not real.

## The three games

### GTA VI (2026)

| | | Label | Source |
|---|---|---|---|
| Score | 99 on Metacritic, tying the highest ever; no mixed or negative critic reviews | Fact (several outlets) | [Variety](https://variety.com/2026/gaming/news/gta-6-reviews-highest-rated-video-game-1236951803/), [Notebookcheck](https://www.notebookcheck.net/GTA-6-reviews-award-99-Metacritic-score-topping-GTA-4-to-become-Rockstar-s-top-rated.1453363.0.html) |
| User score | Much lower and disputed, about 4.9 to 5.6; Metacritic removed reviews posted before anyone could play | Reported | [ynet](https://www.ynetnews.com/tech-and-digital/article/b142ougj7l) |
| Praised | The world, the two leads, and the driving. IGN is quoted calling car handling the strongest in the series | Reported (round-ups) | [The Review at NYU](https://thereviewatnyu.com/blog/gta-6-reviews-roundup), [Output Lag](https://outputlag.com/featured-slider/gta-6-review-roundup/) |
| Criticised: frame rate | The 30 fps cap is the most repeated complaint; several reviews saw dips below it | Reported | same |
| Criticised: pacing | A slow opening and a back half that loses momentum, in about half the reviews one round-up counted | Reported | same |
| Criticised: missions | Still scripted. Game Informer, with a 10/10, is quoted: many missions "feel a bit on rails" | Reported | same |
| Criticised: controls | Fiddly combat and weapon wheel; motorbikes handle stiffly; no mission replay | Reported | same; [The Loadout](https://theloadout.com/gta-6-review) |
| Players, one week in | Traffic far denser, roads narrower; cars still jam and deadlock; police arrive too fast; strong rubber-banding in races is widely disliked; one player saw no effect of rain on grip | Community | [existing research](../../research/traffic-ai/community/README.md) |

### Need for Speed: Hot Pursuit (2010) and later

| | | Label | Source |
|---|---|---|---|
| Score | 89 (PS3), 88 (Xbox 360), 86 (PC); Best Racing Game at E3 2010; a BAFTA for Autolog | Fact | [Wikipedia](https://en.wikipedia.org/wiki/Need_for_Speed:_Hot_Pursuit_(2010_video_game)) |
| Praised | IGN: "pure over-the-top driving entertainment. The cars and environments are gorgeous, the crashes are spectacular". GameSpot: it "keeps you glued to the TV and on the edge of your seat regardless of which side of the law you're playing on" | Fact (quoted there) | same |
| Praised | Playing both sides: "you're getting two games in one" (Electronic Gaming Monthly) | Fact | same |
| Criticised | VideoGamer: "There's still something missing, though - a reason to explore the open world" | Fact | same |
| Later games | Need for Speed Unbound (2022) scored 77; reviews call it fast and stylish. That is 11-12 points under Hot Pursuit | Fact | [Wikipedia](https://en.wikipedia.org/wiki/Need_for_Speed_Unbound) |

### Project Cars (2015-2020)

| | | Label | Source |
|---|---|---|---|
| Project Cars 2 score | 82 to 84 on Metacritic | Fact | [Wikipedia](https://en.wikipedia.org/wiki/Project_CARS_2) |
| Praised | IGN (9.2): "about as good as real racing gets right now". Edge: no racer "seems so willing to let the player set the rules of the road" | Fact | same |
| Criticised | GameSpot (7/10): "a brilliant simulation racer provided you're playing with a wheel", but "a bug or moment of AI madness will disrupt the whole thing and more often than not, it will" | Fact | same |
| Project Cars 3 score | 69 to 70; under half of critics recommend it | Fact | [Wikipedia](https://en.wikipedia.org/wiki/Project_CARS_3) |
| What changed | It dropped tyre wear, fuel and pit stops, which "prompted criticism from fans". IGN: it "abandons the sim racing sensibilities" and never "feels like an actual sequel" | Fact | same |
| Result | At launch it sold 86 % less than the previous game (physical sales charts). A 2026 GameSpot headline reports it being delisted, "marking the end of the racing franchise" | Fact (as recorded there) | same |

## What this means for Swish

Each line is my reading, tied to a row above.

| Lesson | Evidence | What Swish does about it |
|---|---|---|
| **A steady frame rate is a feature people review** | GTA VI's most repeated complaint, at a 99 score | Keep 60 fps as the default. Treat 30 fps with blur as a cinema or photo mode only ([performance](../performance/README.md), [chases](../chases/README.md)) |
| **One strong feeling beats a big list** | Hot Pursuit: 89 for the chase alone, with almost no story | Swish is a rainy night drive. Rain, light and the chase are the product; do those before breadth |
| **A world needs a reason to be driven** | Hot Pursuit's one common criticism | The 30-mile corridor needs things to do on it: traffic to thread, a pursuit to escape, weather that passes. That is the order already planned |
| **Simulate what the player can feel** | Project Cars 2 praised for depth; one GTA VI player noticed rain did not change grip | Swish's rain already changes grip from the same wetness the picture uses. The water-strip idea makes that visible ([rain](../rain/README.md)) |
| **Do not remove depth your players came for** | Project Cars 3 sold 86 % less at launch | Add arcade drama (cutaways, roadblocks) as options on top of the honest physics, never in place of it |
| **AI that misbehaves spoils everything else** | Project Cars 2: "a moment of AI madness"; GTA V and VI: jams and deadlocks | A stuck-car watchdog and safe lane changes belong in the first traffic slice ([traffic](../traffic/README.md)) |
| **Players hate catch-up they can see** | GTA VI's race rubber-banding | Pace far units only; never change grip or power near the player ([police](../police/README.md)) |
| **Scripted moments get noticed** | GTA VI missions "on rails" | Prefer systems that make moments (traffic waves, a search that spreads along the roads) to scripted ones |
| **Small rough edges cost stars** | Project Cars 2's bugs; GTA VI's fiddly controls | Keep the test suite green and fix the audit's "must fix" items before adding breadth |

## A short list for the wishlist

Three things the reviews say people remember, in the order Swish could show them:

1. **The look of a chase at night in the rain**: the pursuit camera and blur toggle (1 day).
2. **Traffic that never pops in and never jams** (the first traffic slice).
3. **Water that is where the road dips**, and grip that follows it.

## Open questions

- The GTA VI praise and criticism come from round-up sites, not the original reviews. Counts such as "half the
  reviews" are those sites' own.
- Player opinion is under-sampled: one Reddit thread and one ResetEra thread. Group 6 of the Reddit list
  ("biggest disappointment", "what GTA 6 does better than GTA 5") would fix that.
- Nothing here measures what *you* like. Which of these games you have played is on the
  [context to-do](../context-todo.md).
