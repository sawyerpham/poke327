#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <climits>
#include <string>
#include <vector>

#include "db.h"

std::vector<Pokemon>        pokemon_table;
std::vector<Move>           moves_table;
std::vector<PokemonMove>    pokemon_moves_table;
std::vector<PokemonSpecies> pokemon_species_table;
std::vector<Experience>     experience_table;
std::vector<TypeName>       type_names_table;
std::vector<PokemonStat>    pokemon_stats_table;
std::vector<Stat>           stats_table;
std::vector<PokemonType>    pokemon_types_table;

static std::vector<std::string> split_line(const char *line)
{
  std::vector<std::string> fields;
  std::string cur;
  for (const char *p = line; *p && *p != '\n' && *p != '\r'; p++) {
    if (*p == ',') {
      fields.push_back(cur);
      cur.clear();
    } else {
      cur += *p;
    }
  }
  fields.push_back(cur);
  return fields;
}

static int to_int(const std::string &s)
{
  return s.empty() ? INT_MAX : atoi(s.c_str());
}

static void pf(int v)
{
  if (v != INT_MAX) printf("%d", v);
}

const char *db_find_path()
{
  static char path[1024];
  FILE *f;
  char testfile[1200];
  char home_path[768];
  char cwd_path[768];
  char cwd[512];
  const char *candidates[3];

  candidates[0] = "/share/cs327/pokedex/pokedex/data/csv";

  const char *home = getenv("HOME");
  if (home) {
    snprintf(home_path, sizeof(home_path),
             "%s/.poke327/pokedex/pokedex/data/csv", home);
    candidates[1] = home_path;
  } else {
    candidates[1] = NULL;
  }

  if (getcwd(cwd, sizeof(cwd))) {
    snprintf(cwd_path, sizeof(cwd_path),
             "%s/../pokedex/pokedex/data/csv", cwd);
    candidates[2] = cwd_path;
  } else {
    candidates[2] = NULL;
  }

  for (int i = 0; i < 3; i++) {
    if (!candidates[i]) continue;
    snprintf(testfile, sizeof(testfile), "%s/pokemon.csv", candidates[i]);
    if ((f = fopen(testfile, "r")) != NULL) {
      fclose(f);
      strncpy(path, candidates[i], sizeof(path) - 1);
      path[sizeof(path) - 1] = '\0';
      return path;
    }
  }
  return NULL;
}

static FILE *open_csv(const char *basepath, const char *filename)
{
  char path[1200];
  snprintf(path, sizeof(path), "%s/%s", basepath, filename);
  return fopen(path, "r");
}

static void db_parse_pokemon(const char *basepath)
{
  FILE *f = open_csv(basepath, "pokemon.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 8) continue;
    Pokemon p;
    p.id             = to_int(v[0]);
    p.identifier     = v[1];
    p.species_id     = to_int(v[2]);
    p.height         = to_int(v[3]);
    p.weight         = to_int(v[4]);
    p.base_experience = to_int(v[5]);
    p.order          = to_int(v[6]);
    p.is_default     = to_int(v[7]);
    pokemon_table.push_back(p);
  }
  fclose(f);
}

static void db_print_pokemon()
{
  printf("id identifier species_id height weight base_experience order is_default\n");
  for (auto &p : pokemon_table) {
    pf(p.id);             printf(" ");
    printf("%s ",          p.identifier.c_str());
    pf(p.species_id);     printf(" ");
    pf(p.height);         printf(" ");
    pf(p.weight);         printf(" ");
    pf(p.base_experience); printf(" ");
    pf(p.order);          printf(" ");
    pf(p.is_default);
    printf("\n");
  }
}

static void db_parse_moves(const char *basepath)
{
  FILE *f = open_csv(basepath, "moves.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 15) continue;
    Move m;
    m.id                      = to_int(v[0]);
    m.identifier              = v[1];
    m.generation_id           = to_int(v[2]);
    m.type_id                 = to_int(v[3]);
    m.power                   = to_int(v[4]);
    m.pp                      = to_int(v[5]);
    m.accuracy                = to_int(v[6]);
    m.priority                = to_int(v[7]);
    m.target_id               = to_int(v[8]);
    m.damage_class_id         = to_int(v[9]);
    m.effect_id               = to_int(v[10]);
    m.effect_chance           = to_int(v[11]);
    m.contest_type_id         = to_int(v[12]);
    m.contest_effect_id       = to_int(v[13]);
    m.super_contest_effect_id = to_int(v[14]);
    moves_table.push_back(m);
  }
  fclose(f);
}

static void db_print_moves()
{
  printf("id identifier generation_id type_id power pp accuracy priority "
         "target_id damage_class_id effect_id effect_chance "
         "contest_type_id contest_effect_id super_contest_effect_id\n");
  for (auto &m : moves_table) {
    pf(m.id);                      printf(" ");
    printf("%s ",                   m.identifier.c_str());
    pf(m.generation_id);           printf(" ");
    pf(m.type_id);                 printf(" ");
    pf(m.power);                   printf(" ");
    pf(m.pp);                      printf(" ");
    pf(m.accuracy);                printf(" ");
    pf(m.priority);                printf(" ");
    pf(m.target_id);               printf(" ");
    pf(m.damage_class_id);         printf(" ");
    pf(m.effect_id);               printf(" ");
    pf(m.effect_chance);           printf(" ");
    pf(m.contest_type_id);         printf(" ");
    pf(m.contest_effect_id);       printf(" ");
    pf(m.super_contest_effect_id);
    printf("\n");
  }
}

static void db_parse_pokemon_moves(const char *basepath)
{
  FILE *f = open_csv(basepath, "pokemon_moves.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 6) continue;
    PokemonMove pm;
    pm.pokemon_id             = to_int(v[0]);
    pm.version_group_id       = to_int(v[1]);
    pm.move_id                = to_int(v[2]);
    pm.pokemon_move_method_id = to_int(v[3]);
    pm.level                  = to_int(v[4]);
    pm.order                  = to_int(v[5]);
    pokemon_moves_table.push_back(pm);
  }
  fclose(f);
}

static void db_print_pokemon_moves()
{
  printf("pokemon_id version_group_id move_id pokemon_move_method_id level order\n");
  for (auto &pm : pokemon_moves_table) {
    pf(pm.pokemon_id);             printf(" ");
    pf(pm.version_group_id);       printf(" ");
    pf(pm.move_id);                printf(" ");
    pf(pm.pokemon_move_method_id); printf(" ");
    pf(pm.level);                  printf(" ");
    pf(pm.order);
    printf("\n");
  }
}

static void db_parse_pokemon_species(const char *basepath)
{
  FILE *f = open_csv(basepath, "pokemon_species.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 20) continue;
    PokemonSpecies ps;
    ps.id                      = to_int(v[0]);
    ps.identifier              = v[1];
    ps.generation_id           = to_int(v[2]);
    ps.evolves_from_species_id = to_int(v[3]);
    ps.evolution_chain_id      = to_int(v[4]);
    ps.color_id                = to_int(v[5]);
    ps.shape_id                = to_int(v[6]);
    ps.habitat_id              = to_int(v[7]);
    ps.gender_rate             = to_int(v[8]);
    ps.capture_rate            = to_int(v[9]);
    ps.base_happiness          = to_int(v[10]);
    ps.is_baby                 = to_int(v[11]);
    ps.hatch_counter           = to_int(v[12]);
    ps.has_gender_differences  = to_int(v[13]);
    ps.growth_rate_id          = to_int(v[14]);
    ps.forms_switchable        = to_int(v[15]);
    ps.is_legendary            = to_int(v[16]);
    ps.is_mythical             = to_int(v[17]);
    ps.order                   = to_int(v[18]);
    ps.conquest_order          = to_int(v[19]);
    pokemon_species_table.push_back(ps);
  }
  fclose(f);
}

static void db_print_pokemon_species()
{
  printf("id identifier generation_id evolves_from_species_id evolution_chain_id "
         "color_id shape_id habitat_id gender_rate capture_rate base_happiness "
         "is_baby hatch_counter has_gender_differences growth_rate_id "
         "forms_switchable is_legendary is_mythical order conquest_order\n");
  for (auto &ps : pokemon_species_table) {
    pf(ps.id);                      printf(" ");
    printf("%s ",                    ps.identifier.c_str());
    pf(ps.generation_id);           printf(" ");
    pf(ps.evolves_from_species_id); printf(" ");
    pf(ps.evolution_chain_id);      printf(" ");
    pf(ps.color_id);                printf(" ");
    pf(ps.shape_id);                printf(" ");
    pf(ps.habitat_id);              printf(" ");
    pf(ps.gender_rate);             printf(" ");
    pf(ps.capture_rate);            printf(" ");
    pf(ps.base_happiness);          printf(" ");
    pf(ps.is_baby);                 printf(" ");
    pf(ps.hatch_counter);           printf(" ");
    pf(ps.has_gender_differences);  printf(" ");
    pf(ps.growth_rate_id);          printf(" ");
    pf(ps.forms_switchable);        printf(" ");
    pf(ps.is_legendary);            printf(" ");
    pf(ps.is_mythical);             printf(" ");
    pf(ps.order);                   printf(" ");
    pf(ps.conquest_order);
    printf("\n");
  }
}

static void db_parse_experience(const char *basepath)
{
  FILE *f = open_csv(basepath, "experience.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 3) continue;
    Experience e;
    e.growth_rate_id = to_int(v[0]);
    e.level          = to_int(v[1]);
    e.experience     = to_int(v[2]);
    experience_table.push_back(e);
  }
  fclose(f);
}

static void db_print_experience()
{
  printf("growth_rate_id level experience\n");
  for (auto &e : experience_table) {
    pf(e.growth_rate_id); printf(" ");
    pf(e.level);          printf(" ");
    pf(e.experience);
    printf("\n");
  }
}

static void db_parse_type_names(const char *basepath)
{
  FILE *f = open_csv(basepath, "type_names.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 3) continue;
    int lang = to_int(v[1]);
    if (lang != 9) continue;
    TypeName t;
    t.type_id           = to_int(v[0]);
    t.local_language_id = lang;
    t.name              = v[2];
    type_names_table.push_back(t);
  }
  fclose(f);
}

static void db_print_type_names()
{
  printf("type_id local_language_id name\n");
  for (auto &t : type_names_table) {
    pf(t.type_id);           printf(" ");
    pf(t.local_language_id); printf(" ");
    printf("%s",              t.name.c_str());
    printf("\n");
  }
}

static void db_parse_pokemon_stats(const char *basepath)
{
  FILE *f = open_csv(basepath, "pokemon_stats.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 4) continue;
    PokemonStat ps;
    ps.pokemon_id = to_int(v[0]);
    ps.stat_id    = to_int(v[1]);
    ps.base_stat  = to_int(v[2]);
    ps.effort     = to_int(v[3]);
    pokemon_stats_table.push_back(ps);
  }
  fclose(f);
}

static void db_print_pokemon_stats()
{
  printf("pokemon_id stat_id base_stat effort\n");
  for (auto &ps : pokemon_stats_table) {
    pf(ps.pokemon_id); printf(" ");
    pf(ps.stat_id);    printf(" ");
    pf(ps.base_stat);  printf(" ");
    pf(ps.effort);
    printf("\n");
  }
}

static void db_parse_stats(const char *basepath)
{
  FILE *f = open_csv(basepath, "stats.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 5) continue;
    Stat s;
    s.id             = to_int(v[0]);
    s.damage_class_id = to_int(v[1]);
    s.identifier     = v[2];
    s.is_battle_only = to_int(v[3]);
    s.game_index     = to_int(v[4]);
    stats_table.push_back(s);
  }
  fclose(f);
}

static void db_print_stats()
{
  printf("id damage_class_id identifier is_battle_only game_index\n");
  for (auto &s : stats_table) {
    pf(s.id);              printf(" ");
    pf(s.damage_class_id); printf(" ");
    printf("%s ",           s.identifier.c_str());
    pf(s.is_battle_only);  printf(" ");
    pf(s.game_index);
    printf("\n");
  }
}

static void db_parse_pokemon_types(const char *basepath)
{
  FILE *f = open_csv(basepath, "pokemon_types.csv");
  char line[1024];
  if (!f) return;
  fgets(line, sizeof(line), f);
  while (fgets(line, sizeof(line), f)) {
    auto v = split_line(line);
    if ((int)v.size() < 3) continue;
    PokemonType pt;
    pt.pokemon_id = to_int(v[0]);
    pt.type_id    = to_int(v[1]);
    pt.slot       = to_int(v[2]);
    pokemon_types_table.push_back(pt);
  }
  fclose(f);
}

static void db_print_pokemon_types()
{
  printf("pokemon_id type_id slot\n");
  for (auto &pt : pokemon_types_table) {
    pf(pt.pokemon_id); printf(" ");
    pf(pt.type_id);    printf(" ");
    pf(pt.slot);
    printf("\n");
  }
}

void db_load_all(const char *basepath)
{
  db_parse_pokemon(basepath);
  db_parse_moves(basepath);
  db_parse_pokemon_moves(basepath);
  db_parse_pokemon_species(basepath);
  db_parse_experience(basepath);
  db_parse_type_names(basepath);
  db_parse_pokemon_stats(basepath);
  db_parse_stats(basepath);
  db_parse_pokemon_types(basepath);
}

int pokemon_level_for_dist(int dist)
{
  int min_level, max_level;
  if (dist <= 200) {
    min_level = 1;
    max_level = dist / 2;
    if (max_level < 1) max_level = 1;
  } else {
    min_level = (dist - 200) / 2;
    max_level = 100;
  }
  return min_level + rand() % (max_level - min_level + 1);
}

PokemonInst generate_pokemon(int level)
{
  PokemonInst p;
  int i;
  std::vector<int> valid_moves;

  p.pokemon_idx = rand() % (int)pokemon_table.size();
  p.level = level;

  for (i = 0; i < 6; i++) {
    p.iv[i] = rand() % 16;
    p.stat[i] = 0;
  }
  p.num_moves = 0;
  p.move_id[0] = p.move_id[1] = INT_MAX;

  while (1) {
    valid_moves.clear();
    for (int j = 0; j < (int)pokemon_moves_table.size(); j++) {
      PokemonMove &pm = pokemon_moves_table[j];
      if (pm.pokemon_id == pokemon_table[p.pokemon_idx].species_id &&
          pm.pokemon_move_method_id == 1 &&
          pm.level <= p.level) {
        bool dup = false;
        for (int k = 0; k < (int)valid_moves.size(); k++) {
          if (valid_moves[k] == pm.move_id) { dup = true; break; }
        }
        if (!dup) valid_moves.push_back(pm.move_id);
      }
    }
    if (!valid_moves.empty() || p.level >= 100) break;
    p.level++;
  }

  if (!valid_moves.empty()) {
    int idx = rand() % (int)valid_moves.size();
    p.move_id[0] = valid_moves[idx];
    valid_moves.erase(valid_moves.begin() + idx);
    p.num_moves = 1;
  }
  if (!valid_moves.empty()) {
    int idx = rand() % (int)valid_moves.size();
    p.move_id[1] = valid_moves[idx];
    p.num_moves = 2;
  }

  for (int k = 0; k < 2; k++) {
    p.pp[k] = 0;
    if (k < p.num_moves && p.move_id[k] != INT_MAX) {
      for (int j = 0; j < (int)moves_table.size(); j++) {
        if (moves_table[j].id == p.move_id[k]) {
          int mpp = moves_table[j].pp;
          p.pp[k] = (mpp == INT_MAX || mpp <= 0) ? 5 : mpp;
          break;
        }
      }
    }
  }
  p.status = 0;
  p.sleep_turns = 0;
  p.xp = 0;

  int pid = pokemon_table[p.pokemon_idx].id;
  for (int j = 0; j < (int)pokemon_stats_table.size(); j++) {
    PokemonStat &ps = pokemon_stats_table[j];
    if (ps.pokemon_id == pid && ps.stat_id >= 1 && ps.stat_id <= 6) {
      i = ps.stat_id - 1;
      if (ps.stat_id == 1) {
        p.stat[i] = ((ps.base_stat + p.iv[i]) * 2) * p.level / 100 + p.level + 10;
      } else {
        p.stat[i] = ((ps.base_stat + p.iv[i]) * 2) * p.level / 100 + 5;
      }
    }
  }

  p.hp = p.stat[0];
  p.gender = rand() % 2;
  p.is_shiny = (rand() % 8192 == 0);

  return p;
}

int pokemon_growth_rate_id(int pokemon_idx)
{
  int species_id = pokemon_table[pokemon_idx].species_id;
  for (int i = 0; i < (int)pokemon_species_table.size(); i++) {
    if (pokemon_species_table[i].id == species_id) {
      int gr = pokemon_species_table[i].growth_rate_id;
      return (gr == INT_MAX || gr <= 0) ? 1 : gr;
    }
  }
  return 1;
}

int xp_for_level(int growth_rate_id, int level)
{
  for (int i = 0; i < (int)experience_table.size(); i++) {
    if (experience_table[i].growth_rate_id == growth_rate_id &&
        experience_table[i].level == level) {
      int xp = experience_table[i].experience;
      return (xp == INT_MAX || xp < 0) ? level * level * level : xp;
    }
  }
  return level * level * level;
}

int pokemon_capture_rate(int pokemon_idx)
{
  int species_id = pokemon_table[pokemon_idx].species_id;
  for (int i = 0; i < (int)pokemon_species_table.size(); i++) {
    if (pokemon_species_table[i].id == species_id) {
      int cr = pokemon_species_table[i].capture_rate;
      return (cr == INT_MAX || cr <= 0) ? 45 : cr;
    }
  }
  return 45;
}

void pokemon_recalculate_stats(PokemonInst *p)
{
  int pid = pokemon_table[p->pokemon_idx].id;
  for (int j = 0; j < (int)pokemon_stats_table.size(); j++) {
    PokemonStat &ps = pokemon_stats_table[j];
    if (ps.pokemon_id == pid && ps.stat_id >= 1 && ps.stat_id <= 6) {
      int i = ps.stat_id - 1;
      int new_stat;
      if (ps.stat_id == 1) {
        new_stat = ((ps.base_stat + p->iv[i]) * 2) * p->level / 100 + p->level + 10;
        int gain = new_stat - p->stat[i];
        p->hp += gain;
        if (p->hp > new_stat) p->hp = new_stat;
      } else {
        new_stat = ((ps.base_stat + p->iv[i]) * 2) * p->level / 100 + 5;
      }
      p->stat[i] = new_stat;
    }
  }
}

int db_handle_arg(const char *arg, const char *basepath)
{
  if (strcmp(arg, "pokemon") == 0) {
    db_parse_pokemon(basepath);
    db_print_pokemon();
  } else if (strcmp(arg, "moves") == 0) {
    db_parse_moves(basepath);
    db_print_moves();
  } else if (strcmp(arg, "pokemon_moves") == 0) {
    db_parse_pokemon_moves(basepath);
    db_print_pokemon_moves();
  } else if (strcmp(arg, "pokemon_species") == 0) {
    db_parse_pokemon_species(basepath);
    db_print_pokemon_species();
  } else if (strcmp(arg, "experience") == 0) {
    db_parse_experience(basepath);
    db_print_experience();
  } else if (strcmp(arg, "type_names") == 0) {
    db_parse_type_names(basepath);
    db_print_type_names();
  } else if (strcmp(arg, "pokemon_stats") == 0) {
    db_parse_pokemon_stats(basepath);
    db_print_pokemon_stats();
  } else if (strcmp(arg, "stats") == 0) {
    db_parse_stats(basepath);
    db_print_stats();
  } else if (strcmp(arg, "pokemon_types") == 0) {
    db_parse_pokemon_types(basepath);
    db_print_pokemon_types();
  } else {
    fprintf(stderr, "Unknown command: %s\n", arg);
    return 1;
  }
  return 0;
}
