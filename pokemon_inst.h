#ifndef POKEMON_INST_H
#define POKEMON_INST_H

#define MAX_TRAINER_POKEMON 6

#define STATUS_NONE 0
#define STATUS_BURN 1
#define STATUS_PARA 2
#define STATUS_PSN  3
#define STATUS_SLP  4

class PokemonInst {
public:
  int pokemon_idx;
  int level;
  int iv[6];
  int stat[6];
  int hp;
  int move_id[2];
  int num_moves;
  int pp[2];
  int is_shiny;
  int gender;
  int status;
  int sleep_turns;
  int xp;
};

#endif
