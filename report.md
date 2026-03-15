# Simulation Report
https://github.com/user-attachments/assets/017584c8-07a3-42e1-b7f8-3166175f5efa
## Overview

This report documents the behaviour, mechanics, and observed dynamics of the Neural Ecosystem simulation. The goal is to make the attached video fully legible to someone who has never seen the source code — explaining what every visual element means, how the biological rules work, and what the long-run population dynamics tell us.

---

## Visual Guide

### The world

The background is a tiled grid of slightly varied green (spring/summer), orange-brown (autumn), or blue-grey (winter) rectangles. The colour of each tile is determined by a deterministic hash of its grid coordinate so the terrain looks varied but never changes — there is no procedural heightmap, just visual texture.

### Water pools

Blue circles scattered across the world. The concentric rings (dark blue outer, lighter teal inner) are purely cosmetic. Any agent whose centre overlaps the pool boundary is considered to be drinking and has thirst restored at 35 units/second. Agents outside the pool but within their field of view will steer towards the nearest pool when thirsty.

### Plants (Flora)

Small circles that grow from near-invisible sprouts into full-sized plants. The colour transitions with the season:

| Season | Mature plant colour |
|--------|-------------------|
| Spring | Soft green |
| Summer | Teal |
| Autumn | Peach/orange |
| Winter | Muted grey-blue |

The radius of a plant scales with its `growth_stage` (0 → 1). Only fully or partially grown plants contribute nutrition when eaten; a tiny sprout gives very little energy. Plants do not regrow once eaten — the world continuously spawns new ones at a rate that depends on the season.

### Agents (Fauna)

Each creature is drawn as a layered circle:

| Element | Meaning |
|---------|---------|
| **Outer colour** (sky-blue → red gradient) | Diet: pure blue = full herbivore, pure red = full carnivore, purple/mauve shades in between = omnivore |
| **Inner dot** | Vitality — blends from dark red (low energy + low health) to pale rose (healthy and well-fed) |
| **Small line from centre** | Direction of current velocity (the "nose") |
| **Sapphire ring around body** | Agent is critically thirsty (thirst < 25 % of maximum) |
| **Green ring around body** | Agent is currently in a social/herding state |
| **Small red dot offset above-right** | Agent is currently infected |
| **Circle size** | The `size` trait — carnivores start larger; offspring can mutate to be bigger or smaller over generations |

---

## Biological Mechanics

### Metabolism and needs

Every agent has three resources: **energy**, **thirst**, and **health**, each with a personal maximum (typically 100).

- **Energy** drains continuously based on body size (`size × 0.09 × season_multiplier`) plus a movement cost proportional to current speed. Running fast is expensive.
- **Thirst** drains based on size and the seasonal heat multiplier (summer is 1.6×, winter 0.5×).
- If thirst hits zero, health drops at 9 HP/s. If energy hits zero, health drops at 11 HP/s.
- If health falls to zero the agent dies. If the agent was infected at death, it counts as a disease death; otherwise it counts as starvation.
- When healthy and not critically hungry or thirsty, health slowly regenerates at 1.8 HP/s.

### Eating

**Herbivores** (diet < 0.75) can eat plants. On contact (distance < agent radius + plant radius) the plant is destroyed and its `nutritional_value × growth_stage` is added to the agent's energy.

**Carnivores and omnivores** (diet > 0.2) can eat smaller agents. The predator must be at least 15 % larger in `size` than the prey. On contact the predator gains `prey.energy × 0.5 + prey.size × 9` energy — larger, healthier prey is worth more. Prey that is still alive but within the predator's field of view will be chased.

### Reproduction

An agent reproduces asexually (no partner required) when all of the following are satisfied:

- Age > 12 % of maximum lifespan (prevents newborns from immediately breeding)
- Energy > 55 % of maximum (herbivores) or 80 % (carnivores — harder to reach)
- Health > 50 % of maximum
- Thirst > 35 % of maximum
- Not currently infected

The parent pays an energy cost (25 % of max for herbivores, 45 % for carnivores). The offspring appears within 4 pixels of the parent and inherits a mutated copy of all traits.

### The neural brain

Every agent has a tiny 6→8→5 feedforward neural network. It is evaluated once per update tick. The six inputs it receives are:

1. How close is the nearest food? (1 = right on top of it, 0 = at the edge of vision or not found)
2. How close is the nearest threat?
3. How close is the nearest water?
4. Current energy as a fraction of maximum
5. Current thirst as a fraction of maximum
6. Current health as a fraction of maximum

The five outputs each drive one behavioural tendency:

1. **Food drive** — scales the steering force toward the nearest food source
2. **Flee drive** — scales the force away from threats; activates if output > 0.22
3. **Water drive** — scales the force toward nearest water; activates if output > 0.55 or thirst is critical
4. **Social drive** — scales the force toward the average position of nearby similar agents (flocking)
5. **Wander noise** — adds random jitter to movement, preventing agents from getting stuck

All outputs are passed through a sigmoid function so they land in [0, 1]. The hidden layer uses leaky ReLU. Weights and biases are random at birth and perturbed on reproduction.

### Disease

A single herbivore is marked infected at simulation start. While infected:
- Health drains at 2.5 HP/s
- Movement speed is reduced to 65 %
- The agent can infect neighbours within ~3 px of physical contact at roughly 0.4 % probability per frame
- After 20 s of infection the agent recovers and gains 18 s of immunity

This creates local outbreaks — a dense group is far more vulnerable than a dispersed population.

---

## Initial Conditions

| Entity | Count at start |
|--------|---------------|
| Water pools | 7 (random position and radius 22–50 px) |
| Plants | 300 |
| Herbivores | 90 (diet_kind = 0.0) |
| Carnivores | 5 (diet_kind = 1.0) |

One of the 90 herbivores is immediately infected. All agents have random brain weights drawn uniformly from [−1, 1]. There is no warm-up period — competition begins from frame one.

The imbalance (90 prey vs 5 predators) is intentional. Predators are rare apex agents; if they were seeded at parity they would eat the herbivore population into collapse before any evolutionary pressure could develop.

---

## Observed Dynamics

### Early phase

The herbivore population grows quickly because plants are plentiful and there are almost no predators. The initial disease spreads through the dense starting cluster, causing a visible spike in yellow-tinted agents and a short mortality bump. Most agents survive and gain immunity, slowing the spread.

Carnivores struggle at first — five individuals in a large world means hunting is unreliable. Some die of energy starvation before the prey population is dense enough to sustain them. If all five die before reproducing, the simulation becomes a purely herbivore+plant system; if even one reproduces, the carnivore line survives.

### Seasonal transitions

When summer arrives, the thirst drain rate jumps to 1.6×. You can see agents converge on water pools much more urgently — the sapphire thirst-rings become common, and mortality from dehydration ticks upward. Plants grow faster in spring but slow to nearly nothing in winter, which starves a fraction of the herbivore population each year and drives the characteristic population oscillation visible in the graph.

### Population cycles

The graph on the right side of the screen shows herbivore count (blue line) and carnivore count (red line) over the last 150 seconds. A classic predator–prey (Lotka–Volterra-like) cycle typically emerges within two to three full season cycles:

1. Herbivores thrive → carnivores multiply
2. Carnivores over-hunt → herbivore population crashes
3. Carnivores starve → their numbers fall
4. Herbivores recover with reduced predation pressure
5. Repeat

The period and amplitude of these cycles shift as the populations evolve — faster carnivores produce sharper crashes; herbivores that evolve larger FOV detect threats earlier and reduce hunt success rates.

### Evolution in traits

The EVOLUTION section of the UI tracks the averaged speed, sight radius, and body size for each dietary group across living agents. Over many generations:

- **Herbivores** tend to evolve higher FOV (better early predator detection) and moderate speed. Very large size is punished by metabolic cost.
- **Carnivores** tend to evolve higher speed (needed to close the gap on prey) and larger size (required to be 15 % bigger than prey for a kill).
- **Diet drift** — because `diet_kind` is mutated by ±0.11 per reproduction, agents near 0.5 (omnivores) can drift toward either extreme. Omnivore counts tend to be low because they compete with specialists on both ends without being the best at either.

### Disease waves

If the infected individual manages to pass the disease into a dense cluster before recovering, secondary waves occasionally wipe out 10–20 % of the herbivore population. This selects indirectly for agents that wander more (less cluster time) — social flocking and disease spread are in tension.

---

## What the simulation shows

Even without any explicit fitness function or reward signal, the agents self-organise into ecologically coherent behaviour: herbivores flock loosely near water and plants, flee from carnivores, and avoid infected neighbours; carnivores ambush isolated individuals; the population graph shows real oscillation. The neural brains are not trained — they evolve, and the pressure is pure survival. This demonstrates that even very shallow networks combined with mutation-based selection can produce rich, stable emergent behaviour.
