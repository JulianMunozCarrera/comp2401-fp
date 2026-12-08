# Final Project: Simulating the Hunt

Partner #1: Julian Munoz (101345740) 
Partner #2: Christopher Neville (101372372)

- Julian worked on the building (loading, printing and rejecting bad `.bldg` files), the crew in a growable array and cleanup, the shared room functions (place, enter, leave, exit, haunt), the ghost, the results printout, and Part B threads with the room and case board locks (also worked on a bit of the semaphores with Christopher).
- Christopher worked on the hunters (placement, movement, the breadcrumb trail, searching, fear and exits), the van (device checkout and return, reporting, identifying the ghost), the sequential round loop, and the Part B device semaphores.

In summary, the program simulates a ghost hunt, meaning it loads a building and a crew from binary files, then a ghost wanders the building leaving evidence while hunters search it with devices from the van, until they identify the ghost, get too scared, or run out of time at dawn. It runs one turn at a time, or with `--threaded`, one thread per entity.

## Building and Running

```
make                                                    # builds hunt
./hunt data/tanglewood.bldg data/society.crew --seed 1   # sequential drill
./hunt data/tanglewood.bldg data/society.crew --threaded # threaded drill (Part B)
```

Options: `--seed N` repeats a run, `--fear N` sets how afraid a hunter gets before leaving (default 7),
`--watch` prints each record as it is made. After the drill, the program prints each hunter's exit reason,
the ghost the case board identifies (or that it doesn't), and the actual ghost.

Testing: 

```
make test-bldg                                      # loader and building_print against data/tests (all PASS)
make tester
./hunt data/tanglewood.bldg data/society.crew --seed 1 --fear 1000
./tester data/tanglewood.bldg                       # add --threaded after a threaded run
valgrind --leak-check=full ./hunt data/tanglewood.bldg data/many.crew
make clean                                          # removes object files, programs and recordings (already ignored by .gitignore but still good practice)
```

ThreadSanitizer: `make clean`, then `make CFLAGS="-std=c17 -Wall -Wextra -pthread -g -fsanitize=thread"`,
then run with `--threaded`.

## Design

- `building.c`: loads the `.bldg` header and rooms, connects rooms, loads the crew, prints and cleans up.
- `room.c`: every change to a room (place, enter, leave, exit, haunt, search), each recorded inside the room's lock. Nothing else changes a room, so in part b the room locks live only here.
- `ghost.c`: placing the ghost, its turn (haunt, move or idle), and its thread.
- `hunter.c`: hunter placement, movement, the breadcrumb trail (a linked-list stack), searching, its turn, and its thread.
- `van.c`: device checkout and return (a counting semaphore per device type) and the case board (with its own lock).
- `main.c`: setup, the sequential round loop or the threaded run, the results, and cleanup.

Hunters waiting at the van for a free device keep the ghost from leaving the van if it wanders in (the ghost never leaves a room with a hunter in it), so with the default fear many runs end with hunters too afraid.
With `--fear 1000` they usually solve the case.

## Questions

1. About how long did the project take you (in hours)?
   We worked on it over about a week. Julian spent around 15 hours and Christopher spent about 13 hours.
2. What did you find most difficult, frustrating, or confusing?
   Race conditions and mutexes were the most confusing part, especially understanding why two threads touching the same room at once can break things, and why the check and the change have to happen while holding the same lock. Took lots and lots of debugging.
3. What did you find most interesting?
   The threading and race conditions were also the most interesting part. Seeing the same simulation run with every entity on its own thread, and using locks and semaphores to keep it correct, taught us a lot.

## Design Questions

Pick at least three of the open questions from the specification, or of your own. For each one, copy the question, then answer it in a few sentences: what you chose, and why.

1. Are the rooms a fixed array of 32, or allocated to the room count? How does each room store its connections?
   The building holds a fixed array of `BLDG_MAX_ROOMS` (32) rooms and since a building can never have more and it needs no allocation or freeing. Each room stores its connections as an array of pointers to its neighbouring rooms plus a count, built from the connection bits when loading, so the ghost and hunters can move by following a pointer without ever needing the building (B8).

2. How big does the hunter array start, and how much does it grow?
   It starts with room for 4 hunters (`HUNTERS_START_CAPACITY`) and doubles each time it fills, by
   allocating a bigger array, copying the pointers and freeing the old one. Doubling keeps the number of
   copies small even for large crews, and the array only holds pointers, so each hunter is allocated once
   and never moves.

3. Does evidence stay in a room once a hunter has found it?
   Yes because searching only reads the room's evidence, so other hunters can find the same evidence later.

## Bonus Tasks

None

## Credits

Every source you used, as described in the Assignment Handbook. For code reused from your own past assignments, say which assignment and which functions. Name your discussion partner, if you had one, and what you discussed. Write "None" if you did not use any.

- COMP 2401 project specification, getting started guide, and provided starter code
- Codex and Claude were used for help with syntax, and with explaining and helping better understanding certain concepts like threading, mutex and semaphores. It was also used for help with git/github basics (first time working on a group coding project together). Neither Codex or Claude generated any of the code and was not given any specification or provided code.

## Certification

I/we did not use AI to generate any of the code for this project, and did not give any part of the specification or provided code to an AI system or post it online (yes/no): yes
