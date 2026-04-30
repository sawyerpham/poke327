#ifndef DB_H
#define DB_H

#include <climits>
#include <string>
#include <vector>

#include "pokemon_inst.h"

class Pokemon {
 public:
  int id, species_id, height, weight, base_experience, order, is_default;
  std::string identifier;
};

class Move {
 public:
  int id, generation_id, type_id, power, pp, accuracy, priority;
  int target_id, damage_class_id, effect_id, effect_chance;
  int contest_type_id, contest_effect_id, super_contest_effect_id;
  std::string identifier;
};

class PokemonMove {
 public:
  int pokemon_id, version_group_id, move_id, pokemon_move_method_id, level, order;
};

class PokemonSpecies {
 public:
  int id, generation_id, evolves_from_species_id, evolution_chain_id;
  int color_id, shape_id, habitat_id, gender_rate, capture_rate, base_happiness;
  int is_baby, hatch_counter, has_gender_differences, growth_rate_id;
  int forms_switchable, is_legendary, is_mythical, order, conquest_order;
  std::string identifier;
};

class Experience {
 public:
  int growth_rate_id, level, experience;
};

class TypeName {
 public:
  int type_id, local_language_id;
  std::string name;
};

class PokemonStat {
 public:
  int pokemon_id, stat_id, base_stat, effort;
};

class Stat {
 public:
  int id, damage_class_id, is_battle_only, game_index;
  std::string identifier;
};

class PokemonType {
 public:
  int pokemon_id, type_id, slot;
};

extern std::vector<Pokemon>        pokemon_table;
extern std::vector<Move>           moves_table;
extern std::vector<PokemonMove>    pokemon_moves_table;
extern std::vector<PokemonSpecies> pokemon_species_table;
extern std::vector<Experience>     experience_table;
extern std::vector<TypeName>       type_names_table;
extern std::vector<PokemonStat>    pokemon_stats_table;
extern std::vector<Stat>           stats_table;
extern std::vector<PokemonType>    pokemon_types_table;

const char *db_find_path();
int db_handle_arg(const char *arg, const char *basepath);
void db_load_all(const char *basepath);
PokemonInst generate_pokemon(int level);
int pokemon_level_for_dist(int dist);
int pokemon_growth_rate_id(int pokemon_idx);
int xp_for_level(int growth_rate_id, int level);
int pokemon_capture_rate(int pokemon_idx);
void pokemon_recalculate_stats(PokemonInst *p);

#endif
