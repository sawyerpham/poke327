This is a pokemon game built in C++. The player navigates
a procedurally generated world of 401x401 maps, each with NPCs.

This version adds type effectiveness, a money economy, real catch rates,
move PP, status effects, and XP with leveling. Moves now deal none, 0.5x, normal, or 2x
damage based on the 18-type chart. Fire, Electric, Poison, and Ice moves
can inflict Burn, Paralysis, Poison, or Frozen status effects. Each pokemon has limited PP
per move. Defeating pokemon earns XP and can trigger level ups which affect the user's stats.

Trainers drop money in Pokebucks when defeated. The Pokemart sells items for
Pokebucks instead of giving them for free. Catching uses the real
catch rate formula with a 3... 2... 1... for the shaking of the pokeball like in the real game.
