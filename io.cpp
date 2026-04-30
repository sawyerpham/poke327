#include <unistd.h>
#include <ncurses.h>
#include <ctype.h>
#include <stdlib.h>
#include <limits.h>
#include <cmath>

#include "io.h"
#include "character.h"
#include "poke327.h"
#include "db.h"

#define TRAINER_LIST_FIELD_WIDTH 46

typedef struct io_message {
  /* Will print " --more-- " at end of line when another message follows. *
   * Leave 10 extra spaces for that.                                      */
  char msg[71];
  struct io_message *next;
} io_message_t;

static io_message_t *io_head, *io_tail;

void io_init_terminal(void)
{
  initscr();
  raw();
  noecho();
  curs_set(0);
  keypad(stdscr, TRUE);
  start_color();
  init_pair(COLOR_RED, COLOR_RED, COLOR_BLACK);
  init_pair(COLOR_GREEN, COLOR_GREEN, COLOR_BLACK);
  init_pair(COLOR_YELLOW, COLOR_YELLOW, COLOR_BLACK);
  init_pair(COLOR_BLUE, COLOR_BLUE, COLOR_BLACK);
  init_pair(COLOR_MAGENTA, COLOR_MAGENTA, COLOR_BLACK);
  init_pair(COLOR_CYAN, COLOR_CYAN, COLOR_BLACK);
  init_pair(COLOR_WHITE, COLOR_WHITE, COLOR_BLACK);
}

void io_reset_terminal(void)
{
  endwin();

  while (io_head) {
    io_tail = io_head;
    io_head = io_head->next;
    free(io_tail);
  }
  io_tail = NULL;
}

void io_queue_message(const char *format, ...)
{
  io_message_t *tmp;
  va_list ap;

  if (!(tmp = (io_message_t *) malloc(sizeof (*tmp)))) {
    perror("malloc");
    exit(1);
  }

  tmp->next = NULL;

  va_start(ap, format);

  vsnprintf(tmp->msg, sizeof (tmp->msg), format, ap);

  va_end(ap);

  if (!io_head) {
    io_head = io_tail = tmp;
  } else {
    io_tail->next = tmp;
    io_tail = tmp;
  }
}

static void io_print_message_queue(uint32_t y, uint32_t x)
{
  while (io_head) {
    io_tail = io_head;
    attron(COLOR_PAIR(COLOR_CYAN));
    mvprintw(y, x, "%-80s", io_head->msg);
    attroff(COLOR_PAIR(COLOR_CYAN));
    io_head = io_head->next;
    if (io_head) {
      attron(COLOR_PAIR(COLOR_CYAN));
      mvprintw(y, x + 70, "%10s", " --more-- ");
      attroff(COLOR_PAIR(COLOR_CYAN));
      refresh();
      getch();
    }
    free(io_tail);
  }
  io_tail = NULL;
}

/**************************************************************************
 * Compares trainer distances from the PC according to the rival distance *
 * map.  This gives the approximate distance that the PC must travel to   *
 * get to the trainer (doesn't account for crossing buildings).  This is  *
 * not the distance from the NPC to the PC unless the NPC is a rival.     *
 *                                                                        *
 * Not a bug.                                                             *
 **************************************************************************/
static int compare_trainer_distance(const void *v1, const void *v2)
{
  const character *const *c1 = (const character * const *) v1;
  const character *const *c2 = (const character * const *) v2;

  return (world.rival_dist[(*c1)->pos[dim_y]][(*c1)->pos[dim_x]] -
          world.rival_dist[(*c2)->pos[dim_y]][(*c2)->pos[dim_x]]);
}

static character *io_nearest_visible_trainer()
{
  character **c, *n;
  uint32_t x, y, count;

  c = (character **) malloc(world.cur_map->num_trainers * sizeof (*c));

  /* Get a linear list of trainers */
  for (count = 0, y = 1; y < MAP_Y - 1; y++) {
    for (x = 1; x < MAP_X - 1; x++) {
      if (world.cur_map->cmap[y][x] && world.cur_map->cmap[y][x] !=
          &world.pc) {
        c[count++] = world.cur_map->cmap[y][x];
      }
    }
  }

  /* Sort it by distance from PC */
  qsort(c, count, sizeof (*c), compare_trainer_distance);

  n = c[0];

  free(c);

  return n;
}

void io_display()
{
  uint32_t y, x;
  character *c;

  clear();
  for (y = 0; y < MAP_Y; y++) {
    for (x = 0; x < MAP_X; x++) {
      if (world.cur_map->cmap[y][x]) {
        mvaddch(y + 1, x, world.cur_map->cmap[y][x]->symbol);
      } else {
        switch (world.cur_map->map[y][x]) {
        case ter_boulder:
          attron(COLOR_PAIR(COLOR_MAGENTA));
          mvaddch(y + 1, x, BOULDER_SYMBOL);
          attroff(COLOR_PAIR(COLOR_MAGENTA));
          break;
        case ter_mountain:
          attron(COLOR_PAIR(COLOR_MAGENTA));
          mvaddch(y + 1, x, MOUNTAIN_SYMBOL);
          attroff(COLOR_PAIR(COLOR_MAGENTA));
          break;
        case ter_tree:
          attron(COLOR_PAIR(COLOR_GREEN));
          mvaddch(y + 1, x, TREE_SYMBOL);
          attroff(COLOR_PAIR(COLOR_GREEN));
          break;
        case ter_forest:
          attron(COLOR_PAIR(COLOR_GREEN));
          mvaddch(y + 1, x, FOREST_SYMBOL);
          attroff(COLOR_PAIR(COLOR_GREEN));
          break;
        case ter_path:
        case ter_bailey:
          attron(COLOR_PAIR(COLOR_YELLOW));
          mvaddch(y + 1, x, PATH_SYMBOL);
          attroff(COLOR_PAIR(COLOR_YELLOW));
          break;
        case ter_gate:
          attron(COLOR_PAIR(COLOR_YELLOW));
          mvaddch(y + 1, x, GATE_SYMBOL);
          attroff(COLOR_PAIR(COLOR_YELLOW));
          break;
        case ter_mart:
          attron(COLOR_PAIR(COLOR_BLUE));
          mvaddch(y + 1, x, POKEMART_SYMBOL);
          attroff(COLOR_PAIR(COLOR_BLUE));
          break;
        case ter_center:
          attron(COLOR_PAIR(COLOR_RED));
          mvaddch(y + 1, x, POKEMON_CENTER_SYMBOL);
          attroff(COLOR_PAIR(COLOR_RED));
          break;
        case ter_grass:
          attron(COLOR_PAIR(COLOR_GREEN));
          mvaddch(y + 1, x, TALL_GRASS_SYMBOL);
          attroff(COLOR_PAIR(COLOR_GREEN));
          break;
        case ter_clearing:
          attron(COLOR_PAIR(COLOR_GREEN));
          mvaddch(y + 1, x, SHORT_GRASS_SYMBOL);
          attroff(COLOR_PAIR(COLOR_GREEN));
          break;
        case ter_water:
          attron(COLOR_PAIR(COLOR_CYAN));
          mvaddch(y + 1, x, WATER_SYMBOL);
          attroff(COLOR_PAIR(COLOR_CYAN));
          break;
        default:
 /* Use zero as an error symbol, since it stands out somewhat, and it's *
  * not otherwise used.                                                 */
          attron(COLOR_PAIR(COLOR_CYAN));
          mvaddch(y + 1, x, ERROR_SYMBOL);
          attroff(COLOR_PAIR(COLOR_CYAN)); 
       }
      }
    }
  }

  mvprintw(23, 1, "PC position is (%2d,%2d) on map %d%cx%d%c.",
           world.pc.pos[dim_x],
           world.pc.pos[dim_y],
           abs(world.cur_idx[dim_x] - (WORLD_SIZE / 2)),
           world.cur_idx[dim_x] - (WORLD_SIZE / 2) >= 0 ? 'E' : 'W',
           abs(world.cur_idx[dim_y] - (WORLD_SIZE / 2)),
           world.cur_idx[dim_y] - (WORLD_SIZE / 2) <= 0 ? 'N' : 'S');
  mvprintw(22, 1, "%d known %s.", world.cur_map->num_trainers,
           world.cur_map->num_trainers > 1 ? "trainers" : "trainer");
  mvprintw(22, 30, "Nearest visible trainer: ");
  if ((c = io_nearest_visible_trainer())) {
    attron(COLOR_PAIR(COLOR_RED));
    mvprintw(22, 55, "%c at vector %d%cx%d%c.",
             c->symbol,
             abs(c->pos[dim_y] - world.pc.pos[dim_y]),
             ((c->pos[dim_y] - world.pc.pos[dim_y]) <= 0 ?
              'N' : 'S'),
             abs(c->pos[dim_x] - world.pc.pos[dim_x]),
             ((c->pos[dim_x] - world.pc.pos[dim_x]) <= 0 ?
              'W' : 'E'));
    attroff(COLOR_PAIR(COLOR_RED));
  } else {
    attron(COLOR_PAIR(COLOR_BLUE));
    mvprintw(22, 55, "NONE.");
    attroff(COLOR_PAIR(COLOR_BLUE));
  }

  io_print_message_queue(0, 0);

  refresh();
}

uint32_t io_teleport_pc(pair_t dest)
{
  /* Just for fun. And debugging.  Mostly debugging. */

  do {
    dest[dim_x] = rand_range(1, MAP_X - 2);
    dest[dim_y] = rand_range(1, MAP_Y - 2);
  } while (world.cur_map->cmap[dest[dim_y]][dest[dim_x]]                  ||
           move_cost[char_pc][world.cur_map->map[dest[dim_y]]
                                                [dest[dim_x]]] ==
             DIJKSTRA_PATH_MAX                                            ||
           world.rival_dist[dest[dim_y]][dest[dim_x]] < 0);

  return 0;
}

static void io_scroll_trainer_list(char (*s)[TRAINER_LIST_FIELD_WIDTH],
                                   uint32_t count)
{
  uint32_t offset;
  uint32_t i;

  offset = 0;

  while (1) {
    for (i = 0; i < 13; i++) {
      mvprintw(i + 6, 19, " %-40s ", s[i + offset]);
    }
    switch (getch()) {
    case KEY_UP:
      if (offset) {
        offset--;
      }
      break;
    case KEY_DOWN:
      if (offset < (count - 13)) {
        offset++;
      }
      break;
    case 27:
      return;
    }

  }
}

static void io_list_trainers_display(npc **c, uint32_t count)
{
  uint32_t i;
  char (*s)[TRAINER_LIST_FIELD_WIDTH]; /* pointer to array of 40 char */

  s = (char (*)[TRAINER_LIST_FIELD_WIDTH]) malloc(count * sizeof (*s));

  mvprintw(3, 19, " %-40s ", "");
  /* Borrow the first element of our array for this string: */
  snprintf(s[0], TRAINER_LIST_FIELD_WIDTH, "You know of %d trainers:", count);
  mvprintw(4, 19, " %-40s ", *s);
  mvprintw(5, 19, " %-40s ", "");

  for (i = 0; i < count; i++) {
    snprintf(s[i], TRAINER_LIST_FIELD_WIDTH, "%16s %c: %2d %s by %2d %s",
             char_type_name[c[i]->ctype],
             c[i]->symbol,
             abs(c[i]->pos[dim_y] - world.pc.pos[dim_y]),
             ((c[i]->pos[dim_y] - world.pc.pos[dim_y]) <= 0 ?
              "North" : "South"),
             abs(c[i]->pos[dim_x] - world.pc.pos[dim_x]),
             ((c[i]->pos[dim_x] - world.pc.pos[dim_x]) <= 0 ?
              "West" : "East"));
    if (count <= 13) {
      /* Handle the non-scrolling case right here. *
       * Scrolling in another function.            */
      mvprintw(i + 6, 19, " %-40s ", s[i]);
    }
  }

  if (count <= 13) {
    mvprintw(count + 6, 19, " %-40s ", "");
    mvprintw(count + 7, 19, " %-40s ", "Hit escape to continue.");
    while (getch() != 27 /* escape */)
      ;
  } else {
    mvprintw(19, 19, " %-40s ", "");
    mvprintw(20, 19, " %-40s ",
             "Arrows to scroll, escape to continue.");
    io_scroll_trainer_list(s, count);
  }

  free(s);
}

static void io_list_trainers()
{
  npc **c;
  uint32_t x, y, count;

  c = (npc **) malloc(world.cur_map->num_trainers * sizeof (*c));

  /* Get a linear list of trainers */
  for (count = 0, y = 1; y < MAP_Y - 1; y++) {
    for (x = 1; x < MAP_X - 1; x++) {
      if (world.cur_map->cmap[y][x] && world.cur_map->cmap[y][x] !=
          &world.pc) {
        c[count++] = dynamic_cast <npc *> (world.cur_map->cmap[y][x]);
      }
    }
  }

  /* Sort it by distance from PC */
  qsort(c, count, sizeof (*c), compare_trainer_distance);

  /* Display it */
  io_list_trainers_display(c, count);
  free(c);

  /* And redraw the map */
  io_display();
}

void io_pokemart()
{
  int key;
  while (1) {
    clear();
    mvprintw(0, 0, "Pokemart  (Pokebucks: %d)", world.pc.pokebucks);
    mvprintw(2, 0, "1. Potion   - 100 Pokebucks  (have: %d)", world.pc.potions);
    mvprintw(3, 0, "2. Revive   - 200 Pokebucks  (have: %d)", world.pc.revives);
    mvprintw(4, 0, "3. Pokeball - 100 Pokebucks  (have: %d)", world.pc.pokeballs);
    mvprintw(5, 0, "ESC: leave");
    refresh();
    key = getch();
    if (key == 27) break;
    if (key == '1') {
      if (world.pc.pokebucks >= 100) {
        world.pc.pokebucks -= 100;
        world.pc.potions++;
        mvprintw(7, 0, "Bought a Potion! (%d potions)", world.pc.potions);
        refresh(); getch();
      } else {
        mvprintw(7, 0, "Not enough Pokebucks!");
        refresh(); getch();
      }
    } else if (key == '2') {
      if (world.pc.pokebucks >= 200) {
        world.pc.pokebucks -= 200;
        world.pc.revives++;
        mvprintw(7, 0, "Bought a Revive! (%d revives)", world.pc.revives);
        refresh(); getch();
      } else {
        mvprintw(7, 0, "Not enough Pokebucks!");
        refresh(); getch();
      }
    } else if (key == '3') {
      if (world.pc.pokebucks >= 100) {
        world.pc.pokebucks -= 100;
        world.pc.pokeballs++;
        mvprintw(7, 0, "Bought a Pokeball! (%d pokeballs)", world.pc.pokeballs);
        refresh(); getch();
      } else {
        mvprintw(7, 0, "Not enough Pokebucks!");
        refresh(); getch();
      }
    }
  }
}

void io_pokemon_center()
{
  int i;
  for (i = 0; i < world.pc.num_pokemon; i++) {
    world.pc.pokemon[i].hp = world.pc.pokemon[i].stat[0];
  }
  mvprintw(0, 0, "All pokemon healed!");
  refresh();
  getch();
}

static void io_print_pokemon_info(int y, int x, PokemonInst *p)
{
  static const char *stat_names[6] = {"HP", "ATK", "DEF", "SPATK", "SPDEF", "SPD"};
  int i;
  const char *name = pokemon_table[p->pokemon_idx].identifier.c_str();

  mvprintw(y, x, "%-20s Lv.%-3d  %s%s",
           name, p->level,
           p->gender == 0 ? "M" : "F",
           p->is_shiny ? "  *SHINY*" : "");
  y++;
  for (i = 0; i < 6; i++) {
    mvprintw(y, x + i * 13, "%-5s:%3d", stat_names[i], p->stat[i]);
  }
  y++;
  for (i = 0; i < p->num_moves; i++) {
    const char *mname = "unknown";
    for (int j = 0; j < (int)moves_table.size(); j++) {
      if (moves_table[j].id == p->move_id[i]) {
        mname = moves_table[j].identifier.c_str();
        break;
      }
    }
    mvprintw(y, x + i * 40, "Move %d: %s", i + 1, mname);
  }
}

static const char *b_move_name(int move_id)
{
  for (int i = 0; i < (int)moves_table.size(); i++) {
    if (moves_table[i].id == move_id) return moves_table[i].identifier.c_str();
  }
  return "???";
}

static int b_move_power(int move_id)
{
  for (int i = 0; i < (int)moves_table.size(); i++) {
    if (moves_table[i].id == move_id) {
      return moves_table[i].power == INT_MAX ? 0 : moves_table[i].power;
    }
  }
  return 0;
}

static int b_move_accuracy(int move_id)
{
  for (int i = 0; i < (int)moves_table.size(); i++) {
    if (moves_table[i].id == move_id) {
      return moves_table[i].accuracy == INT_MAX ? 100 : moves_table[i].accuracy;
    }
  }
  return 100;
}

static int b_move_priority(int move_id)
{
  for (int i = 0; i < (int)moves_table.size(); i++) {
    if (moves_table[i].id == move_id) return moves_table[i].priority;
  }
  return 0;
}

static int b_move_type(int move_id)
{
  for (int i = 0; i < (int)moves_table.size(); i++) {
    if (moves_table[i].id == move_id) {
      return moves_table[i].type_id == INT_MAX ? 0 : moves_table[i].type_id;
    }
  }
  return 0;
}

static int b_base_speed(PokemonInst *p)
{
  int pid = pokemon_table[p->pokemon_idx].id;
  for (int i = 0; i < (int)pokemon_stats_table.size(); i++) {
    if (pokemon_stats_table[i].pokemon_id == pid &&
        pokemon_stats_table[i].stat_id == 6) {
      return pokemon_stats_table[i].base_stat;
    }
  }
  return 45;
}

static int b_has_stab(PokemonInst *p, int move_id)
{
  int mt = b_move_type(move_id);
  if (!mt) return 0;
  int pid = pokemon_table[p->pokemon_idx].id;
  for (int i = 0; i < (int)pokemon_types_table.size(); i++) {
    if (pokemon_types_table[i].pokemon_id == pid &&
        pokemon_types_table[i].type_id == mt) return 1;
  }
  return 0;
}

/* Type effectiveness chart [attacker_type][defender_type]
 * Types: 1=Normal 2=Fighting 3=Flying 4=Poison 5=Ground 6=Rock
 *        7=Bug 8=Ghost 9=Steel 10=Fire 11=Water 12=Grass
 *        13=Electric 14=Psychic 15=Ice 16=Dragon 17=Dark 18=Fairy
 * Values: 0=immune  1=0.5x  2=1x  4=2x */
static const int type_chart[19][19] = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, /* 0: unused */
  {0,2,2,2,2,2,1,2,0,1,2,2,2,2,2,2,2,2,2}, /* 1  Normal   */
  {0,4,2,1,1,2,4,1,0,4,2,2,2,2,1,4,2,4,1}, /* 2  Fighting */
  {0,2,4,2,2,2,1,4,2,1,2,2,4,1,2,2,2,2,2}, /* 3  Flying   */
  {0,2,2,2,1,1,1,2,1,0,2,2,4,2,2,2,2,2,4}, /* 4  Poison   */
  {0,2,2,0,4,2,4,1,2,4,4,2,1,4,2,2,2,2,2}, /* 5  Ground   */
  {0,2,1,4,2,1,2,4,2,1,4,2,2,2,2,4,2,2,2}, /* 6  Rock     */
  {0,2,1,1,1,2,2,2,1,1,1,2,4,2,4,2,2,4,1}, /* 7  Bug      */
  {0,0,2,2,2,2,2,2,4,2,2,2,2,2,4,2,2,1,2}, /* 8  Ghost    */
  {0,2,2,2,2,2,4,2,2,1,1,1,2,1,2,4,2,2,4}, /* 9  Steel    */
  {0,2,2,2,2,2,1,4,2,4,1,1,4,2,2,4,1,2,2}, /* 10 Fire     */
  {0,2,2,2,2,4,4,2,2,2,4,1,1,2,2,2,1,2,2}, /* 11 Water    */
  {0,2,2,1,1,4,4,1,2,1,1,4,1,2,2,2,1,2,2}, /* 12 Grass    */
  {0,2,2,4,2,0,2,2,2,2,2,4,1,1,2,2,1,2,2}, /* 13 Electric */
  {0,2,4,2,4,2,2,2,2,1,2,2,2,2,1,2,2,0,2}, /* 14 Psychic  */
  {0,2,2,4,2,4,2,2,2,1,1,1,4,2,2,1,4,2,2}, /* 15 Ice      */
  {0,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,4,2,0}, /* 16 Dragon   */
  {0,2,1,2,2,2,2,2,4,2,2,2,2,2,4,2,2,1,1}, /* 17 Dark     */
  {0,2,4,2,1,2,2,2,2,1,1,2,2,2,2,2,4,4,2}, /* 18 Fairy    */
};

static float b_type_effectiveness(int move_type, PokemonInst *def)
{
  if (move_type <= 0 || move_type > 18) return 1.0f;
  int pid = pokemon_table[def->pokemon_idx].id;
  float eff = 1.0f;
  for (int i = 0; i < (int)pokemon_types_table.size(); i++) {
    if (pokemon_types_table[i].pokemon_id == pid) {
      int dtype = pokemon_types_table[i].type_id;
      if (dtype >= 1 && dtype <= 18) {
        int e = type_chart[move_type][dtype];
        if (e == 0) return 0.0f;
        eff *= e * 0.5f;
      }
    }
  }
  return eff;
}

static void b_apply_move(PokemonInst *att, PokemonInst *def,
                         int move_idx, char *msg)
{
  int mid   = att->move_id[move_idx];
  int acc   = b_move_accuracy(mid);
  int pw    = b_move_power(mid);
  const char *aname = pokemon_table[att->pokemon_idx].identifier.c_str();
  const char *dname = pokemon_table[def->pokemon_idx].identifier.c_str();

  if (att->pp[move_idx] > 0) att->pp[move_idx]--;

  if (rand() % 100 >= acc) {
    snprintf(msg, 256, "%s used %s... but it missed!", aname, b_move_name(mid));
    return;
  }

  int mt = b_move_type(mid);
  float teff = b_type_effectiveness(mt, def);
  if (teff == 0.0f) {
    snprintf(msg, 256, "%s used %s... no effect on %s!", aname, b_move_name(mid), dname);
    return;
  }

  int atk  = att->stat[1];
  if (att->status == STATUS_BURN) atk /= 2;
  int defs = def->stat[2];
  if (defs < 1) defs = 1;

  int dmg = ((2 * att->level / 5 + 2) * pw * atk / defs) / 50 + 2;

  int crit = (rand() % 256 < b_base_speed(att) / 2) ? 1 : 0;
  if (crit) dmg = dmg * 3 / 2;

  dmg = dmg * rand_range(85, 100) / 100;
  if (mid != INT_MAX && b_has_stab(att, mid)) dmg = dmg * 3 / 2;
  dmg = (int)(dmg * teff);
  if (dmg < 1) dmg = 1;

  def->hp -= dmg;
  if (def->hp < 0) def->hp = 0;

  char eff_sfx[32] = "";
  if (teff >= 2.0f)      snprintf(eff_sfx, sizeof(eff_sfx), " Super effective!");
  else if (teff <= 0.6f) snprintf(eff_sfx, sizeof(eff_sfx), " Not very effective...");

  char stat_sfx[32] = "";
  if (def->status == STATUS_NONE && pw > 0 && def->hp > 0) {
    int rch = rand() % 10;
    if (mt == 10 && rch == 0) {
      def->status = STATUS_BURN;
      snprintf(stat_sfx, sizeof(stat_sfx), " Burned!");
    } else if (mt == 13 && rch == 0) {
      def->status = STATUS_PARA;
      snprintf(stat_sfx, sizeof(stat_sfx), " Paralyzed!");
    } else if (mt == 4 && rch <= 1) {
      def->status = STATUS_PSN;
      snprintf(stat_sfx, sizeof(stat_sfx), " Poisoned!");
    } else if (mt == 15 && rch == 0) {
      def->status = STATUS_SLP;
      def->sleep_turns = 1 + rand() % 3;
      snprintf(stat_sfx, sizeof(stat_sfx), " Fell asleep!");
    }
  }

  if (crit) {
    snprintf(msg, 256, "%s used %s! Critical! %d dmg to %s.%s%s",
             aname, b_move_name(mid), dmg, dname, eff_sfx, stat_sfx);
  } else {
    snprintf(msg, 256, "%s used %s! %d dmg to %s.%s%s",
             aname, b_move_name(mid), dmg, dname, eff_sfx, stat_sfx);
  }
}

static void b_draw(PokemonInst *pc_p, PokemonInst *opp,
                   const char *opp_label, const char *msg)
{
  static const char *sname[] = {"", " [BRN]", " [PAR]", " [PSN]", " [SLP]"};
  int si_opp = (opp->status >= 0 && opp->status <= 4) ? opp->status : 0;
  int si_pc  = (pc_p->status >= 0 && pc_p->status <= 4) ? pc_p->status : 0;
  clear();
  mvprintw(0, 0, "%s", msg);
  mvprintw(2, 0, "%-8s %-20s Lv.%-3d  HP: %d/%d%s",
           opp_label,
           pokemon_table[opp->pokemon_idx].identifier.c_str(),
           opp->level,
           opp->hp > 0 ? opp->hp : 0, opp->stat[0],
           sname[si_opp]);
  mvprintw(4, 0, "Your:    %-20s Lv.%-3d  HP: %d/%d%s",
           pokemon_table[pc_p->pokemon_idx].identifier.c_str(),
           pc_p->level,
           pc_p->hp > 0 ? pc_p->hp : 0, pc_p->stat[0],
           sname[si_pc]);
  refresh();
}

static int b_pc_alive()
{
  for (int i = 0; i < world.pc.num_pokemon; i++) {
    if (world.pc.pokemon[i].hp > 0) return 1;
  }
  return 0;
}

static int b_npc_alive(npc *n)
{
  for (int i = 0; i < n->num_pokemon; i++) {
    if (n->pokemon[i].hp > 0) return i;
  }
  return -1;
}

static int b_force_switch()
{
  int i, key;
  static const char *sname[] = {"", "[BRN]", "[PAR]", "[PSN]", "[SLP]"};
  while (1) {
    clear();
    mvprintw(0, 0, "Choose your next pokemon:");
    for (i = 0; i < world.pc.num_pokemon; i++) {
      PokemonInst *p = &world.pc.pokemon[i];
      int si = (p->status >= 0 && p->status <= 4) ? p->status : 0;
      mvprintw(2 + i, 0, "%d. %-20s Lv.%-3d  HP: %d/%d %s",
               i + 1,
               pokemon_table[p->pokemon_idx].identifier.c_str(),
               p->level, p->hp > 0 ? p->hp : 0, p->stat[0], sname[si]);
    }
    refresh();
    key = getch();
    if (key >= '1' && key < '1' + world.pc.num_pokemon) {
      int idx = key - '1';
      if (world.pc.pokemon[idx].hp > 0) return idx;
    }
  }
}

static int b_voluntary_switch()
{
  int i, key;
  static const char *sname[] = {"", "[BRN]", "[PAR]", "[PSN]", "[SLP]"};
  while (1) {
    clear();
    mvprintw(0, 0, "Switch to which pokemon? (ESC cancel)");
    for (i = 0; i < world.pc.num_pokemon; i++) {
      PokemonInst *p = &world.pc.pokemon[i];
      int si = (p->status >= 0 && p->status <= 4) ? p->status : 0;
      mvprintw(2 + i, 0, "%d. %-20s Lv.%-3d  HP: %d/%d %s",
               i + 1,
               pokemon_table[p->pokemon_idx].identifier.c_str(),
               p->level, p->hp > 0 ? p->hp : 0, p->stat[0], sname[si]);
    }
    refresh();
    key = getch();
    if (key == 27) return -1;
    if (key >= '1' && key < '1' + world.pc.num_pokemon) {
      int idx = key - '1';
      if (world.pc.pokemon[idx].hp > 0 && idx != world.pc.active_pokemon) return idx;
    }
  }
}

static void b_npc_faint_msg(npc *n, char *msg)
{
  snprintf(msg, 256, "Trainer's %s fainted!",
           pokemon_table[n->pokemon[n->active_pokemon].pokemon_idx].identifier.c_str());
}

static void b_pc_faint_msg(char *msg)
{
  snprintf(msg, 256, "%s fainted!",
           pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
}

static int b_move_max_pp(int move_id)
{
  for (int i = 0; i < (int)moves_table.size(); i++) {
    if (moves_table[i].id == move_id) {
      int pp = moves_table[i].pp;
      return (pp == INT_MAX || pp <= 0) ? 5 : pp;
    }
  }
  return 5;
}

/* Returns 1 if the pokemon is immobilized this turn, 0 otherwise.
 * Fills msg with the status message (empty string if no message). */
static int b_process_status(PokemonInst *p, char *msg, const char *side)
{
  msg[0] = '\0';
  const char *name = pokemon_table[p->pokemon_idx].identifier.c_str();
  if (p->status == STATUS_BURN || p->status == STATUS_PSN) {
    int dmg = p->stat[0] / 8;
    if (dmg < 1) dmg = 1;
    p->hp -= dmg;
    if (p->hp < 0) p->hp = 0;
    snprintf(msg, 256, "%s %s is hurt by %s!", side, name,
             p->status == STATUS_BURN ? "burn" : "poison");
    return 0;
  }
  if (p->status == STATUS_PARA) {
    if (rand() % 4 == 0) {
      snprintf(msg, 256, "%s %s is paralyzed and can't move!", side, name);
      return 1;
    }
    return 0;
  }
  if (p->status == STATUS_SLP) {
    if (p->sleep_turns > 0) {
      p->sleep_turns--;
      snprintf(msg, 256, "%s %s is fast asleep...", side, name);
      return 1;
    }
    p->status = STATUS_NONE;
    snprintf(msg, 256, "%s %s woke up!", side, name);
    return 0;
  }
  return 0;
}

static void b_gain_xp(PokemonInst *winner, PokemonInst *loser,
                      PokemonInst *pc_disp, PokemonInst *opp_disp,
                      const char *opp_label)
{
  int base_exp = pokemon_table[loser->pokemon_idx].base_experience;
  if (base_exp == INT_MAX || base_exp <= 0) base_exp = 50;
  int gain = base_exp * loser->level / 7;
  if (gain < 1) gain = 1;
  winner->xp += gain;
  int grate = pokemon_growth_rate_id(winner->pokemon_idx);
  while (winner->level < 100) {
    int needed = xp_for_level(grate, winner->level + 1);
    if (winner->xp < needed) break;
    winner->level++;
    pokemon_recalculate_stats(winner);
    char lmsg[256];
    snprintf(lmsg, sizeof(lmsg), "%s grew to Lv.%d!",
             pokemon_table[winner->pokemon_idx].identifier.c_str(), winner->level);
    b_draw(pc_disp, opp_disp, opp_label, lmsg);
    refresh(); getch();
  }
}

static void battle_trainer(npc *n)
{
  char msg[256];
  char smsg[256];
  int key, sw, next, imm;

  n->active_pokemon = 0;
  while (n->active_pokemon < n->num_pokemon &&
         n->pokemon[n->active_pokemon].hp <= 0) n->active_pokemon++;
  if (n->active_pokemon >= n->num_pokemon) { n->defeated = 1; return; }

  while (world.pc.active_pokemon < world.pc.num_pokemon &&
         world.pc.pokemon[world.pc.active_pokemon].hp <= 0) world.pc.active_pokemon++;
  if (world.pc.active_pokemon >= world.pc.num_pokemon) world.pc.active_pokemon = 0;

  snprintf(msg, sizeof(msg), "A trainer wants to battle!");

  while (1) {
    PokemonInst *pcp = &world.pc.pokemon[world.pc.active_pokemon];
    PokemonInst *ncp = &n->pokemon[n->active_pokemon];

    if (!b_pc_alive()) {
      b_draw(pcp, ncp, "Trainer", msg);
      mvprintw(6, 0, "You have no more pokemon! You lost.");
      refresh(); getch();
      n->defeated = 1;
      if (n->ctype == char_hiker || n->ctype == char_rival) n->mtype = move_wander;
      return;
    }
    if (b_npc_alive(n) < 0) {
      b_draw(pcp, ncp, "Trainer", msg);
      int pay = 0;
      for (int pi = 0; pi < n->num_pokemon; pi++) pay += rand() % 100;
      world.pc.pokebucks += pay;
      mvprintw(6, 0, "You won! Got %d Pokebucks! (Total: %d)", pay, world.pc.pokebucks);
      refresh(); getch();
      n->defeated = 1;
      if (n->ctype == char_hiker || n->ctype == char_rival) n->mtype = move_wander;
      return;
    }

    b_draw(pcp, ncp, "Trainer", msg);
    mvprintw(6, 0, "1 Fight  2 Bag  4 Pokemon  [%dP]", world.pc.pokebucks);
    refresh();
    msg[0] = '\0';
    key = getch();

    int npc_mi = (ncp->num_moves > 1) ? rand() % ncp->num_moves : 0;

    if (key == '1') {
      if (pcp->num_moves == 0) {
        snprintf(msg, sizeof(msg), "Your pokemon has no moves!");
        continue;
      }
      int pc_mi = -1;
      while (pc_mi == -1) {
        b_draw(pcp, ncp, "Trainer", "Choose a move (ESC: back):");
        for (int i = 0; i < pcp->num_moves; i++) {
          mvprintw(7 + i, 0, "%d. %-20s PP: %d/%d",
                   i + 1, b_move_name(pcp->move_id[i]),
                   pcp->pp[i], b_move_max_pp(pcp->move_id[i]));
        }
        refresh();
        int mk = getch();
        if (mk == 27) { pc_mi = -2; break; }
        if (mk >= '1' && mk < '1' + pcp->num_moves) {
          int idx = mk - '1';
          if (pcp->pp[idx] > 0) {
            pc_mi = idx;
          } else {
            b_draw(pcp, ncp, "Trainer", "No PP left for that move!");
            refresh(); getch();
          }
        }
      }
      if (pc_mi < 0) continue;

      int pp_pc  = b_move_priority(pcp->move_id[pc_mi]);
      int pp_npc = (ncp->num_moves > 0) ? b_move_priority(ncp->move_id[npc_mi]) : 0;
      int pc_first;
      if (pp_pc > pp_npc)                   pc_first = 1;
      else if (pp_pc < pp_npc)              pc_first = 0;
      else if (pcp->stat[5] > ncp->stat[5]) pc_first = 1;
      else if (pcp->stat[5] < ncp->stat[5]) pc_first = 0;
      else                                  pc_first = rand() % 2;

      if (pc_first) {
        imm = b_process_status(pcp, smsg, "Your");
        if (smsg[0]) { b_draw(pcp, ncp, "Trainer", smsg); refresh(); getch(); }
        if (pcp->hp <= 0) continue;
        if (!imm) {
          b_apply_move(pcp, ncp, pc_mi, msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          if (ncp->hp <= 0) {
            b_gain_xp(pcp, ncp, pcp, ncp, "Trainer");
            b_npc_faint_msg(n, msg);
            b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
            next = b_npc_alive(n);
            if (next >= 0) {
              n->active_pokemon = next;
              snprintf(msg, sizeof(msg), "Trainer sent out %s!",
                       pokemon_table[n->pokemon[next].pokemon_idx].identifier.c_str());
            } else {
              snprintf(msg, sizeof(msg), "Trainer has no more pokemon!");
            }
            continue;
          }
          msg[0] = '\0';
        }
        imm = b_process_status(ncp, smsg, "Trainer's");
        if (smsg[0]) { b_draw(pcp, ncp, "Trainer", smsg); refresh(); getch(); }
        if (ncp->hp <= 0) {
          b_gain_xp(pcp, ncp, pcp, ncp, "Trainer");
          b_npc_faint_msg(n, msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          next = b_npc_alive(n);
          if (next >= 0) {
            n->active_pokemon = next;
            snprintf(msg, sizeof(msg), "Trainer sent out %s!",
                     pokemon_table[n->pokemon[next].pokemon_idx].identifier.c_str());
          } else {
            snprintf(msg, sizeof(msg), "Trainer has no more pokemon!");
          }
          continue;
        }
        if (!imm && ncp->num_moves > 0) {
          b_apply_move(ncp, pcp, npc_mi, msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          if (pcp->hp <= 0) {
            b_pc_faint_msg(msg);
            b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
            if (!b_pc_alive()) continue;
            world.pc.active_pokemon = b_force_switch();
            snprintf(msg, sizeof(msg), "Go, %s!",
                     pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
          }
        }
      } else {
        imm = b_process_status(ncp, smsg, "Trainer's");
        if (smsg[0]) { b_draw(pcp, ncp, "Trainer", smsg); refresh(); getch(); }
        if (ncp->hp <= 0) {
          b_gain_xp(pcp, ncp, pcp, ncp, "Trainer");
          b_npc_faint_msg(n, msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          next = b_npc_alive(n);
          if (next >= 0) {
            n->active_pokemon = next;
            snprintf(msg, sizeof(msg), "Trainer sent out %s!",
                     pokemon_table[n->pokemon[next].pokemon_idx].identifier.c_str());
          } else {
            snprintf(msg, sizeof(msg), "Trainer has no more pokemon!");
          }
          continue;
        }
        if (!imm && ncp->num_moves > 0) {
          b_apply_move(ncp, pcp, npc_mi, msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          if (pcp->hp <= 0) {
            b_pc_faint_msg(msg);
            b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
            if (!b_pc_alive()) continue;
            world.pc.active_pokemon = b_force_switch();
            pcp = &world.pc.pokemon[world.pc.active_pokemon];
            snprintf(msg, sizeof(msg), "Go, %s! (turn forfeited)",
                     pokemon_table[pcp->pokemon_idx].identifier.c_str());
            b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
            msg[0] = '\0';
            continue;
          }
          msg[0] = '\0';
        }
        imm = b_process_status(pcp, smsg, "Your");
        if (smsg[0]) { b_draw(pcp, ncp, "Trainer", smsg); refresh(); getch(); }
        if (pcp->hp <= 0) continue;
        if (!imm) {
          b_apply_move(pcp, ncp, pc_mi, msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          if (ncp->hp <= 0) {
            b_gain_xp(pcp, ncp, pcp, ncp, "Trainer");
            b_npc_faint_msg(n, msg);
            b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
            next = b_npc_alive(n);
            if (next >= 0) {
              n->active_pokemon = next;
              snprintf(msg, sizeof(msg), "Trainer sent out %s!",
                       pokemon_table[n->pokemon[next].pokemon_idx].identifier.c_str());
            } else {
              snprintf(msg, sizeof(msg), "Trainer has no more pokemon!");
            }
            continue;
          }
        }
      }

    } else if (key == '2') {
      b_draw(pcp, ncp, "Trainer", "Bag: 1 Potion  2 Revive  ESC back");
      mvprintw(7, 0, "Potion(%d)  Revive(%d)", world.pc.potions, world.pc.revives);
      refresh();
      int bk = getch();
      if (bk == '1' && world.pc.potions > 0) {
        pcp->hp += 20;
        if (pcp->hp > pcp->stat[0]) pcp->hp = pcp->stat[0];
        world.pc.potions--;
        snprintf(msg, sizeof(msg), "Used Potion! %s +20 HP.",
                 pokemon_table[pcp->pokemon_idx].identifier.c_str());
        b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
      } else if (bk == '2' && world.pc.revives > 0) {
        int fi = -1;
        for (int i = 0; i < world.pc.num_pokemon; i++) {
          if (world.pc.pokemon[i].hp <= 0) { fi = i; break; }
        }
        if (fi >= 0) {
          world.pc.pokemon[fi].hp = world.pc.pokemon[fi].stat[0] / 2;
          world.pc.revives--;
          snprintf(msg, sizeof(msg), "Revived %s!",
                   pokemon_table[world.pc.pokemon[fi].pokemon_idx].identifier.c_str());
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
        } else { continue; }
      } else { continue; }
      if (ncp->num_moves > 0) {
        b_apply_move(ncp, pcp, npc_mi, msg);
        b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
        if (pcp->hp <= 0) {
          b_pc_faint_msg(msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          if (!b_pc_alive()) continue;
          world.pc.active_pokemon = b_force_switch();
          snprintf(msg, sizeof(msg), "Go, %s!",
                   pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
        }
      }

    } else if (key == '4') {
      sw = b_voluntary_switch();
      if (sw < 0) continue;
      world.pc.active_pokemon = sw;
      pcp = &world.pc.pokemon[sw];
      snprintf(msg, sizeof(msg), "Go, %s!", pokemon_table[pcp->pokemon_idx].identifier.c_str());
      b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
      if (ncp->num_moves > 0) {
        b_apply_move(ncp, pcp, npc_mi, msg);
        b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
        if (pcp->hp <= 0) {
          b_pc_faint_msg(msg);
          b_draw(pcp, ncp, "Trainer", msg); refresh(); getch();
          if (!b_pc_alive()) continue;
          world.pc.active_pokemon = b_force_switch();
          snprintf(msg, sizeof(msg), "Go, %s!",
                   pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
        }
      }
    } else {
      continue;
    }
  }
}

static void battle_wild(PokemonInst wild)
{
  char msg[256];
  char smsg[256];
  int key, sw, imm;
  int escape_attempts = 0;

  while (world.pc.active_pokemon < world.pc.num_pokemon &&
         world.pc.pokemon[world.pc.active_pokemon].hp <= 0) world.pc.active_pokemon++;
  if (world.pc.active_pokemon >= world.pc.num_pokemon) world.pc.active_pokemon = 0;

  snprintf(msg, sizeof(msg), "A wild %s appeared!",
           pokemon_table[wild.pokemon_idx].identifier.c_str());

  while (1) {
    PokemonInst *pcp = &world.pc.pokemon[world.pc.active_pokemon];

    if (!b_pc_alive()) {
      b_draw(pcp, &wild, "Wild", msg);
      mvprintw(6, 0, "You have no more pokemon!");
      refresh(); getch();
      return;
    }
    if (wild.hp <= 0) {
      b_draw(pcp, &wild, "Wild", msg);
      mvprintw(6, 0, "Wild %s fainted!",
               pokemon_table[wild.pokemon_idx].identifier.c_str());
      refresh(); getch();
      return;
    }

    b_draw(pcp, &wild, "Wild", msg);
    mvprintw(6, 0, "1 Fight  2 Bag  3 Run  4 Pokemon  [%dP]", world.pc.pokebucks);
    refresh();
    msg[0] = '\0';
    key = getch();

    int npc_mi = (wild.num_moves > 1) ? rand() % wild.num_moves : 0;

    if (key == '1') {
      if (pcp->num_moves == 0) {
        snprintf(msg, sizeof(msg), "Your pokemon has no moves!");
        continue;
      }
      int pc_mi = -1;
      while (pc_mi == -1) {
        b_draw(pcp, &wild, "Wild", "Choose a move (ESC: back):");
        for (int i = 0; i < pcp->num_moves; i++) {
          mvprintw(7 + i, 0, "%d. %-20s PP: %d/%d",
                   i + 1, b_move_name(pcp->move_id[i]),
                   pcp->pp[i], b_move_max_pp(pcp->move_id[i]));
        }
        refresh();
        int mk = getch();
        if (mk == 27) { pc_mi = -2; break; }
        if (mk >= '1' && mk < '1' + pcp->num_moves) {
          int idx = mk - '1';
          if (pcp->pp[idx] > 0) {
            pc_mi = idx;
          } else {
            b_draw(pcp, &wild, "Wild", "No PP left for that move!");
            refresh(); getch();
          }
        }
      }
      if (pc_mi < 0) continue;

      int pp_pc = b_move_priority(pcp->move_id[pc_mi]);
      int pp_w  = (wild.num_moves > 0) ? b_move_priority(wild.move_id[npc_mi]) : 0;
      int pc_first;
      if (pp_pc > pp_w)                     pc_first = 1;
      else if (pp_pc < pp_w)                pc_first = 0;
      else if (pcp->stat[5] > wild.stat[5]) pc_first = 1;
      else if (pcp->stat[5] < wild.stat[5]) pc_first = 0;
      else                                  pc_first = rand() % 2;

      if (pc_first) {
        imm = b_process_status(pcp, smsg, "Your");
        if (smsg[0]) { b_draw(pcp, &wild, "Wild", smsg); refresh(); getch(); }
        if (pcp->hp <= 0) continue;
        if (!imm) {
          b_apply_move(pcp, &wild, pc_mi, msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (wild.hp <= 0) {
            b_gain_xp(pcp, &wild, pcp, &wild, "Wild");
            continue;
          }
          msg[0] = '\0';
        }
        imm = b_process_status(&wild, smsg, "Wild");
        if (smsg[0]) { b_draw(pcp, &wild, "Wild", smsg); refresh(); getch(); }
        if (wild.hp <= 0) {
          b_gain_xp(pcp, &wild, pcp, &wild, "Wild");
          continue;
        }
        if (!imm && wild.num_moves > 0) {
          b_apply_move(&wild, pcp, npc_mi, msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (pcp->hp <= 0) {
            b_pc_faint_msg(msg);
            b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
            if (!b_pc_alive()) return;
            world.pc.active_pokemon = b_force_switch();
            snprintf(msg, sizeof(msg), "Go, %s!",
                     pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
          }
        }
      } else {
        imm = b_process_status(&wild, smsg, "Wild");
        if (smsg[0]) { b_draw(pcp, &wild, "Wild", smsg); refresh(); getch(); }
        if (wild.hp <= 0) {
          b_gain_xp(pcp, &wild, pcp, &wild, "Wild");
          continue;
        }
        if (!imm && wild.num_moves > 0) {
          b_apply_move(&wild, pcp, npc_mi, msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (pcp->hp <= 0) {
            b_pc_faint_msg(msg);
            b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
            if (!b_pc_alive()) return;
            world.pc.active_pokemon = b_force_switch();
            pcp = &world.pc.pokemon[world.pc.active_pokemon];
            snprintf(msg, sizeof(msg), "Go, %s! (turn forfeited)",
                     pokemon_table[pcp->pokemon_idx].identifier.c_str());
            b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
            msg[0] = '\0';
            continue;
          }
          msg[0] = '\0';
        }
        imm = b_process_status(pcp, smsg, "Your");
        if (smsg[0]) { b_draw(pcp, &wild, "Wild", smsg); refresh(); getch(); }
        if (pcp->hp <= 0) continue;
        if (!imm) {
          b_apply_move(pcp, &wild, pc_mi, msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (wild.hp <= 0) {
            b_gain_xp(pcp, &wild, pcp, &wild, "Wild");
            continue;
          }
        }
      }

    } else if (key == '2') {
      b_draw(pcp, &wild, "Wild", "Bag: 1 Potion  2 Revive  3 Pokeball  ESC back");
      mvprintw(7, 0, "Potion(%d)  Revive(%d)  Pokeball(%d)",
               world.pc.potions, world.pc.revives, world.pc.pokeballs);
      refresh();
      int bk = getch();
      if (bk == '1' && world.pc.potions > 0) {
        pcp->hp += 20;
        if (pcp->hp > pcp->stat[0]) pcp->hp = pcp->stat[0];
        world.pc.potions--;
        snprintf(msg, sizeof(msg), "Used Potion! %s +20 HP.",
                 pokemon_table[pcp->pokemon_idx].identifier.c_str());
        b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
      } else if (bk == '2' && world.pc.revives > 0) {
        int fi = -1;
        for (int i = 0; i < world.pc.num_pokemon; i++) {
          if (world.pc.pokemon[i].hp <= 0) { fi = i; break; }
        }
        if (fi >= 0) {
          world.pc.pokemon[fi].hp = world.pc.pokemon[fi].stat[0] / 2;
          world.pc.revives--;
          snprintf(msg, sizeof(msg), "Revived %s!",
                   pokemon_table[world.pc.pokemon[fi].pokemon_idx].identifier.c_str());
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        } else { continue; }
      } else if (bk == '3' && world.pc.pokeballs > 0) {
        world.pc.pokeballs--;
        const char *wname = pokemon_table[wild.pokemon_idx].identifier.c_str();
        int max_hp  = wild.stat[0];
        int curr_hp = (wild.hp > 0) ? wild.hp : 1;
        int cap_rt  = pokemon_capture_rate(wild.pokemon_idx);
        float a = (float)(3 * max_hp - 2 * curr_hp) * cap_rt / (3.0f * max_hp);
        if (a < 1.0f) a = 1.0f;
        int shakes;
        if (a >= 255.0f) {
          shakes = 4;
        } else {
          float bv = 1048560.0f / sqrtf(sqrtf(16711680.0f / a));
          shakes = 0;
          for (int s = 0; s < 4; s++) {
            if (rand() % 65536 < (int)bv) shakes++;
            else break;
          }
        }
        static const char *shk[4] = {
          "Threw a Pokeball!",
          "Threw a Pokeball! 3...",
          "Threw a Pokeball! 3... 2...",
          "Threw a Pokeball! 3... 2... 1...",
        };
        int show_up_to = (shakes < 3) ? shakes : 3;
        for (int s = 0; s <= show_up_to; s++) {
          b_draw(pcp, &wild, "Wild", shk[s]); refresh(); getch();
        }
        if (shakes == 4) {
          if (world.pc.num_pokemon < MAX_TRAINER_POKEMON) {
            wild.hp = 0;
            world.pc.pokemon[world.pc.num_pokemon++] = wild;
            snprintf(msg, sizeof(msg), "Caught %s!", wname);
            b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
            return;
          } else {
            snprintf(msg, sizeof(msg), "Caught %s! But party is full.", wname);
            b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
            return;
          }
        } else {
          snprintf(msg, sizeof(msg), "%s broke free!", wname);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        }
      } else { continue; }
      if (wild.hp > 0 && wild.num_moves > 0) {
        b_apply_move(&wild, pcp, npc_mi, msg);
        b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        if (pcp->hp <= 0) {
          b_pc_faint_msg(msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (!b_pc_alive()) return;
          world.pc.active_pokemon = b_force_switch();
          snprintf(msg, sizeof(msg), "Go, %s!",
                   pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
        }
      }

    } else if (key == '3') {
      escape_attempts++;
      int sp     = pcp->stat[5];
      int sw_div = wild.stat[5] / 4;
      if (sw_div < 1) sw_div = 1;
      int odds = (sp * 32 / sw_div) % 256 + 30 * escape_attempts;
      if (rand() % 256 < odds) {
        snprintf(msg, sizeof(msg), "Got away safely!");
        b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        return;
      }
      snprintf(msg, sizeof(msg), "Can't escape!");
      if (wild.num_moves > 0) {
        b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        b_apply_move(&wild, pcp, npc_mi, msg);
        b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        if (pcp->hp <= 0) {
          b_pc_faint_msg(msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (!b_pc_alive()) return;
          world.pc.active_pokemon = b_force_switch();
          snprintf(msg, sizeof(msg), "Go, %s!",
                   pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
        }
      }

    } else if (key == '4') {
      sw = b_voluntary_switch();
      if (sw < 0) continue;
      world.pc.active_pokemon = sw;
      pcp = &world.pc.pokemon[sw];
      snprintf(msg, sizeof(msg), "Go, %s!", pokemon_table[pcp->pokemon_idx].identifier.c_str());
      b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
      if (wild.num_moves > 0) {
        b_apply_move(&wild, pcp, npc_mi, msg);
        b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
        if (pcp->hp <= 0) {
          b_pc_faint_msg(msg);
          b_draw(pcp, &wild, "Wild", msg); refresh(); getch();
          if (!b_pc_alive()) return;
          world.pc.active_pokemon = b_force_switch();
          snprintf(msg, sizeof(msg), "Go, %s!",
                   pokemon_table[world.pc.pokemon[world.pc.active_pokemon].pokemon_idx].identifier.c_str());
        }
      }
    } else {
      continue;
    }
  }
}

void io_battle(character *aggressor, character *defender)
{
  npc *n = (npc *) ((aggressor == &world.pc) ? defender : aggressor);
  battle_trainer(n);
  io_display();
}

void io_encounter_pokemon(void)
{
  int dist, level;
  PokemonInst p;

  dist = abs(world.cur_idx[dim_x] - WORLD_SIZE / 2) +
         abs(world.cur_idx[dim_y] - WORLD_SIZE / 2);
  level = pokemon_level_for_dist(dist);
  p = generate_pokemon(level);
  battle_wild(p);
  io_display();
}

void io_bag(void)
{
  int i, key, fi;
  while (1) {
    clear();
    mvprintw(0, 0, "Bag: 1 Potion(%d)  2 Revive(%d)  ESC quit",
             world.pc.potions, world.pc.revives);
    for (i = 0; i < world.pc.num_pokemon; i++) {
      PokemonInst *p = &world.pc.pokemon[i];
      mvprintw(2 + i, 0, "%d. %-20s Lv.%-3d  HP: %d/%d",
               i + 1,
               pokemon_table[p->pokemon_idx].identifier.c_str(),
               p->level, p->hp > 0 ? p->hp : 0, p->stat[0]);
    }
    refresh();
    key = getch();
    if (key == 27) break;
    if (key == '1' && world.pc.potions > 0) {
      mvprintw(10, 0, "Use potion on which pokemon (1-%d)?", world.pc.num_pokemon);
      refresh();
      int pk = getch();
      if (pk >= '1' && pk < '1' + world.pc.num_pokemon) {
        int idx = pk - '1';
        if (world.pc.pokemon[idx].hp > 0 &&
            world.pc.pokemon[idx].hp < world.pc.pokemon[idx].stat[0]) {
          world.pc.pokemon[idx].hp += 20;
          if (world.pc.pokemon[idx].hp > world.pc.pokemon[idx].stat[0])
            world.pc.pokemon[idx].hp = world.pc.pokemon[idx].stat[0];
          world.pc.potions--;
        }
      }
    } else if (key == '2' && world.pc.revives > 0) {
      fi = -1;
      for (i = 0; i < world.pc.num_pokemon; i++) {
        if (world.pc.pokemon[i].hp <= 0) { fi = i; break; }
      }
      if (fi >= 0) {
        world.pc.pokemon[fi].hp = world.pc.pokemon[fi].stat[0] / 2;
        world.pc.revives--;
      }
    }
  }
  io_display();
}

void io_starter_select(void)
{
  PokemonInst choices[3];
  int i, key;

  for (i = 0; i < 3; i++) {
    choices[i] = generate_pokemon(1);
  }

  while (1) {
    clear();
    mvprintw(0, 0, "Choose your starter pokemon (press 1, 2, or 3):");
    for (i = 0; i < 3; i++) {
      mvprintw(2 + i * 5, 0, "--- Option %d ---", i + 1);
      io_print_pokemon_info(3 + i * 5, 0, &choices[i]);
    }
    refresh();
    key = getch();
    if (key >= '1' && key <= '3') {
      world.pc.pokemon[0] = choices[key - '1'];
      world.pc.num_pokemon = 1;
      break;
    }
  }
}

uint32_t move_pc_dir(uint32_t input, pair_t dest)
{
  dest[dim_y] = world.pc.pos[dim_y];
  dest[dim_x] = world.pc.pos[dim_x];

  switch (input) {
  case 1:
  case 2:
  case 3:
    dest[dim_y]++;
    break;
  case 4:
  case 5:
  case 6:
    break;
  case 7:
  case 8:
  case 9:
    dest[dim_y]--;
    break;
  }
  switch (input) {
  case 1:
  case 4:
  case 7:
    dest[dim_x]--;
    break;
  case 2:
  case 5:
  case 8:
    break;
  case 3:
  case 6:
  case 9:
    dest[dim_x]++;
    break;
  case '>':
    if (world.cur_map->map[world.pc.pos[dim_y]][world.pc.pos[dim_x]] ==
        ter_mart) {
      io_pokemart();
    }
    if (world.cur_map->map[world.pc.pos[dim_y]][world.pc.pos[dim_x]] ==
        ter_center) {
      io_pokemon_center();
    }
    break;
  }

  if (world.cur_map->cmap[dest[dim_y]][dest[dim_x]]) {
    if (dynamic_cast<npc *> (world.cur_map->cmap[dest[dim_y]][dest[dim_x]]) &&
        ((npc *) world.cur_map->cmap[dest[dim_y]][dest[dim_x]])->defeated) {
      // Some kind of greeting here would be nice
      return 1;
    } else if ((dynamic_cast<npc *>
                (world.cur_map->cmap[dest[dim_y]][dest[dim_x]]))) {
      io_battle(&world.pc, world.cur_map->cmap[dest[dim_y]][dest[dim_x]]);
      // Not actually moving, so set dest back to PC position
      dest[dim_x] = world.pc.pos[dim_x];
      dest[dim_y] = world.pc.pos[dim_y];
    }
  }
  
  if (move_cost[char_pc][world.cur_map->map[dest[dim_y]][dest[dim_x]]] ==
      DIJKSTRA_PATH_MAX) {
    return 1;
  }

  return 0;
}

void io_teleport_world(pair_t dest)
{
  /* mvscanw documentation is unclear about return values.  I believe *
   * that the return value works the same way as scanf, but instead   *
   * of counting on that, we'll initialize x and y to out of bounds   *
   * values and accept their updates only if in range.                */
  int x = INT_MAX, y = INT_MAX;
  
  world.cur_map->cmap[world.pc.pos[dim_y]][world.pc.pos[dim_x]] = NULL;

  echo();
  curs_set(1);
  do {
    mvprintw(0, 0, "Enter x [-200, 200]:           ");
    refresh();
    mvscanw(0, 21, (char *)"%d", &x);
  } while (x < -200 || x > 200);
  do {
    mvprintw(0, 0, "Enter y [-200, 200]:          ");
    refresh();
    mvscanw(0, 21, (char *)"%d", &y);
  } while (y < -200 || y > 200);

  refresh();
  noecho();
  curs_set(0);

  x += 200;
  y += 200;

  world.cur_idx[dim_x] = x;
  world.cur_idx[dim_y] = y;

  new_map(1);
  io_teleport_pc(dest);
}

void io_handle_input(pair_t dest)
{
  uint32_t turn_not_consumed;
  int key;

  do {
    switch (key = getch()) {
    case '7':
    case 'y':
    case KEY_HOME:
      turn_not_consumed = move_pc_dir(7, dest);
      break;
    case '8':
    case 'k':
    case KEY_UP:
      turn_not_consumed = move_pc_dir(8, dest);
      break;
    case '9':
    case 'u':
    case KEY_PPAGE:
      turn_not_consumed = move_pc_dir(9, dest);
      break;
    case '6':
    case 'l':
    case KEY_RIGHT:
      turn_not_consumed = move_pc_dir(6, dest);
      break;
    case '3':
    case 'n':
    case KEY_NPAGE:
      turn_not_consumed = move_pc_dir(3, dest);
      break;
    case '2':
    case 'j':
    case KEY_DOWN:
      turn_not_consumed = move_pc_dir(2, dest);
      break;
    case '1':
    case 'b':
    case KEY_END:
      turn_not_consumed = move_pc_dir(1, dest);
      break;
    case '4':
    case 'h':
    case KEY_LEFT:
      turn_not_consumed = move_pc_dir(4, dest);
      break;
    case '5':
    case ' ':
    case '.':
    case KEY_B2:
      dest[dim_y] = world.pc.pos[dim_y];
      dest[dim_x] = world.pc.pos[dim_x];
      turn_not_consumed = 0;
      break;
    case '>':
      turn_not_consumed = move_pc_dir('>', dest);
      break;
    case 'Q':
      dest[dim_y] = world.pc.pos[dim_y];
      dest[dim_x] = world.pc.pos[dim_x];
      world.quit = 1;
      turn_not_consumed = 0;
      break;
      break;
    case 't':
      io_list_trainers();
      turn_not_consumed = 1;
      break;
    case 'p':
      /* Teleport the PC to a random place in the map.              */
      io_teleport_pc(dest);
      turn_not_consumed = 0;
      break;
   case 'f':
      /* Fly to any map in the world.                                */
      io_teleport_world(dest);
      turn_not_consumed = 0;
      break;
    case 'B':
      io_bag();
      turn_not_consumed = 1;
      break;
    case 'q':
      /* Demonstrate use of the message queue.  You can use this for *
       * printf()-style debugging (though gdb is probably a better   *
       * option.  Not that it matters, but using this command will   *
       * waste a turn.  Set turn_not_consumed to 1 and you should be *
       * able to figure out why I did it that way.                   */
      io_queue_message("This is the first message.");
      io_queue_message("Since there are multiple messages, "
                       "you will see \"more\" prompts.");
      io_queue_message("You can use any key to advance through messages.");
      io_queue_message("Normal gameplay will not resume until the queue "
                       "is empty.");
      io_queue_message("Long lines will be truncated, not wrapped.");
      io_queue_message("io_queue_message() is variadic and handles "
                       "all printf() conversion specifiers.");
      io_queue_message("Did you see %s?", "what I did there");
      io_queue_message("When the last message is displayed, there will "
                       "be no \"more\" prompt.");
      io_queue_message("Have fun!  And happy printing!");
      io_queue_message("Oh!  And use 'Q' to quit!");

      dest[dim_y] = world.pc.pos[dim_y];
      dest[dim_x] = world.pc.pos[dim_x];
      turn_not_consumed = 0;
      break;
    default:
      /* Also not in the spec.  It's not always easy to figure out what *
       * key code corresponds with a given keystroke.  Print out any    *
       * unhandled key here.  Not only does it give a visual error      *
       * indicator, but it also gives an integer value that can be used *
       * for that key in this (or other) switch statements.  Printed in *
       * octal, with the leading zero, because ncurses.h lists codes in *
       * octal, thus allowing us to do reverse lookups.  If a key has a *
       * name defined in the header, you can use the name here, else    *
       * you can directly use the octal value.                          */
      mvprintw(0, 0, "Unbound key: %#o ", key);
      turn_not_consumed = 1;
    }
    refresh();
  } while (turn_not_consumed);
}
