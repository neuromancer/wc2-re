/*
 *  Game data enumerations and on-disk record layouts.
 *
 *  Sources, in descending order of trust:
 *
 *  1. THIS BINARY. Anything marked "verified" was read from the retail
 *     executable itself,
 *     usually from an ordered string table.  Where the community documentation
 *     and the binary disagree, the binary wins and the difference is noted.
 *  2. WCMissionTools (../WCMissionTools), a MODULE/CAMP/BRIEFING parser built
 *     from the data files.  It names the fields the game loads; it does not
 *     know what the code calls them.
 *  3. WingCommanderArduinoBridge (../WingCommanderArduinoBridge), which reads
 *     the DOS build's memory live.  Its offsets are DOS-segment relative and do
 *     NOT apply here, but the field ORDER within the pilot record does, because
 *     both builds compile the same struct.
 *
 *  The MODULE record layouts below are the ON-DISK format.  The in-memory
 *  tables are different sizes -- the per-object table at 0x0046C97A has a
 *  0x36-byte stride against the 42-byte disk ship record, and the nav table has
 *  a 0x1F-byte stride against the 77-byte disk nav record -- so a disk field
 *  offset is a hint about what exists, never about where it lives at runtime.
 */
#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stddef.h>

/* --------------------------------------------------------------------------
 * Original object model.  BRAINS.C uses the fields class[] and type[]; the FM
 * Towns debug table supplies the ObjectClass order, while the Sega CD inspector
 * preserves the original ObjectType identifiers.  The Win32 type-name strings
 * at 0x004684D4 corroborate ordinals 0-32 ("Star post" is the display name for
 * the internal KILRATHI_BASE identifier).
 * -------------------------------------------------------------------------- */
enum ObjectClass {
    OBJECT_CLASS_NULL         = 0,
    OBJECT_CLASS_FUTURION     = 1,
    OBJECT_CLASS_STAR         = 2,
    OBJECT_CLASS_PLANET       = 3,
    OBJECT_CLASS_DUST         = 4,
    OBJECT_CLASS_EXPLOSION    = 5,
    OBJECT_CLASS_DEBRIS       = 6,
    OBJECT_CLASS_FIXED_OBJECT = 7,
    OBJECT_CLASS_PROJECTILE   = 8,
    OBJECT_CLASS_ASTEROID     = 9,
    OBJECT_CLASS_MINE         = 10,
    OBJECT_CLASS_MISSILE      = 11,
    OBJECT_CLASS_SHIP         = 12,
    OBJECT_CLASS_CAPITAL_SHIP = 13,
    OBJECT_CLASS_BASE         = 14
};

enum ObjectType {
    OBJECT_TYPE_HORNET                    = 0,
    OBJECT_TYPE_RAPIER                    = 1,
    OBJECT_TYPE_SCIMITAR                  = 2,
    OBJECT_TYPE_RAPTOR                    = 3,
    OBJECT_TYPE_VENTURE                   = 4,
    OBJECT_TYPE_DILLIGENT                 = 5,  /* original misspelling */
    OBJECT_TYPE_DRAYMAN                   = 6,
    OBJECT_TYPE_EXETER                    = 7,
    OBJECT_TYPE_TIGERS_CLAW               = 8,
    OBJECT_TYPE_SALTHI                    = 9,
    OBJECT_TYPE_DRALTHI                   = 10,
    OBJECT_TYPE_KRANT                     = 11,
    OBJECT_TYPE_GRATHA                    = 12,
    OBJECT_TYPE_JALTHI                    = 13,
    OBJECT_TYPE_SPIKERI                   = 14,
    OBJECT_TYPE_DORKIR                    = 15,
    OBJECT_TYPE_LUMBARI                   = 16,
    OBJECT_TYPE_RALARI                    = 17,
    OBJECT_TYPE_FRALTHI                   = 18,
    OBJECT_TYPE_SNAKEIR                   = 19,
    OBJECT_TYPE_SIVAR                     = 20,
    OBJECT_TYPE_KILRATHI_BASE             = 21,
    OBJECT_TYPE_ASTEROID_FIELD            = 22,
    OBJECT_TYPE_MINE_FIELD                = 23,
    OBJECT_TYPE_LASER_CANNON              = 24,
    OBJECT_TYPE_NEUTRON_PARTICLE_GUN      = 25,
    OBJECT_TYPE_MASS_DRIVER_CANNON        = 26,
    OBJECT_TYPE_TURRET                    = 27,
    OBJECT_TYPE_DUMB_FIRE_MISSILE         = 28,
    OBJECT_TYPE_HEAT_SEEKING_MISSILE      = 29,
    OBJECT_TYPE_FF_MISSILE                = 30,
    OBJECT_TYPE_IMAGE_RECOGNITION_MISSILE = 31,
    OBJECT_TYPE_TORPEDO                   = 32,
    OBJECT_TYPE_SPACE_MINE                = 33,
    OBJECT_TYPE_ASTEROID1                 = 34,
    OBJECT_TYPE_ASTEROID2                 = 35,
    OBJECT_TYPE_ASTEROID3                 = 36,
    OBJECT_TYPE_ASTEROID4                 = 37,
    OBJECT_TYPE_ASTEROID5                 = 38,
    OBJECT_TYPE_ASTEROID6                 = 39,
    OBJECT_TYPE_ROCK_CHUNK                = 40,
    OBJECT_TYPE_DEBRIS_SHIP_GIRDER_CHUNK  = 41,
    OBJECT_TYPE_DEBRIS_SHIP_TUBING        = 42,
    OBJECT_TYPE_DEBRIS_METAL_SHEET        = 43,
    OBJECT_TYPE_DEBRIS_WING               = 44,
    OBJECT_TYPE_HYPERSPACE_JUMP_FLASH     = 45,
    OBJECT_TYPE_DEBRIS_O_RING             = 46,
    OBJECT_TYPE_DEBRIS_PIPE               = 47,
    OBJECT_TYPE_EXPLOSION0                = 48,
    OBJECT_TYPE_EXPLOSION1                = 49,
    OBJECT_TYPE_EXPLOSION2                = 50,
    OBJECT_TYPE_LASER_SPARK               = 51,
    OBJECT_TYPE_RED_SPARK                 = 52,
    OBJECT_TYPE_BLUE_SPARK                = 53,
    OBJECT_TYPE_SPARK_TRAIL               = 54,
    OBJECT_TYPE_THRUSTERS                 = 55,
    OBJECT_TYPE_EJECTED_PILOT             = 56,
    OBJECT_TYPE_DEBRIS_GLASS              = 57,
    OBJECT_TYPE_TYPES                     = 58, /* original enum terminator */
    OBJECT_TYPE_COUNT                     = OBJECT_TYPE_TYPES,
    OBJECT_TYPE_SPACE_DUST                = 59,
    OBJECT_TYPE_DEBRIS_DUST               = 60
};

/* BRAINS.C switch bodies line up exactly with these three Amiga debug tables. */
enum ShipMissionType {
    MISSION_TYPE_NONE              = -1,
    MISSION_TYPE_PATROL            = 0,
    MISSION_TYPE_ESCORT            = 1,
    MISSION_TYPE_STRIKE            = 2,
    MISSION_TYPE_DEFEND            = 3,
    MISSION_TYPE_WINGMAN           = 4,
    MISSION_TYPE_ROUT              = 5,
    MISSION_TYPE_GOTO_WARP         = 6,
    MISSION_TYPE_WARP_ARRIVE       = 7,
    MISSION_TYPE_RENDEZVOUS        = 8,
    MISSION_TYPE_COME_HOME         = 9,
    MISSION_TYPE_CANNED_SEQUENCE   = 10,
    MISSION_TYPE_BOGUS_AVOID_CRASH = 11,
    MISSION_TYPE_SPLIT_PATROL      = 12
};

enum ShipObjective {
    OBJECTIVE_NONE            = -1,
    OBJECTIVE_NAV_POINT       = 0,
    OBJECTIVE_HOME_BASE       = 1,
    OBJECTIVE_GUARD           = 2,
    OBJECTIVE_REACH_SHIP      = 3,
    OBJECTIVE_DESTROY_SHIP    = 4,
    OBJECTIVE_WANDER          = 7,
    OBJECTIVE_ENGAGE_ENEMY    = 8,
    OBJECTIVE_EVADE_ENEMY     = 9,
    OBJECTIVE_HOLD_FORMATION  = 10,
    OBJECTIVE_BREAK_FORMATION = 11
};

enum ShipTactic {
    TACTIC_NONE            = -1,
    TACTIC_CRUISE          = 0,
    TACTIC_SIT_STILL       = 1,
    TACTIC_SCOUT_AHEAD     = 2,
    TACTIC_LAG_BEHIND      = 3,
    TACTIC_RAM             = 4,
    TACTIC_AVOID_OBJECT    = 5,
    TACTIC_WARP_OUT        = 6,
    TACTIC_WARP_IN         = 7,
    TACTIC_HEAD_HOME       = 8,
    TACTIC_CHASE           = 9,
    TACTIC_LOOK_OUT        = 10,
    TACTIC_APPROACH_TARGET = 11,
    TACTIC_TARGETTING      = 12, /* original spelling */
    TACTIC_SHAKE_ENEMY     = 13,
    TACTIC_ZIP_AWAY        = 14,
    TACTIC_RETREAT         = 15,
    TACTIC_SELF_DEFENSE    = 16,
    TACTIC_PICK_ATTACK     = 17
};

/* Side is a 32-bit enum in the Win32 image; do not collapse side[] to bytes. */
enum Side {
    SIDE_IMPERIAL = 0,
    SIDE_KILRATHI = 1,
    SIDE_NEUTRAL  = 2
};

/* Sega CD's inspector identifies this as the original Rating enum, not a pilot
 * id.  The four humorous tail identifiers are source placeholders; Win32 maps
 * its separate Bhurak/Dakhath/Khajja/Bakhtosh display-name table onto them. */
enum Rating {
    RATING_PROVINCIAL = 0,
    RATING_LINE       = 1,
    RATING_CRACK      = 2,
    RATING_ELITE      = 3,
    RATING_FANATICAL  = 4,
    RATING_ACE_SPIRIT = 5,
    RATING_ACE_HUNTER = 6,
    RATING_ACE_BOSSMAN = 7,
    RATING_ACE_ICEMAN = 8,
    RATING_ACE_ANGEL  = 9,
    RATING_ACE_PALADIN = 10,
    RATING_ACE_MANIAC = 11,
    RATING_ACE_KNIGHT = 12,
    RATING_ACE_PLAYER = 13,
    RATING_ACE_HEWEY  = 14,
    RATING_ACE_LEWEY  = 15,
    RATING_ACE_DEWEY  = 16,
    RATING_ACE_DAFFY  = 17
};

/* Amiga's live AI inspector preserves this dispatch-table order.  Win32 has
 * three additional slots (44-46); their identifiers are not present in any
 * recovered release, so they remain explicitly unknown. */
enum ShipManeuver {
    MANEUVER_NONE             = -1,
    MANEUVER_WARPING_IN       = 0,
    MANEUVER_WARPING_OUT      = 1,
    MANEUVER_VEER_AWAY        = 2,
    MANEUVER_DRIFT            = 3,
    MANEUVER_FULL_AHEAD       = 4,
    MANEUVER_THINKING         = 5,
    MANEUVER_RAM_MISSILE      = 6,
    MANEUVER_KICK_STOP        = 7,
    MANEUVER_TIGHT_LOOP       = 8,
    MANEUVER_HARD_BRAKE       = 9,
    MANEUVER_SIT_N_SPIN       = 10,
    MANEUVER_TURN_N_SPIN      = 11,
    MANEUVER_BURNOUT          = 12,
    MANEUVER_WABBLE           = 13,
    MANEUVER_ROLL_OVER        = 14,
    MANEUVER_HARD_TURN        = 15,
    MANEUVER_FISH_HOOK        = 16,
    MANEUVER_SPLIT_LEFT       = 17,
    MANEUVER_SIT_N_FIRE       = 18,
    MANEUVER_KICKIT           = 19,
    MANEUVER_TURN_N_KICK      = 20,
    MANEUVER_OUTA_HERE        = 21,
    MANEUVER_DROP_A_MINE      = 22,
    MANEUVER_SPLIT_RIGHT      = 23,
    MANEUVER_ZIG_ZAG          = 24,
    MANEUVER_GLOAT            = 25,
    MANEUVER_TAIL_FIRE        = 26,
    MANEUVER_TARGET_LASER     = 27,
    MANEUVER_TARGET_MISSILE   = 28,
    MANEUVER_STRAFE_ENEMY     = 29,
    MANEUVER_STRAFE_N_ROLL    = 30,
    MANEUVER_KILL_MISSILE     = 31,
    MANEUVER_SUICIDE_RUN      = 32,
    MANEUVER_ZIG_ZAG_PITCH    = 33,
    MANEUVER_SAFE_BRAKE       = 34,
    MANEUVER_TURN_N_FIRE      = 35,
    MANEUVER_GET_DISTANCE     = 36,
    MANEUVER_CORKSCREW        = 37,
    MANEUVER_INTERCEPT        = 38,
    MANEUVER_TRY2TAIL         = 39,
    MANEUVER_ZIP_PAST         = 40,
    MANEUVER_BUZZ_DEBRIS      = 41,
    MANEUVER_LINE_UP_DROP     = 42,
    MANEUVER_CHILL            = 43,
    MANEUVER_UNKNOWN_44       = 44,
    MANEUVER_UNKNOWN_48       = 48,
    MANEUVER_UNKNOWN_49       = 49
};

enum SpecialManeuver {
    SPECIAL_MANEUVER_NONE          = -1,
    SPECIAL_MANEUVER_NORMAL        = 0,
    SPECIAL_MANEUVER_AFTERBURNER   = 1,
    SPECIAL_MANEUVER_BOGUS_LOOP    = 2,
    SPECIAL_MANEUVER_SUPER_BRAKE   = 3,
    SPECIAL_MANEUVER_BOGUS_PUSH    = 4,
    SPECIAL_MANEUVER_KILL_ENGINES  = 5,
    SPECIAL_MANEUVER_STOP_DRIFT    = 6,
    SPECIAL_MANEUVER_LOST_CONTROL  = 7,
    SPECIAL_MANEUVER_BLOWING_UP    = 8,
    SPECIAL_MANEUVER_UNKNOWN_9     = 9
};

/* --------------------------------------------------------------------------
 * Comm menu.  VERIFIED: the pointer table at 0x0046AF90 indexes these six
 * strings, laid out consecutively from 0x0046AFF8.
 * -------------------------------------------------------------------------- */
enum CommMenuEntry {
    COMM_NEVER_MIND      = 0,     /* "Never mind..."     */
    COMM_ATTACK_TARGET   = 1,     /* "Attack my target!" */
    COMM_HELP_ME_OUT     = 2,     /* "Help me out here"  */
    COMM_RETURN_TO_BASE  = 3,     /* "Return to base."   */
    COMM_DIE_FURBALL     = 4,     /* "Die furball!"      */
    COMM_SLAG_OFF        = 5      /* "Slag off!"         */
};

/* --------------------------------------------------------------------------
 * MODULE on-disk records (WCMissionTools).  Reproduced as sizes and field
 * offsets rather than structs: the loader reads these into differently shaped
 * runtime tables, so declaring a C struct over them would assert a layout the
 * code does not use.
 *
 *   Nav record, 77 bytes
 *     0   30  name
 *     30   1  nav type (0 hidden, 1 visible, 2-5 follow-up waves)
 *     31   1  sphere radius, x1000
 *     32  12  X, Y, Z as 3-byte signed integers
 *     45   8  four (trigger type, target nav) pairs; 0 off, 1 on, 255 none
 *     53   2  preload ship class indices (at 53 and 55)
 *     57  20  ten ship indices, 2 bytes each, 255 empty
 *
 *   Ship record, 42 bytes
 *     0    1  ship class          22   6  rotation X, Y, Z (int16)
 *     2    1  allegiance          28   2  speed x10, or hazard-field radius
 *     4    1  leader index        30   1  AI level 0-4
 *     6    1  order               32   1  pilot id
 *     8    1  formation slot      39   1  secondary target index
 *     10  12  X, Y, Z position    40   1  formation group
 *                                 41   1  primary target index
 *
 *   Map / flight-plan record, 64 bytes
 *     0    1  objective icon (0 square, 1 home triangle, 2 cross,
 *                             3 green circle, 4 red circle)
 *     1    1  target nav index
 *     2   61  description text
 *
 * Coordinates are 3-byte little-endian signed: uint16 low word plus uint8 high
 * byte, minus 16777216 when the high byte is >= 128.
 * -------------------------------------------------------------------------- */
typedef struct FixedVector {
    int x;
    int y;
    int z;
}
#ifdef SDL_PORT
__attribute__((packed))
#endif
FixedVector;

/* Descriptor used by the legacy near-memory allocator.  Descriptors grow
 * downward from the end of the managed region. */
typedef struct NearHeapBlock {
    int address;
    unsigned int sizeAndFlags;
} NearHeapBlock;

/* One of the 30 fireworks animated by TheEndFireWorks.  The 0x0C-byte stride
 * is explicit in the Win32 accesses at 0x0042D270-0x0042D384. */
typedef struct FireworkState {
    short frame;                    /* +0x00: -1 while the slot is free */
    short x;                        /* +0x02 */
    short y;                        /* +0x04 */
    short variant;                  /* +0x06: one of three 8-frame runs */
    int soundHandle;                /* +0x08 */
} FireworkState;

typedef char FireworkState_size_must_be_0x0c[
    sizeof(FireworkState) == 0x0c ? 1 : -1];

/* One of the paired projectiles crossing the campaign-victory scene. */
#pragma pack(push, 2)
typedef struct CampaignVictoryProjectile {
    int x;                           /* +0x00 */
    int y;                           /* +0x04 */
    int depth;                       /* +0x08 */
    short screenX;                   /* +0x0C */
    short screenY;                   /* +0x0E */
    short flip;                      /* +0x10 */
    int scale;                       /* +0x12: -1 while inactive */
} CampaignVictoryProjectile;
#pragma pack(pop)

typedef char CampaignVictoryProjectile_size_must_be_0x16[
    sizeof(CampaignVictoryProjectile) == 0x16 ? 1 : -1];

/* WC2 runtime object-type records.  The 0xF3-byte stride and the named fields
 * are fixed by accesses throughout the ship/object code; unknown slots retain
 * offset names until their purpose is established. */
#pragma pack(push, 1)
typedef struct ObjectTypeData {
    char displayName[20];              /* +0x00 */
    short objectClass;                 /* +0x14 */
    short resourceType;                /* +0x16 */
    short field_18;                    /* +0x18 */
    short collisionRadius;             /* +0x1A */
    short radarRadius;                 /* +0x1C */
    short scale;                       /* +0x1E */
    short animationDelay;              /* +0x20 */
    int lifetime;                      /* +0x22 */
    short damageCapacity;              /* +0x26 */
    short explosionDamage;             /* +0x28 */
    short maximumVelocity;             /* +0x2A */
    short cruiseVelocity;              /* +0x2C */
    unsigned char *animation;          /* +0x2E */
    int acceleration;                  /* +0x32 */
    short pitchRate;                   /* +0x36 */
    short yawRate;                     /* +0x38 */
    short rollRate;                    /* +0x3A */
    short afterburnerVelocity;         /* +0x3C */
    unsigned char weaponLoadout[0xA1]; /* +0x3E */
    short shieldFore;                  /* +0xDF */
    short shieldAft;                   /* +0xE1 */
    short armorFront;                  /* +0xE3 */
    short armorRear;                   /* +0xE5 */
    short armorLeft;                   /* +0xE7 */
    short armorRight;                  /* +0xE9 */
    unsigned char *shapeSet;           /* +0xEB */
    unsigned char *shape;              /* +0xEF */
} ObjectTypeData;
#pragma pack(pop)

#ifndef SDL_PORT
typedef char ObjectTypeData_size_must_be_0xf3[
    sizeof(ObjectTypeData) == 0xf3 ? 1 : -1];
typedef char ObjectTypeData_objectClass_must_be_at_0x14[
    offsetof(ObjectTypeData, objectClass) == 0x14 ? 1 : -1];
typedef char ObjectTypeData_weaponLoadout_must_be_at_0x3e[
    offsetof(ObjectTypeData, weaponLoadout) == 0x3e ? 1 : -1];
#endif

/* Compact three-axis offset used by the formation tables.  Unlike a
 * FixedVector, each component is a 16-bit distance. */
typedef struct ShortVector {
    short x;
    short y;
    short z;
} ShortVector;

/* WC2 stores sixteen ten-byte weapon entries after a signed count byte. */
#pragma pack(push, 1)
typedef struct ShipWeaponSlot {
    short type;                        /* +0x00: spawned object type */
    ShortVector mount;                 /* +0x02: hardpoint offset */
    signed char disabled;              /* +0x08 */
    signed char weaponType;            /* +0x09: object-data index */
} ShipWeaponSlot;
#pragma pack(pop)

#ifdef __cplusplus
typedef char ShipWeaponSlot_size_must_be_0x0a[
    sizeof(ShipWeaponSlot) == 0x0a ? 1 : -1];
#else
/* One row of g_aShipWeapons and of ObjectTypeData.weaponLoadout:
 * the slot count, then the slots.  Indexing the row as this record lets the
 * count and member offsets fold into one constant.  The array bound also
 * checks the ten-byte slot size.  (No C++ unit uses it; there it would add
 * implicit members and their keys.) */
#pragma pack(push, 1)
struct ShipLoadout {
    signed char count;
    ShipWeaponSlot slots[sizeof(ShipWeaponSlot) == 0x0a ? 16 : -1];
};
#pragma pack(pop)
#endif

enum ReleaseWeaponObjectType {
    OBJECT_DATA_DART_DUMB_FIRE_MISSILE = 0x0f,
    OBJECT_DATA_JAVELIN_HEAT_SEEKING_MISSILE = 0x10,
    OBJECT_DATA_PILUM_FRIEND_OR_FOE_MISSILE = 0x11,
    OBJECT_DATA_SPICULUM_IMAGE_RECOGNITION_MISSILE = 0x12,
    OBJECT_DATA_TORPEDO = 0x13,
    OBJECT_DATA_CHAFF_POD = 0x14
};

enum HazardObjectType {
    OBJECT_DATA_ASTEROID_FIELD = 0x05,
    OBJECT_DATA_SPACE_MINE = 0x15,
    OBJECT_DATA_ASTEROID1 = 0x16
};

enum EffectObjectType {
    OBJECT_DATA_PROJECTILE_IMPACT_EFFECT = 0x27,
    OBJECT_DATA_SHIP_DAMAGE_EFFECT_FIRST = 0x28,
    OBJECT_DATA_EJECTION_POD = 0x2c,
    OBJECT_DATA_STAR = 0x2d
};

typedef struct ShortPoint {
    short x;
    short y;
} ShortPoint;

typedef struct CockpitBarDefinition {
    short direction;
    short left;
    short top;
    short right;
    short bottom;
    short length;
    short filledFrame;
    short emptyFrame;
} CockpitBarDefinition;

/* Inclusive screen-space bounds used by the cockpit target-box renderer. */
typedef struct ShortRect {
    short left;
    short top;
    short right;
    short bottom;
} ShortRect;

/* One cockpit scanner's centre and inclusive cursor limits. */
typedef struct CockpitScannerGeometry {
    short centerX;
    short centerY;
    short minimumX;
    short minimumY;
    short maximumX;
    short maximumY;
} CockpitScannerGeometry;

/* Packet 13 in PCSHIP.Vnn supplies the per-ship cockpit geometry and frame
 * tables.  The word at +0xF7 and the point array at +0xF9 are intentionally
 * unaligned in the original packet. */
#pragma pack(push, 1)
typedef struct CockpitResourceLayout {
    ShortPoint hudMessageOrigin;                 /* +0x000 */
    ShortPoint damagePositions[4];               /* +0x004 */
    short lightX[7];                             /* +0x014 */
    short lightY[7];                             /* +0x022 */
    signed char lightOffFrame[7];                /* +0x030 */
    signed char lightOnFrame[7];                 /* +0x037 */
    CockpitBarDefinition bars[8];                /* +0x03E */
    ShortPoint readoutOrigins[4];                /* +0x0BE */
    ShortRect leftVduBounds;                     /* +0x0CE */
    ShortRect rightVduBounds;                    /* +0x0D6 */
    CockpitScannerGeometry scanner;              /* +0x0DE */
    ShortRect pilotHandBounds;                   /* +0x0EA */
    ShortPoint pilotHandOrigin;                  /* +0x0F2 */
    signed char field_f6;                        /* +0x0F6 */
    short field_f7;                              /* +0x0F7 */
    ShortPoint weaponDisplayPositions[16];       /* +0x0F9 */
    signed char targetLockDisplayEnabled;        /* +0x139 */
} CockpitResourceLayout;
#pragma pack(pop)

/* Each target-camera overlay entry occupies 0x20 bytes in cockpit packet 14.
 * The two coordinate/frame triplets are selected when the overlay is enabled
 * and disabled respectively. */
#pragma pack(push, 1)
typedef struct CockpitTargetCameraOverlay {
    unsigned char field_0[2];             /* +0x00 */
    short enabledX;                       /* +0x02 */
    short enabledY;                       /* +0x04 */
    unsigned char field_6[6];             /* +0x06 */
    short enabledFrame;                   /* +0x0C */
    unsigned char field_e[4];             /* +0x0E */
    short disabledX;                      /* +0x12 */
    short disabledY;                      /* +0x14 */
    unsigned char field_16[6];            /* +0x16 */
    short disabledFrame;                  /* +0x1C */
    unsigned char field_1e[2];            /* +0x1E */
} CockpitTargetCameraOverlay;
#pragma pack(pop)

/* The 140-word cockpit table at 0x0046E008.  Five ship cockpits use the
 * viewport/scanner/hand rectangles; the four readout origins also contain a
 * sixth sentinel entry used by the original table indexing. */
typedef struct CockpitLayout {
    ShortPoint readoutOrigins[4][6];
    ShortRect leftVduBounds[5];
    ShortRect rightVduBounds[5];
    CockpitScannerGeometry scanner[5];
    short scannerPadding[2];
    ShortRect pilotHandBounds[5];
} CockpitLayout;

/* Header shared by the static and packet-backed view geometries.  fadeData is
 * a variable-length sequence in loaded packets, but four words are sufficient
 * for each built-in geometry at 0x0049D4E8. */
typedef struct ScreenViewportGeometry {
    short width;
    short height;
    short originX;
    short originY;
    short fadeData[4];
} ScreenViewportGeometry;

#pragma pack(push, 1)
/* Packet 6 in each PCSHIP file starts with a count followed by offsets to the
 * four cockpit view geometries. */
typedef struct ScreenViewportPacket {
    unsigned short geometryCount;
    short geometryOffsets[4];
} ScreenViewportPacket;

/* INSTALL.DAT uses fixed 16-byte records.  The last byte is the logical-file
 * id used to build the runtime lookup table. */
typedef struct DiskFileRecord {
    char name[13];
    signed char diskNumber;
    unsigned char fileClass;
    unsigned char logicalFile;
} DiskFileRecord;
#pragma pack(pop)

/* The leading offsets in every BRIEFING.xxx mission packet. */
typedef struct BriefingPacketHeader {
    unsigned int briefingScene;
    unsigned int briefingText;
    unsigned int debriefingScene;
    unsigned int debriefingText;
    unsigned int recRoomScene0;
    unsigned int recRoomText0;
    unsigned int recRoomScene2;
    unsigned int recRoomText2;
    unsigned int recRoomScene1;
    unsigned int recRoomText1;
} BriefingPacketHeader;

/* Caller-owned storage accepted by DecompressPacketSection. */
typedef struct PacketDecompressionWorkspace {
    unsigned char decoder[0x3020];
    unsigned char input[0x400];
} PacketDecompressionWorkspace;

#pragma pack(push, 1)
typedef struct InputManagerState {
    unsigned char field_0[0x0d];
    void *cursorShape;
    unsigned char field_11[0x10];
} InputManagerState;
#pragma pack(pop)

typedef struct InputPumpContext {
    void (*pump)(void);
    struct Viewport *viewport;
} InputPumpContext;

#pragma pack(push, 1)
typedef struct CannedSceneBufferHeader {
    unsigned int byteCount;
    short nextFrame;
} CannedSceneBufferHeader;

typedef struct CannedSceneRecordHeader {
    unsigned int opcode;
    short frame;
} CannedSceneRecordHeader;

typedef struct CannedSceneObjectEventRecord {
    unsigned int opcode;
    short frame;
    int event;
    signed char object;
    signed char owner;
    short objectType;
    short counter;
    short scale;
    FixedVector velocity;
    FixedVector position;
    unsigned int nextOffset;
    short endMarker;
} CannedSceneObjectEventRecord;

typedef struct CannedSceneObjectStateRecord {
    unsigned int opcode;
    short frame;
    signed char object;
    FixedVector velocity;
    FixedVector up;
    FixedVector forward;
    int mode;
    unsigned int nextOffset;
    short endMarker;
} CannedSceneObjectStateRecord;

typedef struct CannedSceneBriefingCharacterRecord {
    unsigned int opcode;
    short frame;
    signed char character;
    signed char pose;
    short animationFrame;
    unsigned int nextOffset;
    short endMarker;
} CannedSceneBriefingCharacterRecord;

typedef struct CannedSceneMusicCommandRecord {
    unsigned int opcode;
    short frame;
    int track;
    int command;
    short enabled;
    unsigned int nextOffset;
    short endMarker;
} CannedSceneMusicCommandRecord;
#pragma pack(pop)

typedef char CannedSceneObjectEventRecord_size_must_be_0x30[
    sizeof(CannedSceneObjectEventRecord) == 0x30 ? 1 : -1];

typedef char CannedSceneObjectStateRecord_size_must_be_0x35[
    sizeof(CannedSceneObjectStateRecord) == 0x35 ? 1 : -1];

typedef char CannedSceneRecordHeader_size_must_be_6[
    sizeof(CannedSceneRecordHeader) == 6 ? 1 : -1];

typedef char CannedSceneBriefingCharacterRecord_size_must_be_0x10[
    sizeof(CannedSceneBriefingCharacterRecord) == 0x10 ? 1 : -1];

typedef char CannedSceneMusicCommandRecord_size_must_be_0x16[
    sizeof(CannedSceneMusicCommandRecord) == 0x16 ? 1 : -1];

#ifndef SDL_PORT
typedef char InputManagerState_size_must_be_0x21[
    sizeof(InputManagerState) == 0x21 ? 1 : -1];
#endif

#pragma pack(push, 1)
typedef struct MusicResource {
    void *packet;
    short loaded;
} MusicResource;
#pragma pack(pop)

#ifndef SDL_PORT
typedef char MusicResource_size_must_be_6[
    sizeof(MusicResource) == 6 ? 1 : -1];
#endif

typedef char CockpitLayout_size_must_be_0x118[
    sizeof(CockpitLayout) == 0x118 ? 1 : -1];
typedef char CockpitResourceLayout_size_must_be_0x13a[
    sizeof(CockpitResourceLayout) == 0x13a ? 1 : -1];
typedef char CockpitTargetCameraOverlay_size_must_be_0x20[
    sizeof(CockpitTargetCameraOverlay) == 0x20 ? 1 : -1];
typedef char ScreenViewportGeometry_size_must_be_0x10[
    sizeof(ScreenViewportGeometry) == 0x10 ? 1 : -1];
typedef char DiskFileRecord_size_must_be_0x10[
    sizeof(DiskFileRecord) == 0x10 ? 1 : -1];
typedef char BriefingPacketHeader_size_must_be_0x28[
    sizeof(BriefingPacketHeader) == 0x28 ? 1 : -1];
#pragma pack(push, 1)
typedef struct NavMapLabel {
    short x;
    short y;
    short colour;
    const char *text;
} NavMapLabel;
#pragma pack(pop)

#ifndef SDL_PORT
typedef char NavMapLabel_size_must_be_0x0a[
    sizeof(NavMapLabel) == 0x0a ? 1 : -1];
#endif

/* Marker geometry and palette slots for one mission-objective type. */
typedef struct NavMapObjectiveStyle {
    short markerType;
    short markerSize;
    unsigned char *unvisitedColour;
    unsigned char *markerColour;
    unsigned char *labelColour;
} NavMapObjectiveStyle;

#ifndef SDL_PORT
typedef char NavMapObjectiveStyle_size_must_be_0x10[
    sizeof(NavMapObjectiveStyle) == 0x10 ? 1 : -1];
#endif

/* One selectable title-screen image and its inclusive mouse hit bounds. */
typedef struct TitleMenuRegion {
    short frame;
    short left;
    short top;
    short right;
    short bottom;
} TitleMenuRegion;

/* One packet-backed pointer slot in a scene resource list. */
#ifdef SDL_PORT
typedef unsigned char *PackedResourcePointer
    __attribute__((aligned(1)));
#endif
#pragma pack(push, 1)
typedef struct PacketResourceDescriptor {
#ifdef SDL_PORT
    PackedResourcePointer *resource;
#else
    unsigned char **resource;
#endif
    char *fileName;
    short section;
} PacketResourceDescriptor;

/* A decoded WC2 scene chunk.  The retail code addresses the allocation at
 * +2 and the number of entries at +6, so this record is byte packed. */
typedef struct SceneResourceTable {
    short type;
    void *data;
    short count;
} SceneResourceTable;

typedef struct ScenePacketHeader {
    int formOffset;
} ScenePacketHeader;

typedef struct SceneHotspot {
    short left;
    short top;
    short right;
    short bottom;
    unsigned char selection;
} SceneHotspot;
#pragma pack(pop)

#ifndef SDL_PORT
typedef char PacketResourceDescriptor_size_must_be_0x0a[
    sizeof(PacketResourceDescriptor) == 0x0a ? 1 : -1];
typedef char SceneResourceTable_size_must_be_0x08[
    sizeof(SceneResourceTable) == 0x08 ? 1 : -1];
typedef char SceneHotspot_size_must_be_0x09[
    sizeof(SceneHotspot) == 0x09 ? 1 : -1];
#endif

/* Six packed TrainSim ranking records begin at 0x005A7C30.  The five-byte
 * stride is explicit in every getter, setter, and ranking-table scan. */
#pragma pack(push, 1)
typedef struct HighScoreEntry {
    signed char pilotIndex;
    unsigned int score;
} HighScoreEntry;
#pragma pack(pop)

/* Campaign pilot records are copied from the nine-entry template at
 * 0x00470108 into 0x005988D0.  The high-score code addresses the callsign at
 * +0x0E, while PostMission updates the mission and kill totals at +0x20 and
 * +0x22. */
#pragma pack(push, 1)
typedef struct PilotRecord {
    char name[14];                    /* +0x00 */
    char callsign[14];                /* +0x0E */
    short portrait;                   /* +0x1C */
    short rank;                       /* +0x1E */
    short missions;                   /* +0x20 */
    short kills;                      /* +0x22 */
    short personality;                /* +0x24 */
} PilotRecord;

typedef struct CampaignDate {
    short day;
    short year;
} CampaignDate;

/* One packed command in BRIEFING.000's scene stream.  The Win32 director
 * advances these records with a 13-byte stride retained from the DOS data. */
typedef struct ConversationSceneRecord {
    signed char shot;                 /* +0x00 */
    signed char textColour;           /* +0x01 */
    signed char talker;               /* +0x02 */
    short duration;                   /* +0x03 */
    short testsOffset;                /* +0x05 */
    short textOffset;                 /* +0x07 */
    short mouthAnimationOffset;       /* +0x09 */
    short faceAnimationOffset;        /* +0x0B */
} ConversationSceneRecord;

/* One actor in the briefing-room long shot.  The packed 18-byte records at
 * 0x0046E218 carry both the seated-body origin and the independently scaled
 * portrait animation used by the original WC1 briefing renderer. */
typedef struct BriefingCharacterLayout {
    short bodyX;                      /* +0x00 */
    short bodyY;                      /* +0x02 */
    short portraitX;                  /* +0x04 */
    short portraitY;                  /* +0x06 */
    short scale;                      /* +0x08 */
    signed char visible;              /* +0x0A */
    signed char firstPortraitFrame;   /* +0x0B */
    signed char portraitFrameCount;   /* +0x0C */
    const signed char *animation;     /* +0x0D */
    signed char animationPhase;       /* +0x11, mutable scene state */
} BriefingCharacterLayout;

/* One runtime object in the packet-driven scene-animation interpreter.  The
 * packet stores a 0x36-byte array for each scene, followed by bytecode streams
 * that animate position, rotation, scale and frame. */
typedef struct SceneAnimationObject {
    short layer;                      /* +0x00: 0 tiles frames horizontally */
    short scriptOffset;               /* +0x02: offset into definition packet */
    signed char *scriptStart;         /* +0x04 */
    signed char *scriptCursor;        /* +0x08 */
    signed char *repeatCursor;        /* +0x0C */
    unsigned short goalFlags;         /* +0x10 */
    short delay;                      /* +0x12 */
    unsigned char *shape;             /* +0x14 */
    short x;                          /* +0x18 */
    short y;                          /* +0x1A */
    short rotation;                   /* +0x1C */
    short scale;                      /* +0x1E */
    short frame;                      /* +0x20 */
    short deltaX;                     /* +0x22 */
    short deltaY;                     /* +0x24 */
    short deltaRotation;              /* +0x26 */
    short deltaScale;                 /* +0x28 */
    short deltaFrame;                 /* +0x2A */
    short goalX;                      /* +0x2C */
    short goalY;                      /* +0x2E */
    short goalRotation;               /* +0x30 */
    short goalScale;                  /* +0x32 */
    short goalFrame;                  /* +0x34 */
} SceneAnimationObject;

/* WC2's cinematic interpreter keeps packet-backed resource lists in a packed
 * linked record.  The byte-index arrays select a name from packedFilenames and
 * the first packet section to load; loadedPackets caches the resulting packet. */
typedef struct CutsceneResourceTable {
    short owner;                           /* +0x00 */
    short count;                           /* +0x02 */
    const unsigned char *filenameIndices;  /* +0x04 */
    const unsigned char *sectionIndices;   /* +0x08 */
    char *packedFilenames;                  /* +0x0C */
    void **loadedPackets;                  /* +0x10 */
    struct CutsceneResourceTable *next;    /* +0x14 */
} CutsceneResourceTable;

/* A SPRT/PLNE/SEQU/SCNE resource group has parallel DATA and SCRP halves.
 * Each half carries resource pointers, symbol names, and the runtime indices
 * assigned while the container is linked to its parent resource level.  The
 * symbol lookup walks whichever half it was asked for through this view. */
typedef struct CutsceneObjectResourceHalf {
    unsigned char inheritedCount;           /* +0x00 */
    unsigned char count;                    /* +0x01 */
    void **entries;                         /* +0x02 */
    short *runtimeIndices;                  /* +0x06 */
    short localCount;                       /* +0x0A */
    char **symbols;                         /* +0x0C */
    short *symbolIndices;                   /* +0x10 */
    short symbolCount;                      /* +0x14 */
} CutsceneObjectResourceHalf;

typedef struct CutsceneObjectResourceList {
    unsigned char inheritedDataCount;       /* +0x00 */
    unsigned char dataCount;                /* +0x01 */
    void **dataEntries;                     /* +0x02 */
    short *dataRuntimeIndices;              /* +0x06 */
    short localDataCount;                   /* +0x0A */
    char **dataSymbols;                     /* +0x0C */
    short *dataSymbolIndices;               /* +0x10 */
    short dataSymbolCount;                  /* +0x14 */
    unsigned char inheritedScriptCount;     /* +0x16 */
    unsigned char scriptCount;              /* +0x17 */
    unsigned char **scripts;                /* +0x18 */
    short *scriptRuntimeIndices;            /* +0x1C */
    short localScriptCount;                 /* +0x20 */
    char **scriptSymbols;                   /* +0x22 */
    short *scriptSymbolIndices;             /* +0x26 */
    short scriptSymbolCount;                /* +0x2A */
    short owner;                            /* +0x2C */
    struct CutsceneObjectResourceList *next;/* +0x2E */
} CutsceneObjectResourceList;

typedef struct CutsceneTextResource {
    short owner;                            /* +0x00 */
    char **entries;                         /* +0x02 */
    struct CutsceneTextResource *next;      /* +0x06 */
} CutsceneTextResource;

typedef struct CutsceneSoundEffect {
    struct CutsceneSoundEffect *next;       /* +0x00 */
    short resourceIndex;                    /* +0x04 */
    void *sound;                            /* +0x06 */
} CutsceneSoundEffect;

typedef struct CutsceneMusicNode {
    unsigned char resourceIndex;            /* +0x00 */
    void *packet;                           /* +0x01 */
    struct CutsceneMusicNode *next;         /* +0x05 */
    struct CutsceneMusicNode *previous;     /* +0x09 */
} CutsceneMusicNode;

typedef struct CutscenePlane {
    signed char active;                     /* +0x00 */
    signed char visible;                    /* +0x01 */
    unsigned char *scriptStart;             /* +0x02 */
    unsigned char *scriptCursor;            /* +0x06 */
    short *locals;                          /* +0x0A */
    short spriteCount;                      /* +0x0E */
    unsigned char *spriteIndices;           /* +0x10 */
    signed char deltaX;                     /* +0x14 */
    signed char deltaY;                     /* +0x15 */
    signed char deltaDepth;                 /* +0x16 */
    short x;                                /* +0x17 */
    short y;                                /* +0x19 */
    short depth;                            /* +0x1B */
    short rotation;                         /* +0x1D */
    short scale;                            /* +0x1F */
    unsigned short drawFlags;               /* +0x21 */
    short owner;                            /* +0x23 */
    short waitTicks;                        /* +0x25 */
    int waitStart;                          /* +0x27 */
} CutscenePlane;

typedef struct CutsceneSequence {
    signed char active;                     /* +0x00 */
    short planeCount;                       /* +0x01 */
    unsigned char *planeIndices;            /* +0x03 */
    unsigned char field_7[4];               /* +0x07 */
    unsigned char *scriptStart;             /* +0x0B */
    unsigned char *scriptCursor;            /* +0x0F */
    short *locals;                          /* +0x13 */
    short waitTicks;                        /* +0x17 */
    int waitStart;                          /* +0x19 */
    short owner;                            /* +0x1D */
} CutsceneSequence;

typedef struct CutsceneScene {
    signed char active;                     /* +0x00 */
    short sequenceCount;                    /* +0x01 */
    unsigned char *sequenceIndices;         /* +0x03 */
    unsigned char field_7[4];               /* +0x07 */
    unsigned char *scriptStart;             /* +0x0B */
    unsigned char *scriptCursor;            /* +0x0F */
    short *locals;                          /* +0x13 */
    short owner;                            /* +0x17 */
} CutsceneScene;

/* Type 4 objects in the WC2 cinematic renderer stream a long FLIC as batches
 * of packet sections.  The unaligned pointer fields prove that this remains a
 * packed DOS-era record. */
typedef struct SceneFlicObject {
    signed char active;                    /* +0x00 */
    signed char visible;                   /* +0x01 */
    signed char tick;                      /* +0x02 */
    signed char field_3;                   /* +0x03 */
    short drawType;                        /* +0x04 */
    unsigned char *shape;                  /* +0x06 */
    short baseFrame;                       /* +0x0A */
    short finalFrame;                      /* +0x0C */
    short currentFrame;                    /* +0x0E */
    unsigned char *linkedScript;            /* +0x10 */
    unsigned char *scriptStart;             /* +0x14 */
    unsigned char *scriptCursor;            /* +0x18 */
    short waitTicks;                        /* +0x1C */
    int waitStart;                          /* +0x1E */
    short delayFrames;                      /* +0x22 */
    short *locals;                          /* +0x24 */
    signed char deltaX;                     /* +0x28 */
    signed char deltaY;                     /* +0x29 */
    signed char deltaDepth;                 /* +0x2A */
    short x;                               /* +0x2B */
    short y;                               /* +0x2D */
    short field_2f;                        /* +0x2F */
    short rotation;                        /* +0x31 */
    short scale;                           /* +0x33 */
    unsigned short drawFlags;              /* +0x35 */
    short segmentStartFrame;               /* +0x37 */
    short segmentEndFrame;                 /* +0x39 */
    const char *filename;                  /* +0x3B */
    short nextSection;                     /* +0x3F */
    short context;                         /* +0x41 */
    unsigned int decoderState;             /* +0x43 */
    short owner;                           /* +0x47 */
    short linkedOwner;                     /* +0x49 */
} SceneFlicObject;

typedef struct SceneFlicCacheEntry {
    unsigned char *shape;
    void *auxiliaryAllocation;
} SceneFlicCacheEntry;

/* SCRAMBLE.VGA uses five compact actors while the pilot approaches and
 * boards the selected fighter.  The two pointers are deliberately unaligned:
 * the retail Win32 table at 0x004657B0 has a packed 0x18-byte stride. */
typedef struct ScrambleAnimationActor {
    short x;                          /* +0x00 */
    short y;                          /* +0x02 */
    short deltaX;                     /* +0x04 */
    short deltaY;                     /* +0x06 */
    signed char baseFrame;            /* +0x08 */
    signed char animationFrame;       /* +0x09; -1 disables the script */
    signed char animationState;       /* +0x0A */
    const unsigned short *animation;  /* +0x0B */
    unsigned char *shape;             /* +0x0F */
    short angle;                      /* +0x13 */
    short scale;                      /* +0x15 */
    signed char flip;                 /* +0x17 */
} ScrambleAnimationActor;

/* Per-fighter decorative sprite positions used by the scramble/landing
 * renderer.  Each of the four player fighters owns 32 packed entries. */
typedef struct ScrambleShipDetail {
    signed char frame;                /* +0x00 */
    short x;                          /* +0x01 */
    short y;                          /* +0x03 */
} ScrambleShipDetail;

enum CampaignBadgeIndex {
    CAMPAIGN_BADGE_FIRST_MISSION = 2,
    CAMPAIGN_BADGE_SHIP_TYPE_BASE = 3,
    CAMPAIGN_BADGE_FIVE_KILLS = 7,
    CAMPAIGN_BADGE_TWENTY_FIVE_KILLS = 8,
    CAMPAIGN_BADGE_FIVE_MISSIONS = 9,
    CAMPAIGN_BADGE_TEN_MISSIONS = 10,
    CAMPAIGN_BADGE_FIFTEEN_MISSIONS = 11
};

/* The complete persistent campaign record copied by ResetCampaignData.  The
 * four bytes at +0x44 are the ace-state flags; the following eight bytes are
 * two dates, rather than a single twelve-byte flag array as the old placeholder
 * declaration implied. */
typedef struct CampaignState {
    PilotRecord *currentPilot;        /* +0x00 */
    enum ObjectType playerShipType;   /* +0x04 */
    unsigned char medals[5];          /* +0x08 */
    unsigned char badges[12];         /* +0x0D */
    signed char currentMission;       /* +0x19 */
    signed char currentSeries;        /* +0x1A */
    signed char seriesHistoryCount;   /* +0x1B */
    signed char seriesHistory[8];     /* +0x1C */
    int personalityDeathMission[8];   /* +0x24 */
    unsigned char aceFlags[4];        /* +0x44 */
    CampaignDate currentDate;         /* +0x48 */
    CampaignDate elapsedDate;         /* +0x4C */
    short promotionScore;             /* +0x50 */
    short missionScore;               /* +0x52 */
    short seriesScore;                /* +0x54 */
    short campaignIndex;              /* +0x56 */
} CampaignState;

/* SAVEGAME.WLD stores the two leading 32-bit campaign values and the eight
 * personality-death mission values as signed 16-bit quantities.  The remaining
 * fields retain their packed runtime order. */
typedef struct SaveGameDiskCampaignState {
    short currentPilot;                /* +0x00 */
    short playerShipType;              /* +0x02 */
    unsigned char medals[5];           /* +0x04 */
    unsigned char badges[12];          /* +0x09 */
    signed char currentMission;        /* +0x15 */
    signed char currentSeries;         /* +0x16 */
    signed char seriesHistoryCount;    /* +0x17 */
    signed char seriesHistory[8];      /* +0x18 */
    short personalityDeathMission[8];  /* +0x20 */
    unsigned char aceFlags[4];         /* +0x30 */
    CampaignDate currentDate;          /* +0x34 */
    CampaignDate elapsedDate;          /* +0x38 */
    short promotionScore;              /* +0x3C */
    short missionScore;                /* +0x3E */
    short seriesScore;                 /* +0x40 */
    short campaignIndex;               /* +0x42 */
} SaveGameDiskCampaignState;

/* WC2 keeps the current/default pilot identity and campaign cursor in one
 * packed 0x60-byte record.  The string widths and the late series/mission
 * fields are fixed by the accesses in the startup controller and personnel
 * database.  Fields whose purpose is not yet established retain offset names. */
#pragma pack(push, 1)
typedef struct PilotProfile {
    char firstName[25];               /* +0x00 */
    char lastName[25];                /* +0x19 */
    char callsign[13];                /* +0x32 */
    short rank;                       /* +0x3F */
    short field_41;                   /* +0x41 */
    short field_43;                   /* +0x43 */
    unsigned char field_45[0x11];     /* +0x45 */
    short series;                     /* +0x56 */
    short mission;                    /* +0x58 */
    short missionScore;               /* +0x5A */
    short playerShipType;             /* +0x5C */
    short field_5e;                   /* +0x5E */
} PilotProfile;

typedef struct PersonnelFileSlot {
    short occupied;                  /* +0x00 */
    char description[36];            /* +0x02 */
} PersonnelFileSlot;

/* Variable-length WC2 campaign globals.  The on-disk word count determines
 * the saved byte size; all 32 pilot-status words nevertheless have fixed
 * offsets in the retail image. */
typedef struct CampaignGlobals {
    unsigned short wordCount;         /* +0x00 */
    short campaignSlot;               /* +0x02 */
    short series;                     /* +0x04 */
    short mission;                    /* +0x06 */
    short field_08;                   /* +0x08 */
    short field_0a;                   /* +0x0A */
    short field_0c;                   /* +0x0C */
    short field_0e;                   /* +0x0E */
    short damageLevel;                /* +0x10 */
    short arcadeState;                /* +0x12 */
    short field_14;                   /* +0x14 */
    short field_16;                   /* +0x16 */
    short previousSeries;             /* +0x18 */
    short previousMission;            /* +0x1A */
    short objectiveFlags[8];          /* +0x1C */
    short objectiveSighted[8];        /* +0x2C */
    unsigned char field_3c[0x10];     /* +0x3C */
    short shipVelocityState[16];      /* +0x4C */
    short shipKillCounts[8];          /* +0x6C */
    short shipMissionFlags[8];        /* +0x7C */
    short shipPilotIndices[8];        /* +0x8C */
    short missionScore;               /* +0x9C */
    short pilotCount;                 /* +0x9E */
    short pilotStatus[32];            /* +0xA0 */
} CampaignGlobals;
#pragma pack(pop)

typedef char PilotProfile_size_must_be_0x60[
    sizeof(PilotProfile) == 0x60 ? 1 : -1];
typedef char PersonnelFileSlot_size_must_be_0x26[
    sizeof(PersonnelFileSlot) == 0x26 ? 1 : -1];
typedef char CampaignGlobals_pilot_status_must_start_at_0xa0[
    offsetof(CampaignGlobals, pilotStatus) == 0xa0 ? 1 : -1];

/* One open packet section.  OpenPacketSection fills this record and the packet
 * reader advances position while leaving the containing data file open. */
typedef struct PacketSectionHandle {
    short file;
    short finalSection;
    short sectionCount;
    short compression;
    unsigned int dataOffset;
    unsigned int position;
    unsigned int dataSize;
#ifdef SDL_PORT
    /* Owned by this handle until CloseDataFileByHandle. Size queries and
     * reads share the corrected section; the archive on disk is unchanged. */
    unsigned char *patchedData;
#endif
} PacketSectionHandle;
#pragma pack(pop)

typedef char PilotRecord_size_must_be_0x26[
    sizeof(PilotRecord) == 0x26 ? 1 : -1];
#ifndef SDL_PORT
typedef char CampaignState_size_must_be_0x58[
    sizeof(CampaignState) == 0x58 ? 1 : -1];
#endif
typedef char SaveGameDiskCampaignState_size_must_be_0x44[
    sizeof(SaveGameDiskCampaignState) == 0x44 ? 1 : -1];
typedef char ConversationSceneRecord_size_must_be_0x0d[
    sizeof(ConversationSceneRecord) == 0x0d ? 1 : -1];
#ifndef SDL_PORT
typedef char BriefingCharacterLayout_size_must_be_0x12[
    sizeof(BriefingCharacterLayout) == 0x12 ? 1 : -1];
typedef char SceneAnimationObject_size_must_be_0x36[
    sizeof(SceneAnimationObject) == 0x36 ? 1 : -1];
typedef char CutsceneResourceTable_size_must_be_0x18[
    sizeof(CutsceneResourceTable) == 0x18 ? 1 : -1];
typedef char CutsceneObjectResourceList_size_must_be_0x32[
    sizeof(CutsceneObjectResourceList) == 0x32 ? 1 : -1];
typedef char CutsceneTextResource_size_must_be_0x0a[
    sizeof(CutsceneTextResource) == 0x0a ? 1 : -1];
typedef char CutsceneSoundEffect_size_must_be_0x0a[
    sizeof(CutsceneSoundEffect) == 0x0a ? 1 : -1];
typedef char CutsceneMusicNode_size_must_be_0x0d[
    sizeof(CutsceneMusicNode) == 0x0d ? 1 : -1];
typedef char CutscenePlane_size_must_be_0x2b[
    sizeof(CutscenePlane) == 0x2b ? 1 : -1];
typedef char CutsceneSequence_size_must_be_0x1f[
    sizeof(CutsceneSequence) == 0x1f ? 1 : -1];
typedef char CutsceneScene_size_must_be_0x19[
    sizeof(CutsceneScene) == 0x19 ? 1 : -1];
typedef char SceneFlicObject_size_must_be_0x4b[
    sizeof(SceneFlicObject) == 0x4b ? 1 : -1];
typedef char SceneFlicCacheEntry_size_must_be_0x08[
    sizeof(SceneFlicCacheEntry) == 0x08 ? 1 : -1];
typedef char ScrambleAnimationActor_size_must_be_0x18[
    sizeof(ScrambleAnimationActor) == 0x18 ? 1 : -1];
#endif
typedef char ScrambleShipDetail_size_must_be_0x05[
    sizeof(ScrambleShipDetail) == 0x05 ? 1 : -1];
#ifndef SDL_PORT
typedef char PacketSectionHandle_size_must_be_0x14[
    sizeof(PacketSectionHandle) == 0x14 ? 1 : -1];
#endif

/* Polar form used by the original 3D orientation routines. */
typedef struct SphericalVector {
    int radius;
    short yaw;
    short pitch;
} SphericalVector;

/* Runtime asteroid/mine-field descriptor.  WC2 retained the original
 * 16-bit object type, producing the 0x14-byte stride visible in its scans. */
#pragma pack(push, 1)
typedef struct HazardField {
    short type;                        /* +0x00 */
    FixedVector center;                /* +0x02 */
    short innerRadius;                 /* +0x0e */
    short outerRadius;                 /* +0x10 */
    short density;                     /* +0x12 */
} HazardField;
#pragma pack(pop)

typedef char HazardField_size_must_be_0x14[
    sizeof(HazardField) == 0x14 ? 1 : -1];

/* Weighted pair in the retail maneuver-selection tables. */
typedef struct ManeuverChoice {
    signed char threshold;
    signed char primary;
    signed char secondary;
} ManeuverChoice;

/* Coordinates for the independently animated face and mouth layers in a
 * talking-head shape packet. */
typedef struct TalkingHeadOrigin {
    short faceX;
    short faceY;
    short mouthX;
    short mouthY;
} TalkingHeadOrigin;

/* The transferred WC1 renderer kept a separate static-star population. */
typedef struct ConstellationStar {
    short x;
    short y;
    short frame;
} ConstellationStar;

typedef struct LegacyConstellationParticle {
    short x;
    short y;
    short velocity;
    short frame;
} LegacyConstellationParticle;

/* WC2 uses one particle population.  Each record carries an independent
 * velocity on both axes so direction zero can radiate from the viewport. */
typedef struct ConstellationParticle {
    short x;
    short y;
    short deltaX;
    short deltaY;
    short frame;
} ConstellationParticle;

/* One of four optional planet sprites placed around a campaign
 * constellation.  The angles orient a temporary reference frame before the
 * object is positioned at the fixed constellation radius. */
typedef struct ConstellationObjectDefinition {
    short shapePacket;
    short yaw;
    short pitch;
    short roll;
} ConstellationObjectDefinition;

typedef char TalkingHeadOrigin_size_must_be_0x08[
    sizeof(TalkingHeadOrigin) == 0x08 ? 1 : -1];
typedef char ConstellationStar_size_must_be_0x06[
    sizeof(ConstellationStar) == 0x06 ? 1 : -1];
typedef char LegacyConstellationParticle_size_must_be_0x08[
    sizeof(LegacyConstellationParticle) == 0x08 ? 1 : -1];
typedef char ConstellationParticle_size_must_be_0x0a[
    sizeof(ConstellationParticle) == 0x0a ? 1 : -1];
typedef char ConstellationObjectDefinition_size_must_be_0x08[
    sizeof(ConstellationObjectDefinition) == 0x08 ? 1 : -1];

/* Runtime WC2 mission-nav record.  The loader expands each 3-byte disk
 * coordinate to a 32-bit fixed-point value.  The three resource columns and
 * the ten mission-ship indices produce the 0x65-byte stride at 0x00491E98. */
#pragma pack(push, 1)
/* The briefing beacons the nav map draws, 37 bytes each, terminated by a
 * record whose active byte is zero. */
#pragma pack(push, 1)
typedef struct NavMapBeacon {
    signed char field_00;             /* +0x00 */
    FixedVector position;             /* +0x01 */
    signed char field_0d[3];          /* +0x0D */
    char name[20];                    /* +0x10 */
    signed char active;               /* +0x24 */
} NavMapBeacon;
#pragma pack(pop)

typedef char NavMapBeacon_size_must_be_0x25[
    sizeof(NavMapBeacon) == 0x25 ? 1 : -1];

typedef struct MissionNavPoint {
    char name[0x1e];                 /* +0x00 */
    signed char type;                /* +0x1E: 1 is an active nav point */
    FixedVector position;            /* +0x1F */
    short proximityRadius;           /* +0x2B */
    signed char systemIndex;         /* +0x2D */
    signed char field_2e;            /* +0x2E */
    signed char triggers[4][2];      /* +0x2F: type, target nav point */
    signed char waveCommands[8];     /* +0x37: three-byte command records */
    short preloadObjectTypes[3];     /* +0x3F */
    short preloadObjectClasses[3];   /* +0x45 */
    short preloadLogicalFiles[3];    /* +0x4B */
    short missionShips[10];          /* +0x51 */
} MissionNavPoint;
#pragma pack(pop)

/* Direct 0x18-byte header copied from WC2 campaign packet 0. */
#pragma pack(push, 1)
typedef struct MissionHeader {
    short entryNavPoint;              /* +0x00 */
    short wingmanMissionShip;         /* +0x02 */
    short homeMissionShip;            /* +0x04 */
    short playerMissionShip;          /* +0x06 */
    short initialMissionShips[8];     /* +0x08 */
} MissionHeader;
#pragma pack(pop)

/* WC2 copies sixteen packed 0x3c-byte mission records directly from packet 3
 * into the table at 0x00492290. */
#pragma pack(push, 1)
/* A single palette entry as three 16-bit components.  WC2 copies one around
 * by structure assignment, not by memcpy. */
typedef struct PaletteRgb {
    unsigned short red;
    unsigned short green;
    unsigned short blue;
} PaletteRgb;

typedef struct MissionShipRecord {
    char name[19];                    /* +0x00 */
    signed char field_13;             /* +0x13 */
    signed char type;                 /* +0x14: loaded ship-resource type */
    short objectType;                 /* +0x15: world-object/hazard type */
    short side;                       /* +0x17 */
    signed char field_19;             /* +0x19 */
    signed char field_1a;             /* +0x1A */
    short missionType;                /* +0x1B */
    signed char navPoint;             /* +0x1D */
    FixedVector position;             /* +0x1E */
    short pitch;                      /* +0x2A */
    short yaw;                        /* +0x2C */
    short roll;                       /* +0x2E */
    signed char formationSpot;        /* +0x30 */
    short speed;                      /* +0x31 */
    short rating;                     /* +0x33 */
    short pilot;                      /* +0x35 */
    signed char state;                /* +0x37 */
    signed char leaderMissionIndex;   /* +0x38 */
    signed char formationIndex;       /* +0x39 */
    signed char missionParameter;     /* +0x3A: mission target/nav index */
    signed char portrait;             /* +0x3B */
} MissionShipRecord;

/* WC1 expanded the first short to an int after loading; WC2 retains the
 * packet's packed 64-byte representation in memory. */
typedef struct MissionObjectiveSource {
    short type;                       /* +0x00 */
    short index;                      /* +0x02 */
    char description[60];             /* +0x04 */
} MissionObjectiveSource;

/* Five packed WC2 ship-resource cache entries at 0x00493398. */
typedef struct ObjectResourceSlot {
    short resourceType;               /* +0x00 */
    short objectType;                 /* +0x02 */
    short objectClass;                /* +0x04 */
    unsigned char *shapeSet;          /* +0x06: archive section 0 */
    unsigned char *animation;         /* +0x0A: archive section 2 */
    unsigned char *shape;             /* +0x0E: archive section 1 */
    unsigned char *field_12;          /* +0x12 */
} ObjectResourceSlot;
#ifndef SDL_PORT
typedef char ObjectResourceSlot_size_must_be_0x16[
    sizeof(ObjectResourceSlot) == 0x16 ? 1 : -1];
#endif
#pragma pack(pop)

/* WC2 runtime mission-objective records use the 0x1E-byte stride visible in
 * every objective scan.  The coordinate pair leads each record at 0x4932A8. */
#pragma pack(push, 1)
typedef struct MissionObjective {
    short mapX;                       /* +0x00 */
    short mapY;                       /* +0x02 */
    unsigned char field_4;            /* +0x04 */
    short type;                       /* +0x05 */
    signed char index;                /* +0x07 */
    unsigned char field_8;            /* +0x08 */
    signed char flags;                /* +0x09 */
    const char *displayName;          /* +0x0A */
    char *name;                       /* +0x0E: mission description */
    FixedVector position;             /* +0x12 */
} MissionObjective;

/* One objective in SAVEGAME.WLD.  The runtime integer and two pointer-sized
 * fields are retained as signed words by the inherited DOS file format. */
typedef struct SaveGameDiskObjective {
    short mapX;                       /* +0x00 */
    short mapY;                       /* +0x02 */
    unsigned char field_4;            /* +0x04 */
    short type;                       /* +0x05 */
    signed char index;                /* +0x07 */
    unsigned char flags;              /* +0x08 */
    short displayName;                /* +0x09 */
    short name;                       /* +0x0B */
    FixedVector position;             /* +0x0D */
} SaveGameDiskObjective;

typedef struct SaveGameRecord {
    char description[17];             /* +0x000 */
    unsigned char occupied;           /* +0x011 */
    PilotRecord pilots[9];            /* +0x012 */
    CampaignState campaign;           /* +0x168 */
    MissionObjective objectives[16];  /* +0x1C0 */
} SaveGameRecord;

typedef struct SaveGameDiskRecord {
    char description[17];                    /* +0x000 */
    signed char occupied;                    /* +0x011 */
    PilotRecord pilots[9];                   /* +0x012 */
    SaveGameDiskCampaignState campaign;      /* +0x168 */
    SaveGameDiskObjective objectives[16];    /* +0x1AC */
} SaveGameDiskRecord;

typedef struct BarracksBunkState {
    short occupied;                   /* +0x00 */
    short animationFrame;             /* +0x02 */
    short animationPeriod;            /* +0x04 */
    int animationTick;                /* +0x06 */
} BarracksBunkState;

typedef struct BarracksAnimationState {
    BarracksBunkState bunks[8];       /* +0x00 */
    short fallingDelay;               /* +0x50 */
    int fallingY;                     /* +0x52 */
    int fallingVelocity;              /* +0x56 */
    short impactFrame;                /* +0x5A */
    short blinkDelay;                 /* +0x5C */
    short eyesOpen;                   /* +0x5E */
    short animationTick;              /* +0x60 */
    const char *menuLabel;            /* +0x62 */
    short field_66;                   /* +0x66 */
} BarracksAnimationState;
#pragma pack(pop)

typedef char MissionNavPoint_size_must_be_0x65[
    sizeof(MissionNavPoint) == 0x65 ? 1 : -1];

/* Packet 1 from an ace-specific intel file.  The first eight bytes are not
 * consumed here; the final words override flight music and enemy comms. */
#pragma pack(push, 1)
typedef struct ShipIntelligenceMetadata {
    short routDecisionMode;         /* +0x00 */
    short formationDisobeyMode;     /* +0x02 */
    short targetingMode;            /* +0x04 */
    short engagementMode;           /* +0x06 */
    short musicTrack;
    short enemyCommCommandBase;
} ShipIntelligenceMetadata;
#pragma pack(pop)

#ifndef SDL_PORT
typedef char ShipIntelligenceMetadata_size_must_be_0x0c[
    sizeof(ShipIntelligenceMetadata) == 0x0c ? 1 : -1];
#endif

#ifndef SDL_PORT
typedef char MissionShipRecord_size_must_be_0x3c[
    sizeof(MissionShipRecord) == 0x3c ? 1 : -1];
#endif
typedef char MissionHeader_size_must_be_0x18[
    sizeof(MissionHeader) == 0x18 ? 1 : -1];
typedef char MissionObjectiveSource_size_must_be_0x40[
    sizeof(MissionObjectiveSource) == 0x40 ? 1 : -1];
#ifndef SDL_PORT
typedef char MissionObjective_size_must_be_0x1e[
    sizeof(MissionObjective) == 0x1e ? 1 : -1];
#endif
/* Mission packet records as stored on disk. */
#pragma pack(push, 1)

typedef struct MissionHeaderDisk {
    short entryNavPoint;
    short homeMissionShip;
    short playerMissionShip;
    short initialMissionShips[8];
    short field_16;
} MissionHeaderDisk;

typedef struct MissionNavPointDisk {
    char name[30];
    signed char type;
    FixedVector position;
    unsigned short proximityRadius;
    signed char triggers[4][2];
    short preloadObjectTypes[2];
    short missionShips[10];
} MissionNavPointDisk;

typedef struct MissionObjectiveDisk {
    short type;
    short index;
    char description[60];
} MissionObjectiveDisk;

typedef struct MissionShipDisk {
    short type;
    short side;
    signed char leader;
    signed char field_5;
    short missionType;
    signed char navPoint;
    FixedVector position;
    short pitch;
    short yaw;
    short roll;
    signed char formationSpot;
    short speed;
    short rating;
    short pilot;
    short field_2c;
    short field_2e;
    signed char state;
    signed char leaderMissionIndex;
    signed char formationIndex;
    signed char targetMissionIndex;
} MissionShipDisk;

#pragma pack(pop)

typedef char MissionHeaderDisk_size_must_be_0x18[
    sizeof(MissionHeaderDisk) == 0x18 ? 1 : -1];

typedef char MissionNavPointDisk_size_must_be_0x4d[
    sizeof(MissionNavPointDisk) == 0x4d ? 1 : -1];

typedef char MissionObjectiveDisk_size_must_be_0x40[
    sizeof(MissionObjectiveDisk) == 0x40 ? 1 : -1];

typedef char MissionShipDisk_size_must_be_0x2a[
    sizeof(MissionShipDisk) == 0x2a ? 1 : -1];

typedef char SaveGameDiskObjective_size_must_be_0x19[
    sizeof(SaveGameDiskObjective) == 0x19 ? 1 : -1];
#ifndef SDL_PORT
typedef char SaveGameRecord_size_must_be_0x3a0[
    sizeof(SaveGameRecord) == 0x3a0 ? 1 : -1];
#endif
typedef char SaveGameDiskRecord_size_must_be_0x33c[
    sizeof(SaveGameDiskRecord) == 0x33c ? 1 : -1];
typedef char BarracksBunkState_size_must_be_0x0a[
    sizeof(BarracksBunkState) == 0x0a ? 1 : -1];
#ifndef SDL_PORT
typedef char BarracksAnimationState_size_must_be_0x68[
    sizeof(BarracksAnimationState) == 0x68 ? 1 : -1];
#endif

#define SPACE_OBJECT_COUNT 70
#define SPACE_LAST_MOVING_OBJECT 66
#define EYE_OBJECT 67
#define SCRATCH_VIEW_OBJECT 69
#define DIRECTION_VIEW_COUNT 62
#ifdef SDL_PORT
/* DOS SO2.EXE's direction tables carry a fourth section, for Ayer's Rock in
 * SO2 (see get_right_shape). The Kilrathi Saga's SO2.exe kept only three. */
#define DIRECTION_SHAPE_TABLE_COUNT 4
#else
#define DIRECTION_SHAPE_TABLE_COUNT 3
#endif
#ifdef SDL_PORT
/* SO1.exe and SO2.exe add COLONEL, the rank both expansions give the player. */
#define PILOT_RANK_COUNT 6
#else
#define PILOT_RANK_COUNT 5
#endif
/* WC2's object-type table drops the twelve extra ship records WC1 carried --
 * WC1 numbers 22 ships and bases, WC2 ten -- so the table is 46 records at the
 * 243-byte stride the code uses, and every type from the shared block on is
 * WC1's number minus twelve.  The retail tables confirm it: the ship-hit
 * debris list at 0x492E10 holds 29, 30, 34 where WC1 names 41, 42, 46, the
 * explosion-debris rows at 0x492DD8 shift by the same twelve, set_objects_data
 * (0x410999) tests 0x1C for WC1's rock chunk 40, and manage_hazard (0x41836E)
 * tests 0x15 for WC1's space mine 33. */
/* perform_maneuver (0x4426A0) admits maneuvers 0 through 0x31. */
#define MANEUVER_HANDLER_COUNT 50

#ifdef SDL_PORT
/* SO2 adds the Mace missile and its nuclear explosion after WC2's table.
 * Their serialized object types are 64/65, not these table indices. */
#define OBJECT_DATA_COUNT 51
#define OBJECT_DATA_MACE 49
#define OBJECT_DATA_NUCLEAR_EXPLOSION 50
#define OBJECT_TYPE_MACE 64
#define OBJECT_TYPE_NUCLEAR_EXPLOSION 65
#else
#define OBJECT_DATA_COUNT 49
#endif
#define OBJECT_DATA_INDEX(sourceType) ((sourceType) - 12)
/* The records the reconstructed table names or its classes and frame lists
 * identify.  The gun and missile block is where WC2 diverges most: it carries
 * four named guns and four more projectile slots where WC1 had three guns and
 * a turret bolt, so only the mine and everything above it line up with
 * OBJECT_DATA_INDEX(). */
#define OBJECT_DATA_LASER_CANNON    7
#define OBJECT_DATA_NEUTRON_GUN     8
#define OBJECT_DATA_MASS_DRIVER     9
#define OBJECT_DATA_PARTICLE_CANNON 10
/* Nameless projectile carrying the laser cannon's stats: the bolt a
 * turret fires.  It never appears in the pilot's gun cycle. */
#define OBJECT_DATA_TURRET_GUN      11
#define OBJECT_DATA_DART_DF        15
#define OBJECT_DATA_JAVELIN_HS     16
#define OBJECT_DATA_PILUM_FF       17
#define OBJECT_DATA_SPICULUM_IR    18
#define OBJECT_DATA_TORPEDO        19
#define OBJECT_DATA_CHAFF_POD      20
#define OBJECT_DATA_PORCUPINE_MINE 21
#define OBJECT_DATA_ASTEROID1      22
#define OBJECT_DATA_ASTEROID2      23
#define OBJECT_DATA_ASTEROID3      24
#define OBJECT_DATA_ASTEROID4      25
#define OBJECT_DATA_ASTEROID5      26
#define OBJECT_DATA_ASTEROID6      27
#define OBJECT_DATA_ROCK_CHUNK     28
#define OBJECT_DATA_GIRDER_CHUNK   29
#define OBJECT_DATA_SHIP_TUBING    30
#define OBJECT_DATA_METAL_SHEET    31
#define OBJECT_DATA_SHIP_WING      32
#define OBJECT_DATA_BURNING_DEBRIS 33
#define OBJECT_DATA_O_RING         34
#define OBJECT_DATA_PIPE           35
#define OBJECT_DATA_EXPLOSION_SMALL  36
#define OBJECT_DATA_EXPLOSION_MEDIUM 37
#define OBJECT_DATA_EXPLOSION_LARGE  38
#define OBJECT_DATA_THRUSTERS        43
#define OBJECT_DATA_EJECTED_PILOT    44
#define OBJECT_DATA_DEBRIS_GLASS     45
#define OBJECT_DATA_DATA_CAPSULE     46
#define OBJECT_DATA_SPACE_DUST       46
#define OBJECT_DATA_DEBRIS_DUST      47
#define MISSION_SHIP_COUNT 16
/* update_nav_points (0x42B1AE) walks ten records with the 0x65 stride. */
#define MISSION_NAV_POINT_COUNT 10
#define MISSION_OBJECTIVE_COUNT 8
/* Ship objective code 5 has no WC1 counterpart; are_alive (0x429BA8) is the
 * only site that names it, so it stays a plain constant rather than a new
 * enum ShipObjective member. */
#define SHIP_OBJECTIVE_NOT_ALIVE 5

/* The player's ship's components, in g_apszComponentNames' order. */
#define COMPONENT_ION_DRIVE           0
#define COMPONENT_POWER_PLANT         1
#define COMPONENT_SHIELD_GENERATOR    2
#define COMPONENT_COMPUTER            3
#define COMPONENT_INTERCOM            4
#define COMPONENT_TARGET_TRACKING     5
#define COMPONENT_ACCEL_ABSORBERS     6
#define COMPONENT_EJECTOR             7
#define COMPONENT_REPAIR_SYSTEMS      8
#define COMPONENT_COUNT               9
/* A component's damage level once it no longer works. */
#define COMPONENT_DESTROYED           4

/* The radio messages: slots of each speaker's lines in COMMUNIC.Tnn, and of
 * their speech in COMMUNIC.Snn, as send_message and real_vid_transmit number
 * them. Mission data queues some by number too. */
#define RADIO_AFFIRMATIVE             0
#define RADIO_NEGATIVE                1
#define RADIO_ENEMY_SIGHTED           2
#define RADIO_ATTACK                  3 /* asks leave to attack */
#define RADIO_HELP                    4
#define RADIO_KILL                    5 /* a fighter destroyed */
#define RADIO_CAPITAL_SHIP_KILL       6
#define RADIO_PRAISE                  7
#define RADIO_DYING                   8
#define RADIO_EJECTING                9
#define RADIO_RETREAT                 10
#define RADIO_DEPART                  11 /* leaving the fight for base */
#define RADIO_WATCH_FIRE              12
#define RADIO_CEASE_FIRE              13 /* the player keeps firing on a friend */
#define RADIO_TRAITOR                 14 /* and keeps on */
#define RADIO_TRANSMITTING_DATA       15
#define RADIO_LANDING_CLEARED         16
#define RADIO_LANDING_REFUSED         17
#define RADIO_DOCKING_CLEARED         18
#define RADIO_DOCKING_REFUSED         19
#define RADIO_REFUEL_CLEARED          20
#define RADIO_REFUEL_REFUSED          21
#define RADIO_WELCOME                 22 /* a friendly capital ship arrives */
#define RADIO_ACE_CHALLENGE           23
#define RADIO_ACE_REMATCH             24 /* "So we meet again" */
#define RADIO_TAUNT_REPLY             25 /* the first of three answers to taunts */
#define RADIO_ENEMY_KILL              28
#define RADIO_ENEMY_HIT               29 /* an enemy pilot badly hit */
#define RADIO_ENEMY_DYING             30

/* Sound effects, as PlaySfxWaveFileByNumber numbers them, named after where
 * they play, with wc1-re's names where WC1 plays the same number. The rest,
 * the guns among them, play at moments that do not say what they are. */
#define SOUND_MISSILE_LAUNCH          1
#define SOUND_SHIP_FLYBY              2 /* a ship passes close */
#define SOUND_DRIVE_MALFUNCTION       3
#define SOUND_EXPLOSION               4
#define SOUND_SPARKS                  7
#define SOUND_ARMOR_HIT               9 /* a shot gets through the shields */
#define SOUND_SHIELD_HIT              10
#define SOUND_AFTERBURNER             12
#define SOUND_DEBRIS                  13 /* tumbling wing and hull debris */
#define SOUND_MISSILE_LOCKING         21
#define SOUND_MISSILE_LOCKED          22
#define SOUND_STATIC                  23
#define SOUND_VDU_MALFUNCTION         24 /* a hit computer upsets both VDUs */
#define SOUND_SELECT                  25
#define SOUND_COLLISION               28
#define SOUND_MALFUNCTION             31 /* malf_sound */
#define SOUND_DAMAGE_ALARM            32
#define SOUND_FIREWORKS               37
#define SOUND_TARGET_CAMERA           38
#define SOUND_CLOAK                   44
#define SOUND_CAPITAL_SHIP_EXPLOSION  49
#define SOUND_JUMP                    52

/* The cockpit's two VDUs, and the modes get_mode and set_mode give them,
 * named after the routine update_VDUs shows each with. */
#define VDU_LEFT                      0
#define VDU_RIGHT                     1
#define VDU_MODE_DEAD                 0 /* update_dead_disp; vdu_malf sets it */
#define VDU_MODE_WEAPONS              1 /* show_weapon_disp, left */
#define VDU_MODE_DAMAGE               2 /* show_damage_disp, left */
#define VDU_MODE_TARGET               3 /* show_target_disp, right */
#define VDU_MODE_COMMUNICATIONS       4 /* show_communications_disp, right */
#define VDU_MODE_NAVIGATION           5 /* show_navigation_disp, right */
#define VDU_MODE_TRANSMISSION         6 /* vid_transmit, right */
#define VDU_MODE_WINGMAN_TARGET       9 /* show_target_disp, right */

/* g_nArcadeState, which RunSpaceFlight returns: how the flight ended. */
#define ARCADE_STATE_FLYING           0
#define ARCADE_STATE_LANDED           1
#define ARCADE_STATE_EJECTED          2
/* The carrier lost and no enemy left (check_stranded). */
#define ARCADE_STATE_STRANDED         3
#define ARCADE_STATE_DEAD             4
#define ARCADE_STATE_QUIT             5

/* Music tracks, as spacetrack, PreloadMusicTrack and ReleaseMusicTrack take
 * them, named from where the game plays each; a mission can name its own.
 * gametrack, in combat: */
#define MUSIC_COMBAT                  0
#define MUSIC_ENEMY_ON_TAIL           1 /* detect_enemy_tail */
#define MUSIC_ON_TARGET_TAIL          2 /* is_ship_tailing_player_target */
#define MUSIC_MISSILE_ON_TAIL         3
#define MUSIC_HEAVY_DAMAGE            4
#define MUSIC_LIGHT_DAMAGE            5
/* new_space_music_changes, as a ship is destroyed. The player's kills play
 * MUSIC_ACE_KILLED for a named pilot and for a quarter of the others. */
#define MUSIC_ENEMY_KILLED            6
#define MUSIC_FRIENDLY_LOST           7
#define MUSIC_WINGMAN_LOST            8
#define MUSIC_ACE_KILLED              9
#define MUSIC_KILRATHI_ROUTED         10
#define MUSIC_PROTECTED_SHIP_LOST     11 /* the ship the mission protects */
/* changetrack, out of combat: by the mission, and on the way home. */
#define MUSIC_HOMEWARD                12 /* the objectives not met */
#define MUSIC_HOMEWARD_PATROL_TRIUMPH 13
#define MUSIC_HOMEWARD_TRIUMPH        14
#define MUSIC_PATROL                  15 /* and any other mission */
#define MUSIC_DEFEND                  16 /* and a rendezvous */
#define MUSIC_STRIKE                  17
#define MUSIC_ESCORT                  18
#define MUSIC_DEATH                   32 /* death_sequence */
#define MUSIC_JUMP                    47
#define MUSIC_CHALKBOARD              53 /* RunCampaignChalkboardMenu */
#define MUSIC_TITLE                   54 /* RunTitleScreen */

/* --------------------------------------------------------------------------
 * Pilot record field order, from the DOS build's live memory layout
 * (WingCommanderArduinoBridge).  The DOS offsets themselves do not apply to
 * this build, but both builds compile the same struct, so the ORDER holds:
 *
 *     +0x00  first name          +0x1E  rank
 *     +0x0E  callsign            +0x20  sorties flown
 *                                +0x22  total kills
 *
 * In-mission kills are a separate global, not part of this record.  The
 * defaults are in the executable at 0x00469EC0: first name "Blair", callsign
 * "Maverick", and "CHEATER" -- the callsign the game substitutes once the
 * cheat flag is set (see ReadCheaterFlagFromRegistry, 0x00442600).
 * -------------------------------------------------------------------------- */

#endif /* GAME_DATA_H */
