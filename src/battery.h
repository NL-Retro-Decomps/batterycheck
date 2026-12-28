/* Types shared by the files of src/. Declarations only: a header with
 * function bodies changes VC5's code for what follows (docs/GOTCHAS.md). */
#ifndef BATTERY_H
#define BATTERY_H

typedef struct Object {                 /* 0x80 bytes */
    void (*behavior)(int n);            /* 0x00: called each tick; 0 = free slot */
    int x0;                             /* 0x04: x where it was created */
    int y0;                             /* 0x08 */
    int x;                              /* 0x0c: 16.16 pixels */
    int y;                              /* 0x10 */
    int vx;                             /* 0x14: velocity, 16.16 per tick */
    int vy;                             /* 0x18 */
    int accel;                          /* 0x1c: x acceleration (obj_flying_platform) */
    int accel_y;                        /* 0x20: y acceleration (obj_lift) */
    int counter;                        /* 0x24: ticks in this state */
    int frame;                          /* 0x28: sprite frame drawn */
    char pad_2c[0x30 - 0x2c];
    int creator;                        /* 0x30: the creating object's index; 0x4000 from an event */
    unsigned short anim;                /* 0x34: index into anims */
    unsigned short anim_set;            /* 0x36: set id; anim_sets[set] is its first anim */
    char pad_38[0x3a - 0x38];
    char freeze;                      /* 0x3a: from a bullet: puts the target in state 0x17 (0x407870); -1 = immune */
    char pad_3b;
    char anim_frame;                    /* 0x3c: frame within the animation */
    char hit_mode;                      /* 0x3d: 1 in most templates */
    char health;                      /* 0x3e: negative = (open) */
    char pad_3f[0x40 - 0x3f];
    char kind;                          /* 0x40: low nibble a class (0, 5, 8 seen) */
    unsigned char state;                /* 0x41 */
    unsigned short points;              /* 0x42 */
    unsigned char event;                /* 0x44: the event id it was created from (obj_pickup, 0x40bd00) */
    char direction;                     /* 0x45 */
    char hit_flash;                      /* 0x46: 5 set by 0x408eb0 */
    unsigned char prev_state;             /* 0x47: the state before state 0x17 (0x407870) */
    char pad_48[0x50 - 0x48];
    int field_50;                       /* 0x50: a period or second counter */
    int xspeed;                         /* 0x54; width in pixels for obj_404c60 */
    int yspeed;                         /* 0x58 */
    int field_5c;                       /* 0x5c */
    int field_60;                       /* 0x60 */
    int field_64;                       /* 0x64: water: the surface y at rest */
    int field_68;                       /* 0x68: water: depth in pixels */
    int field_6c;                       /* 0x6c */
    int field_70;                       /* 0x70 */
    int field_74;                       /* 0x74: obj_boss: a second animation step */
    unsigned char sound_channel;        /* 0x78 */
    char pad_79[0x80 - 0x79];
} Object;

typedef struct Anim {                   /* 8 bytes, table at 0x4a77c0 */
    unsigned short count;               /* 0x0: frames */
    unsigned short pad_2;
    unsigned short *frames;             /* 0x4 */
} Anim;

#ifndef NO_NUMBERS                      /* quads.c: with /FR a #define counts too */
/* Names for the fixed numbers of the game. They are here and not in a header of their own because every included file is one
 * more symbol to VC5, which changes the code of obj_lift and obj_stamper; a #define is not (docs/MATCHING.md).
 *
 * Where the names come from:
 * - Events, sounds and animation sets: LIKELY and better. The number is the original's; the name says what the
 *   behaviour that uses it does (docs/research/gameplay.md, objects.md) and what the pictures of the set show.
 * - Player animations: the number is CONFIRMED to be both the state and the animation in set 13 (0x409f00); the name says
 *   what the pictures show and when the code asks for it.
 * - Object states and classes: STRONGLY SUPPORTED. What the code does with them; the words are those of the engine's
 *   sister game, in the order the JJ2+ scripting documentation lists them (STATE, HANDLING), and every one used here
 *   fits what the behaviours do. STATE_ASLEEP is past the end of that list and is our word.
 * A number without a name here is one nobody uses or understands yet.
 */

/* Events: what a level puts on a tile, and the kind of an object (Object.event, event_info) */
#define EVENT_SOUND_NEAR        1
#define EVENT_BELT              10      /* moves what stands on it */
#define EVENT_EXIT              17
#define EVENT_START             29
#define EVENT_BATTERY_HOLDER    33
#define EVENT_FLOAT             35
#define EVENT_PUMP              37
#define EVENT_LIFT              38
#define EVENT_TURN              39      /* lifts and platforms turn round here */
#define EVENT_FLYING_PLATFORM   40
#define EVENT_PUMP_2            41
#define EVENT_CHARGING_GATE     42
#define EVENT_STAMPER_LONG      43
#define EVENT_STAMPER           44
#define EVENT_WATER             46
#define EVENT_CONVEYOR          47
#define EVENT_SUCTION_TUBE      48
#define EVENT_DRIP              50
#define EVENT_SUCKER_ORANGE     51
#define EVENT_SUCKER_RED        52
#define EVENT_FREDDY            53
#define EVENT_RAIN              54
#define EVENT_TELEVISION        55
#define EVENT_BOSS              56
#define EVENT_UMBRELLA          58
#define EVENT_NOTHING           59      /* frees itself */
#define EVENT_HEAD              60      /* a life */
#define EVENT_CHECKPOINT        61
#define EVENT_FULL_BATTERY      62
#define EVENT_SUPER_BATTERY     63
#define EVENT_VALUES            65
#define EVENT_RED_BUTTON        66
#define EVENT_FLY_TO_CREATOR    67      /* an empty battery on its way into the battery holder */
#define EVENT_THROWN            68      /* the boss's ball of electricity */
#define EVENT_EMPTY_BATTERY     69
#define EVENT_PARTICLE_BURSTS   70

/* Animation sets of the game's .j2a: anim_sets[SET_x] is the first animation */
#define SET_BOSS                0
#define SET_TELEVISION          1
#define SET_CONVEYOR            2
#define SET_HOLDER              3       /* the battery holder, the checkpoint */
#define SET_SUCKER_RED          4
#define SET_PANEL               5       /* the counters and the energy bar */
#define SET_FLOAT               7
#define SET_DROPS               8       /* rain and drips */
#define SET_FONT                9
#define SET_FREDDY              10
#define SET_LIFT                12
#define SET_PLAYER              13
#define SET_MENU                14      /* no pictures, only the menu's sounds */
#define SET_UMBRELLA            15
#define SET_PICKUPS             16
#define SET_FLYING_PLATFORM     17
#define SET_CHARGING_GATE       19
#define SET_STAMPER_LONG        21
#define SET_SUCKER_ORANGE       22
#define SET_BURST               23
#define SET_BUBBLE              24
#define SET_SUCTION_TUBE        25
#define SET_STAMPER             26

/* Animations in SET_BOSS */
#define BOSS_RAGE               0
#define BOSS_IDLE               1
#define BOSS_TAUNT_1            2
#define BOSS_TAUNT_2            3
#define BOSS_FALL               4
#define BOSS_BEATEN             5
#define BOSS_SHOCKED            6
#define BOSS_EYES               7
#define BOSS_BUTTON_RISE        8
#define BOSS_BUTTON_FLASH       9
#define BOSS_BUTTON_PRESSED     10
#define BOSS_HURT_1             11
#define BOSS_HURT_2             12
#define BOSS_HURT_3             13
#define BOSS_THROW              14
#define BOSS_BALL_GROW          15
#define BOSS_BALL_FLY           16
#define BOSS_TEXT               17      /* "LAAT LEGE BATTERIJEN NIET LIGGEN" */
#define BOSS_SMOKE              18

/* Animations in SET_PANEL */
#define PANEL_EMPTY             0
#define PANEL_EMPTY_TENS        1
#define PANEL_EMPTY_ONES        2
#define PANEL_ENERGY            3
#define PANEL_ENERGY_BAR        4
#define PANEL_FULL              5
#define PANEL_FULL_TENS         6
#define PANEL_FULL_ONES         7
#define PANEL_EMPTY_SMALL       8       /* small ones: what flies to its counter */
#define PANEL_HEAD_SMALL        9
#define PANEL_SUPER_SMALL       10
#define PANEL_FULL_SMALL        11

/* Player.state, state_wanted, idle_state: the animation in SET_PLAYER */
#define PLAYER_TEETER           0x00    /* on the edge of a drop */
#define PLAYER_SWAP_FULL        0x01    /* puts a full battery in the holder */
#define PLAYER_SWAP_SUPER       0x05
#define PLAYER_CHARGE           0x07    /* in the charging gate */
#define PLAYER_CRUSHED_STAMPER  0x09
#define PLAYER_CRUSHED_STANDING 0x0a    /* while standing on an object */
#define PLAYER_CRUSHED          0x0b
#define PLAYER_COLLAPSE         0x0c    /* out of energy */
#define PLAYER_FADE             0x0d
#define PLAYER_DROWN            0x0e
#define PLAYER_DROWN_FADE       0x0f
#define PLAYER_LOOK_DOWN        0x10
#define PLAYER_LOOK_DOWN_HOLD   0x11
#define PLAYER_LOOK_DOWN_END    0x12
#define PLAYER_SHOCKED          0x16
#define PLAYER_GRABBED_ORANGE   0x17
#define PLAYER_GRABBED_RED      0x18
#define PLAYER_FALL_NEAR_WATER  0x19
#define PLAYER_SPLASH           0x1a
#define PLAYER_TONGUE_START     0x1b    /* idle: pulls at its tongue */
#define PLAYER_TONGUE           0x1c
#define PLAYER_IDLE_END         0x1d
#define PLAYER_DANCE_START      0x1e    /* idle: kicks its legs, hand on its head */
#define PLAYER_DANCE            0x1f
#define PLAYER_YAWN             0x20
#define PLAYER_TIRED            0x21    /* at rest with energy up to ENERGY_LOW */
#define PLAYER_STAND            0x22
#define PLAYER_REST             0x23
#define PLAYER_REST_BLINK       0x24
#define PLAYER_START_WALK       0x25
#define PLAYER_START_TIRED      0x26
#define PLAYER_START_RUN        0x27
#define PLAYER_LEAP_START       0x28    /* a jump while moving */
#define PLAYER_LEAP_RISE        0x29
#define PLAYER_LEAP_TURN        0x2a
#define PLAYER_LEAP_FALL        0x2b
#define PLAYER_LEAP_LAND        0x2c
#define PLAYER_POSE             0x32    /* idle: waves, shows its muscles */
#define PLAYER_STOP_SLOW        0x35
#define PLAYER_STOP             0x36
#define PLAYER_STOP_FAST        0x37
#define PLAYER_WALK             0x38
#define PLAYER_TUBE_RISE        0x39    /* in a suction tube: not drawn */
#define PLAYER_TUBE_OUT         0x3a
#define PLAYER_TUBE_IN          0x3b
#define PLAYER_WALK_TIRED       0x3c
#define PLAYER_APPEAR           0x3e
#define PLAYER_RUN              0x40
#define PLAYER_FLOAT            0x41
#define PLAYER_SWIM             0x42
#define PLAYER_LOOK_UP          0x43
#define PLAYER_LOOK_UP_HOLD     0x44
#define PLAYER_LOOK_UP_END      0x45
#define PLAYER_JUMP_START       0x46    /* a jump straight up */
#define PLAYER_JUMP_RISE        0x47
#define PLAYER_JUMP_TURN        0x48
#define PLAYER_JUMP_FALL        0x49
#define PLAYER_JUMP_LAND        0x4a

/* Pictures in SET_PLAYER that are not the player */
#define PIC_EMPTY_FLYING        2
#define PIC_EMPTY_SPARKS        3
#define PIC_EMPTY_BATTERY       4
#define PIC_FULL_BATTERY        6
#define PIC_SPARK               0x3d
#define PIC_SUPER_BATTERY       0x3f

/* player_anim_set's last argument. With ANIM_WALK, ANIM_STOP or ANIM_REST the function chooses the animation itself */
#define ANIM_ONCE               1
#define ANIM_KEEP_FRAME         2
#define ANIM_WALK               4
#define ANIM_STOP               8
#define ANIM_REST               0x10

/* Player.energy */
#define ENERGY_FULL             7000
#define ENERGY_HALF             3500    /* above it the player runs */
#define ENERGY_LOW              1050    /* up to it the player is tired */

/* Object.state */
#define STATE_START             0
#define STATE_SLEEP             1
#define STATE_KILL              3
#define STATE_WALK              5
#define STATE_JUMP              6
#define STATE_FIRE              7
#define STATE_FLY               8
#define STATE_EXPLODE           10
#define STATE_HIT               14
#define STATE_ACTION            16
#define STATE_FALL              19
#define STATE_FLOATFALL         20
#define STATE_FREEZE            23
#define STATE_TURN              27
#define STATE_IDLE              28
#define STATE_EXTRA             29
#define STATE_WAIT              31
#define STATE_LAND              32
#define STATE_ASLEEP            36

/* Object.kind & 0xf: what touching it does (player_touch_object, 0x40bd00) */
#define KIND_ENEMY              0
#define KIND_BULLET             1
#define KIND_HAZARD             2
#define KIND_PICKUP             5
#define KIND_TAKEN              6       /* a pickup that flies off */
#define KIND_SPECIAL            8       /* its behaviour does it */

/* Object.hit_mode: what a bullet does to it (object_damage). There are no bullets left in this game */
#define HIT_IGNORE              1
#define HIT_STOP                2       /* the bullet is gone, the object unharmed */
#define HIT_DETECT              3
#define HIT_MASK                3
#define HIT_RICOCHET            4
#define HIT_NO_FREEZE           8

/* Sounds: sound_play and sound_loop */
#define SOUND_BOSS_BEATEN       0x00
#define SOUND_ELECTRIC          0x01    /* the boss throws, the red button works */
#define SOUND_BALL_GROW         0x02
#define SOUND_BALL_HIT          0x03
#define SOUND_BOSS_HURT_1       0x04
#define SOUND_BOSS_HURT_2       0x05
#define SOUND_BOSS_HURT_3       0x06
#define SOUND_CONVEYOR          0x08
#define SOUND_RED_WALK          0x09
#define SOUND_RED_SPIT_1        0x0a    /* the red sucker after it had the player */
#define SOUND_RED_SPIT_2        0x0b
#define SOUND_BATTERY_IN        0x0c
#define SOUND_LIFT              0x0d
#define SOUND_JUMP              0x13
#define SOUND_TONGUE            0x14
#define SOUND_DANCE             0x15
#define SOUND_SPLASH            0x16
#define SOUND_SWIM              0x17
#define SOUND_DROWN             0x18
#define SOUND_CRUSHED           0x1a
#define SOUND_TUBE_IN           0x1b
#define SOUND_TUBE_OUT          0x1c
#define SOUND_GRABBED           0x1d
#define SOUND_CHARGE            0x1e
#define SOUND_DROP              0x1f
#define SOUND_SWAP              0x20
#define SOUND_STEP_1            0x24
#define SOUND_STEP_2            0x25
#define SOUND_SHATTER           0x26
#define SOUND_COLLAPSE          0x27
#define SOUND_COLLAPSE_END      0x28
#define SOUND_RAINDROP          0x2b
#define SOUND_FULL_BATTERY      0x2c
#define SOUND_SUPER_BATTERY     0x2d
#define SOUND_HEAD              0x2e
#define SOUND_FALLING           0x2f
#define SOUND_LAND              0x30
#define SOUND_YAWN              0x31
#define SOUND_POSE_1            0x34
#define SOUND_POSE_2            0x35
#define SOUND_STAMPER           0x37
#define SOUND_PROPELLER         0x38    /* flying platform, umbrella */
#define SOUND_WATER_LEVEL       0x39
#define SOUND_PUMP              0x3a
#define SOUND_CHECKPOINT        0x3b
#define SOUND_BRAKE             0x3c
#define SOUND_ORANGE_WALK       0x3f
#define SOUND_ORANGE_SPIT_1     0x40
#define SOUND_ORANGE_SPIT_2     0x41
#define SOUND_SUCTION           0x42

/* Slot.kind: particles. What the code does with each (particles_update); the words are ours */
#define PARTICLE_DEBRIS         1       /* bounces */
#define PARTICLE_EMBER          2       /* falls slowly and smokes */
#define PARTICLE_SMOKE          3       /* wobbles upwards */
#define PARTICLE_DRIP           4
#define PARTICLE_SPARK          5
#define PARTICLE_SCORE          6       /* a number */
#define PARTICLE_RAIN           7
#define PARTICLE_BUBBLE         8
#define PARTICLE_BURST          9
#define PARTICLE_TILE           0x40    /* and up: a piece of a tile */

/* game_exit_state: why the level or the menu ended */
#define EXIT_NONE               0
#define EXIT_QUIT               4
#define EXIT_NO_LIVES           5
#define EXIT_LEVEL              6       /* go on with cur_level.name: the next level, or a saved game */
#endif

#endif
