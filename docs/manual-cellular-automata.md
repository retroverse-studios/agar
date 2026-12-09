# Living patterns: a section for the manual

Draft, 2026-11-30. Facts marked **(check)** are from memory and need a source before this is printed.

## A grid that runs itself

A cellular automaton is a grid of cells. Every cell looks at its eight neighbours and follows the same small rule to decide what it becomes next. Then all the cells change at once, and the grid takes a step.

Nobody steers it. The patterns you see, the blobs that crawl, the waves that spiral, the fronts that creep, are not written anywhere in the rule. They come out of millions of small local decisions.

John Conway's Game of Life, from 1970, is the famous one. A cell is born with exactly three neighbours and survives with two or three. Out of that come still shapes, blinking shapes, and gliders that walk across the grid.

## Hunters and hunted

In the 1920s Alfred Lotka and Vito Volterra each wrote down a pair of equations for predators and their prey. Prey multiply. Predators eat prey and multiply. Predators that find nothing starve. The equations say both numbers rise and fall for ever, with the predators always a little behind: lots of prey, then lots of predators, then few prey, then few predators, and round again.

Those equations count totals. They have no space in them: every predator can reach every prey at once.

Moss and mites puts the same idea on a grid. Moss spreads into empty cells beside it. A mite next to moss may eat it and take its place. Mites die by chance. Now a mite can only eat what is next to it.

**What space changes.** In the lab the first boom and crash is just what Lotka and Volterra predict. After that the totals settle into a fairly steady mix, because the jar breaks up into patches: moss recovering here while mites are eating it out over there. The patches are out of step, so the totals even out.

Ecologists found this in real animals. In 1958 Carl Huffaker raised plant-eating mites and the predatory mites that eat them on oranges spread across trays **(check)**. With everything close together, the predators ate every prey and then starved. Spreading the oranges out, with barriers and little posts the prey could launch from, kept both going through several rises and falls **(check)**.

## Two that compete

Red against blue is a different fight. Both kinds spread into empty space, and a cell touching the other colour may die. Neither eats the other.

Give them exactly the same chances and they hold a wobbling front for as long as you like. Give one of them any edge, even dying an eighth less often, and it wins every time in the lab. A small edge only makes the win take longer.

That is the idea ecologists call competitive exclusion, often tied to Georgy Gause's experiments with tiny pond animals in the 1930s **(check)**: two kinds that need exactly the same thing cannot live side by side for ever. One wins, unless something stops it.

## Three in a circle

In rock, paper, scissors each kind beats the next: paper takes over rock, scissors take over paper, rock takes over scissors. No kind is best, so none can win outright.

Let a cell give way to a single neighbour and the dish is a fine, restless speckle. Make it wait for three neighbours that beat it and spirals form. This rule is David Griffeath's "313", from his studies of cyclic cellular automata **(check the name and date)**. Now the three totals rise and fall in turn.

Real life has these circles. Some strains of the bacterium *E. coli* make a poison, some resist it, and some do neither; in a 2002 experiment all three lasted when they grew on a plate where each touched only its neighbours, and one won when they were mixed in a flask **(check: Kerr and others, Nature)**. In the lab, rock, paper, scissors lasts in the big jar but in a small flask one kind sometimes dies out and the circle breaks.

## What this is, and is not

Everything here is a toy. The chances are halves and quarters because that is what a 1977 console can work out quickly. It shows ideas: booms and crashes, patches, fronts, circles, and how much space changes things. It does not predict what any real animal will do.

## How the console keeps up

An Atari 2600 has no time to spare. While it draws the picture it can do little else, so the cartridge has ways to go faster:

- **Time lapse** turns the picture off and only works out the sums. Hold fire to look. It is two and a half to three times as fast.
- **Half the rows** would work out every other row each step. The grid would change half as much each step, twice as often. The cartridge does not do this yet.
- **A smaller vessel** has fewer cells to work out.
- **Simple questions are cheap.** "Is any neighbour a mite?" is quick for the console. "How many neighbours are rock?" means adding up, and costs more. That is why the spirals are dearer than the speckle.

## How this was made

A Retroverse Studios project by Michael Borck. The code, the tools that check it and the documents, this manual among them, were written with generative AI under his direction.
