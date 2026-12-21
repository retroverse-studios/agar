# How AI was used to make Agar

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## What generative AI models did

- Wrote the 6507 assembly in [`src/`](src/): the shelf, the pour, the jar and its tools, moss and mites, the arena and the lab.
- Wrote the Python version in [`sims/`](sims/), which is the rule book the cartridge is tested against, and the two browser pages there: the culture lab and the breed and battle prototype.
- Wrote the tests in [`tests/`](tests/) and `sims/`, and the tools in [`tools/`](tools/) that make the cartridge's tables and take its screenshots.
- Drafted the documents: the brief, the spec, the list of decisions, the draft manual section and the README.
- Built the landing page ([`index.html`](index.html)) and the page round the browser player in [`play/`](play/).

The pictures in `docs/img/` are screenshots of the cartridge and the Python version. There is no drawn artwork and no sound yet.

The cartridge is built on the lab kit, copied into [`kit/`](kit/) from [atari-lab-kit](https://github.com/retroverse-studios/atari-lab-kit). The kit is also my project and was also made with generative AI models.

## What I did

I directed the work and made the choices about what Agar is. [`docs/decisions.md`](docs/decisions.md) records them, among them that Agar is a bench of experiments and not a pet, and that it is heading for breed and battle. I am a long-time watcher of the scene, not a 2600 expert. I check the work by playing it. I do not review the code line by line; the automated checks below do that job.

## The song

*Born by the Lamp*, the song on the game's page, is not in the cartridge. Generative AI models wrote its words, from the brief and the README, and made its music and singing. Michael Borck picked it by ear from three takes. [How the song was made](https://third-voice.retroverse.studio/making-of.html) is told in the Third Voice project, which keeps a song for each game.

## The trailer

The trailer at the top of the game's page was made with [Trailerwright](https://github.com/retroverse-studios/trailerwright). The gameplay in it is recorded from the cartridge, played by a program. Generative AI models wrote the narration and made the paintings, the music and the voice. Michael Borck chose the style, watched the first versions of the studio's trailers and asked for changes. [How the trailers are made](https://trailerwright.retroverse.studio/making-trailers.html).

## What AI did not make

The tools the cartridge is built and run with were written by people: the [dasm](https://dasm-assembler.github.io/) assembler and the [Stella](https://stella-emu.github.io/) emulator. The browser player in `play/` is Stellerator, from the [6502.ts](https://github.com/6502ts/6502.ts) project by Christian Speckner and contributors, release 1.1.2, used unchanged.

The ideas are older than this project. The Game of Life is John Horton Conway's, from 1970, brought to the world by Martin Gardner. The sums for hunters and hunted are Alfred Lotka's and Vito Volterra's. Moss and mites is a rough cousin of their equations, not a model of them.

## How the work is checked

- I have played Agar in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, at each stage as it was built. I also have an UnoCart and a Wi-Fi cartridge, and will test on those next.
- The Python version is the rule book. The tests play the cartridge in the kit's model of the console's 6507 and compare it with the rule book: the jar cell for cell after every generation and after every drop of water, cut and lid, for the moss, for moss and mites, and for matches in the arena. The lab's wild samples and crosses are held to the rule book in the same way.
- The same tests check that every frame is 262 TV lines and that nothing reads or writes where it should not.
- One test compares the jar's picture dot for dot with a screenshot from an emulator built on 6502.ts. That emulator is not in this repo, and without it the test is skipped.
- The Python rules and the browser prototype's rules have checks of their own. `make test` runs all of them.
- The model of the console that most tests run in is part of the kit, so it too was made with generative AI models.

Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/agar/issues) or send a pull request.

## The project history

Every commit so far carries a co-author line that names the model which helped. Treat the whole of Agar as made with AI help.
