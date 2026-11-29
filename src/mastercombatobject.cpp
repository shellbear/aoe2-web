// mastercombatobject.cpp: the template of the objects that fight (RGE_Master_Combat_Object,
// masterobject.h). Partly reconstructed: its reading from the data file (the
// constructor and load) and the destructor; its other slots are declared in
// the header and not reconstructed yet.
//
// Original path: not known; mastercombatobject.cpp is provisional, after the class.

#include "masterobject.h"
#include "game/world/worldplayerbase.h"

#include <stdlib.h>

#include "engine/render/sprite.h"
#include "comb_obj.h"
#include "game/baseworld.h"

// A call that must succeed: its failure is the function's.
#define RESULT_CHECK(expression)          \
    {                                     \
        Result checked = (expression);    \
        if (checked.failure)              \
            return checked;               \
        checked.inspected = true;         \
    }


// A copy byte by byte as an indexed loop (inline: the executable expands it,
// the source addressed by its distance from the target; lever ch).
static inline void copyBytesIndexed(void *to, const void *from, unsigned int size)
{
    char *target = static_cast<char *>(to);
    const char *source = static_cast<const char *>(from);
    for (unsigned int i = 0; i < size; i++)
        target[i] = source[i];
}

// 0x88ff80
RGE_Master_Combat_Object::RGE_Master_Combat_Object(FILE *infile, MasterSprites *sprites, MasterSounds *sounds,
                                                   short id, int load)
    : RGE_Master_Action_Object(infile, sprites, sounds, id, 0)
{
    if (load)
        loadText(infile, sprites, sounds, id);
}

// 0x890000
// The base's members are not copied by the base: this class's own copy
// copies them all when asked to.
RGE_Master_Combat_Object::RGE_Master_Combat_Object(RGE_Master_Combat_Object *other, int copyMembers) : RGE_Master_Action_Object(other, 0)
{
    if (copyMembers)
        copyFrom(other);
}

// 0x890070
// The base's part first, read only by this class's own reading, which reads
// the base's too: a derived class passes 0 for `load` and reads it all.
RGE_Master_Combat_Object::RGE_Master_Combat_Object(Result *result, Stream *stream, MasterSprites *sprites,
                                                   MasterSounds *sounds, int load)
    : RGE_Master_Action_Object(result, stream, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = this->load(stream, sprites, sounds);
}

// 0x8901c0
// Its base's part first, read only by this class's own reading of a
// player's copy (which reads the base's too).
RGE_Master_Combat_Object::RGE_Master_Combat_Object(Result *result, Stream *stream, RGE_Master_Static_Object **worldMasters,
                 MasterSprites *sprites, MasterSounds *sounds, int load)
    : RGE_Master_Action_Object(result, stream, worldMasters, sprites, sounds, 0)
{
    *result = Result(*result);
    if (!result->failure && load)
        *result = small_load(stream, worldMasters, sprites, sounds);
}

// 0x890310, 0x8903a0 (deleting)
RGE_Master_Combat_Object::~RGE_Master_Combat_Object()
{
    if (m_attacks != NULL) {
        free(m_attacks);
        m_attacks = NULL;
    }
    if (m_armors != NULL) {
        free(m_armors);
        m_armors = NULL;
    }
}

// 0x8903d0
int RGE_Master_Combat_Object::attackDamage(RGE_Master_Combat_Object *attacker)
{
    float damage = 0.0f;
    RGE_Armor_Attack *attacks = attacker->m_attacks;
    if (attacks != NULL) {
        for (int i = 0; i < attacker->m_attackCount; i++) {
            int armor = m_baseArmor;
            if (m_armors != NULL) {
                for (int j = 0; j < m_armorCount; j++) {
                    if (m_armors[j].type == attacks[i].type)
                        armor = m_armors[j].amount;
                }
            }
            float amount = (float)attacks[i].amount - (float)armor;
            if (amount > 0.0)
                damage += amount;
        }
    }
    if (damage < 1.0)
        damage = 1.0f;
    return (int)damage;
}

// 0x8904b0
// The action object's upgrade, then the combat object's members: the
// attacks and the armors into arrays of their own (the old ones freed, the
// pointer not cleared before the new is stored).
void RGE_Master_Combat_Object::upgradeTo(RGE_Master_Static_Object *newMaster)
{
    RGE_Master_Action_Object::upgradeTo(newMaster);
    RGE_Master_Combat_Object *other = (RGE_Master_Combat_Object *)newMaster;
    m_attackSprite = other->m_attackSprite;
    m_baseArmor = other->m_baseArmor;
    m_attackCount = other->m_attackCount;
    if (m_attacks != NULL)
        free(m_attacks);
    if (m_attackCount > 0) {
        m_attacks = (RGE_Armor_Attack *)calloc(m_attackCount, 4);
        copyBytesIndexed(m_attacks, other->m_attacks, m_attackCount << 2);
    }
    else
        m_attacks = NULL;
    m_armorCount = other->m_armorCount;
    if (m_armors != NULL)
        free(m_armors);
    if (m_armorCount > 0) {
        m_armors = (RGE_Armor_Attack *)calloc(m_armorCount, 4);
        copyBytesIndexed(m_armors, other->m_armors, m_armorCount << 2);
    }
    else
        m_armors = NULL;
    m_defenseTerrainBonus = other->m_defenseTerrainBonus;
    m_maxRange = other->m_maxRange;
    m_blastWidth = other->m_blastWidth;
    m_reloadTime = other->m_reloadTime;
    m_projectileId = other->m_projectileId;
    m_accuracyPercent = other->m_accuracyPercent;
    m_breakOffCombat = other->m_breakOffCombat;
    m_frameDelay = other->m_frameDelay;
    m_graphicDisplacement[0] = other->m_graphicDisplacement[0];
    m_graphicDisplacement[1] = other->m_graphicDisplacement[1];
    m_graphicDisplacement[2] = other->m_graphicDisplacement[2];
    m_blastAttackLevel = other->m_blastAttackLevel;
    m_minRange = other->m_minRange;
    m_displayedArmor = other->m_displayedArmor;
    m_displayedAttack = other->m_displayedAttack;
    m_displayedRange = other->m_displayedRange;
    m_displayedReloadTime = other->m_displayedReloadTime;
    m_accuracyDispersion = other->m_accuracyDispersion;
}

// 0x8906b0
RGE_Master_Static_Object *RGE_Master_Combat_Object::copy()
{
    return new RGE_Master_Combat_Object(this, 1);
}

// 0x890740
RGE_Static_Object *RGE_Master_Combat_Object::make_new_obj(WorldPlayerBase *owner, float x, float y, float z)
{
    if (m_recyclable != 0) {
        RGE_Static_Object *object = owner->m_world->getRecycledObject(m_masterType);
        if (object != NULL) {
            object->recycle(this, owner, x, y, z);
            return object;
        }
    }
    return new RGE_Combat_Object(this, owner, x, y, z, 1);
}

// 0x890850
// Attributes 8 and 9: an armor's or an attack's amount, the amount's low
// byte, at the index of its high byte (the class); 10 the reload time, 11
// the accuracy, 12 the range, 15 the base armor, 16 the projectile (a
// byte), 18 the terrain's defense bonus, 20 the minimum range, 22 the blast
// width; the others the action object's.
void RGE_Master_Combat_Object::setAttribute(float amount, unsigned char attribute)
{
    RGE_Armor_Attack *list;
    short count;
    switch (attribute) {
    case 8:
    {
        unsigned short value = (unsigned short)(int)amount;
        list = m_armors;
        if (list == NULL)
            return;
        count = m_armorCount;
        int index = value >> 8;
        if (index < count)
            list[index].amount = (unsigned char)value;
        return;
    }
    case 9:
    {
        unsigned short value = (unsigned short)(int)amount;
        list = m_attacks;
        if (list == NULL)
            return;
        count = m_attackCount;
        int index = value >> 8;
        if (index < count)
            list[index].amount = (unsigned char)value;
        return;
    }
    case 10:
        m_reloadTime = amount;
        return;
    case 11:
        m_accuracyPercent = (short)amount;
        return;
    case 12:
        m_maxRange = amount;
        return;
    case 15:
        m_baseArmor = (short)amount;
        return;
    case 16:
        m_projectileId = (unsigned char)amount;
        return;
    case 18:
        m_defenseTerrainBonus = (short)amount;
        return;
    case 20:
        m_minRange = amount;
        return;
    case 22:
        m_blastWidth = amount;
        return;
    default:
        RGE_Master_Action_Object::setAttribute(amount, attribute);
        return;
    }
}

// 0x8909b0
// Attributes 8 and 9 raise the amount of the armor or attack of the class
// in the amount's high byte (looked for) by its low byte; 18 sets the
// terrain's defense bonus rather than raise it, as the executable does; 6
// the rotation speed, as the moving object's. The executable loads the
// range before the amount in case 12 (one addition's operands the other
// way round): layout only.
void RGE_Master_Combat_Object::addAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 8:
    {
        unsigned short value = (unsigned short)(int)amount;
        unsigned short type = value >> 8;
        RGE_Armor_Attack *list = m_armors;
        if (list == NULL)
            return;
        for (unsigned short i = 0; i < m_armorCount; i++) {
            if (list[i].type == type) {
                list[i].amount += (unsigned char)value;
                return;
            }
        }
        return;
    }
    case 9:
    {
        unsigned short value = (unsigned short)(int)amount;
        unsigned short type = value >> 8;
        RGE_Armor_Attack *list = m_attacks;
        if (list == NULL)
            return;
        for (unsigned short i = 0; i < m_attackCount; i++) {
            if (list[i].type == type) {
                list[i].amount += (unsigned char)value;
                return;
            }
        }
        return;
    }
    case 6:
        m_rotationSpeed += amount;
        return;
    case 10:
        m_reloadTime += amount;
        return;
    case 11:
        m_accuracyPercent += (short)amount;
        return;
    case 12:
        m_maxRange += amount;
        return;
    case 15:
        m_baseArmor += (short)amount;
        return;
    case 16:
        m_projectileId += (short)amount;
        return;
    case 18:
        m_defenseTerrainBonus = (short)amount;
        return;
    case 20:
        m_minRange += amount;
        return;
    case 22:
        m_blastWidth += amount;
        return;
    default:
        RGE_Master_Action_Object::addAttribute(amount, attribute);
        return;
    }
}

// 0x890bb0
// Attributes 8 and 9 multiply the armor's or attack's amount by the low
// byte as a percent; the whole numbered ones rounded to the nearest.
void RGE_Master_Combat_Object::multiplyAttribute(float amount, unsigned char attribute)
{
    switch (attribute) {
    case 8:
    {
        unsigned short value = (unsigned short)(int)amount;
        unsigned short type = value >> 8;
        RGE_Armor_Attack *list = m_armors;
        if (list == NULL)
            return;
        for (unsigned short i = 0; i < m_armorCount; i++) {
            if (list[i].type == type) {
                list[i].amount = (short)((float)list[i].amount * ((float)(unsigned char)value / 100.0f) + 0.5f);
                return;
            }
        }
        return;
    }
    case 9:
    {
        unsigned short value = (unsigned short)(int)amount;
        unsigned short type = value >> 8;
        RGE_Armor_Attack *list = m_attacks;
        if (list == NULL)
            return;
        for (unsigned short i = 0; i < m_attackCount; i++) {
            if (list[i].type == type) {
                list[i].amount = (short)((float)list[i].amount * ((float)(unsigned char)value / 100.0f) + 0.5f);
                return;
            }
        }
        return;
    }
    case 6:
        m_rotationSpeed *= amount;
        return;
    case 10:
        m_reloadTime *= amount;
        return;
    case 11:
        m_accuracyPercent = (short)((float)m_accuracyPercent * amount + 0.5f);
        return;
    case 12:
        m_maxRange *= amount;
        return;
    case 15:
        m_baseArmor = (short)((float)m_baseArmor * amount + 0.5f);
        return;
    case 16:
        m_projectileId = (short)((float)m_projectileId * amount + 0.5f);
        return;
    case 18:
        m_defenseTerrainBonus = (short)((float)m_defenseTerrainBonus * amount + 0.5f);
        return;
    case 20:
        m_minRange *= amount;
        return;
    case 22:
        m_blastWidth *= amount;
        return;
    default:
        RGE_Master_Action_Object::multiplyAttribute(amount, attribute);
        return;
    }
}

// 0x890e50
// The acting object's whole master, then the base armour, the attacks and
// the armours (each list after its count, when there is one), the
// defense terrain bonus, the ranges, the blast, the reload time, the
// projectile, the accuracy, the frame delay, the graphic displacement,
// the blast level, the minimum range, the dispersion, the attack sprite
// by its number (-1 for none) and the numbers the interface shows.
Result RGE_Master_Combat_Object::save(Stream *stream)
{
    RESULT_CHECK(RGE_Master_Action_Object::save(stream));
    int attackSprite = m_attackSprite == NULL ? -1 : (unsigned short)m_attackSprite->m_id;
    RESULT_CHECK(stream->Write(&m_baseArmor, 2));
    RESULT_CHECK(stream->Write(&m_attackCount, 2));
    if (m_attacks != NULL)
        RESULT_CHECK(stream->Write(m_attacks, m_attackCount * 4));
    RESULT_CHECK(stream->Write(&m_armorCount, 2));
    if (m_armors != NULL)
        RESULT_CHECK(stream->Write(m_armors, m_armorCount * 4));
    RESULT_CHECK(stream->Write(&m_defenseTerrainBonus, 2));
    RESULT_CHECK(stream->Write(&m_maxRange, 4));
    RESULT_CHECK(stream->Write(&m_blastWidth, 4));
    RESULT_CHECK(stream->Write(&m_reloadTime, 4));
    RESULT_CHECK(stream->Write(&m_projectileId, 2));
    RESULT_CHECK(stream->Write(&m_accuracyPercent, 2));
    RESULT_CHECK(stream->Write(&m_breakOffCombat, 1));
    RESULT_CHECK(stream->Write(&m_frameDelay, 2));
    RESULT_CHECK(stream->Write(&m_graphicDisplacement[0], 4));
    RESULT_CHECK(stream->Write(&m_graphicDisplacement[1], 4));
    RESULT_CHECK(stream->Write(&m_graphicDisplacement[2], 4));
    RESULT_CHECK(stream->Write(&m_blastAttackLevel, 1));
    RESULT_CHECK(stream->Write(&m_minRange, 4));
    RESULT_CHECK(stream->Write(&m_accuracyDispersion, 4));
    RESULT_CHECK(stream->Write(&attackSprite, 2));
    RESULT_CHECK(stream->Write(&m_displayedArmor, 2));
    RESULT_CHECK(stream->Write(&m_displayedAttack, 2));
    RESULT_CHECK(stream->Write(&m_displayedRange, 4));
    RESULT_CHECK(stream->Write(&m_displayedReloadTime, 4));
    return Result("", 0);
}

// 0x891640
// The action object's part, then the base armor, the attacks and the
// armors (a count and the classes' amounts), the range, blast, reload,
// projectile, accuracy, the attack sprite (by number), and what the
// interface shows: read from version 7.01; before it, the best armor of the
// class 4 (else the best of all, or the base armor), the best attack of the
// classes 3 and 4 (else the best of all), the range and the reload time.
// The version tests in the executable's sense
// (lever bk: a NaN version takes the default), the counts' arrays read on
// the `> 0` branch first and the maximum tests with the entry first (lever
// ll). The rest: a short read sign-extended at another place and one frame
// slot (layout only).
Result RGE_Master_Combat_Object::load(Stream *stream, MasterSprites *sprites, MasterSounds *sounds)
{
    unsigned char baseArmor;
    short attackSprite;

    RESULT_CHECK(RGE_Master_Action_Object::load(stream, sprites, sounds));
    m_masterType = 50;
    if (g_readVersion >= 11.52f) {
        RESULT_CHECK(stream->Read(&m_baseArmor, 2));
    } else {
        RESULT_CHECK(stream->Read(&baseArmor, 1));
        m_baseArmor = baseArmor;
    }
    RESULT_CHECK(stream->Read(&m_attackCount, 2));
    if (m_attackCount > 0) {
        m_attacks = (RGE_Armor_Attack *)calloc(m_attackCount, 4);
        RESULT_CHECK(stream->Read(m_attacks, m_attackCount << 2));
    } else {
        m_attacks = NULL;
    }
    RESULT_CHECK(stream->Read(&m_armorCount, 2));
    if (m_armorCount > 0) {
        m_armors = (RGE_Armor_Attack *)calloc(m_armorCount, 4);
        RESULT_CHECK(stream->Read(m_armors, m_armorCount << 2));
    } else {
        m_armors = NULL;
    }
    RESULT_CHECK(stream->Read(&m_defenseTerrainBonus, 2));
    RESULT_CHECK(stream->Read(&m_maxRange, 4));
    RESULT_CHECK(stream->Read(&m_blastWidth, 4));
    RESULT_CHECK(stream->Read(&m_reloadTime, 4));
    RESULT_CHECK(stream->Read(&m_projectileId, 2));
    RESULT_CHECK(stream->Read(&m_accuracyPercent, 2));
    RESULT_CHECK(stream->Read(&m_breakOffCombat, 1));
    RESULT_CHECK(stream->Read(&m_frameDelay, 2));
    RESULT_CHECK(stream->Read(&m_graphicDisplacement[0], 4));
    RESULT_CHECK(stream->Read(&m_graphicDisplacement[1], 4));
    RESULT_CHECK(stream->Read(&m_graphicDisplacement[2], 4));
    RESULT_CHECK(stream->Read(&m_blastAttackLevel, 1));
    RESULT_CHECK(stream->Read(&m_minRange, 4));
    if (g_readVersion >= 10.36f) {
        RESULT_CHECK(stream->Read(&m_accuracyDispersion, 4));
    } else {
        short dispersion = m_accuracyPercent;
        m_accuracyPercent = 0;
        m_accuracyDispersion = (float)dispersion;
    }
    RESULT_CHECK(stream->Read(&attackSprite, 2));
    m_attackSprite = (attackSprite >= 0 ? (*sprites)[attackSprite] : ref_ptr<RGE_Sprite>()).pointer;
    if (g_readVersion >= 7.01f) {
        RESULT_CHECK(stream->Read(&m_displayedArmor, 2));
        RESULT_CHECK(stream->Read(&m_displayedAttack, 2));
        RESULT_CHECK(stream->Read(&m_displayedRange, 4));
        RESULT_CHECK(stream->Read(&m_displayedReloadTime, 4));
    } else {
        RGE_Armor_Attack *armors = m_armors;
        m_displayedArmor = -1;
        if (armors != NULL) {
            for (int i = 0; i < m_armorCount; i++) {
                if (armors[i].type == 4 && armors[i].amount > m_displayedArmor)
                    m_displayedArmor = armors[i].amount;
            }
        }
        if (armors == NULL || m_displayedArmor == -1) {
            m_displayedArmor = m_baseArmor;
            if (armors != NULL) {
                for (int i = 0; i < m_armorCount; i++) {
                    if (armors[i].amount > m_displayedArmor)
                        m_displayedArmor = armors[i].amount;
                }
            }
        }
        m_displayedAttack = 0;
        if (m_attacks != NULL) {
            int count = m_attackCount;
            for (int i = 0; i < count; i++) {
                short type = m_attacks[i].type;
                if ((type == 4 || type == 3) && m_attacks[i].amount > m_displayedAttack)
                    m_displayedAttack = m_attacks[i].amount;
            }
            if (count < 1 || m_displayedAttack == 0) {
                short best = 0;
                for (int i = 0; i < count; i++) {
                    if (best < m_attacks[i].amount) {
                        best = m_attacks[i].amount;
                        m_displayedAttack = best;
                    }
                }
            }
        }
        m_displayedRange = m_maxRange;
        m_displayedReloadTime = m_reloadTime;
    }
    return Result("", 0);
}

// 0x892120
// Reads what small_save (0x892d60) writes: the acting object's part, then
// the master type, 50, the members it does not write copied from the
// world's master of its copy's number, the base armour (a byte before
// version 11.52, though the save writes 2), the attacks and the armours
// (each after its count, a new array when it is above 0), the reload
// time, the range, the accuracy, the projectile, the defense terrain
// bonus, the range again, the blast and the minimum range.
// Exact: the version test in the executable's sense
// (lever bk) and the counts' arrays read on the `> 0` branch first.
Result RGE_Master_Combat_Object::small_load(Stream *stream, RGE_Master_Static_Object **worldMasters,
                                            MasterSprites *sprites, MasterSounds *sounds)
{
    unsigned char baseArmor;

    RESULT_CHECK(RGE_Master_Action_Object::small_load(stream, worldMasters, sprites, sounds));
    RGE_Master_Combat_Object *other = static_cast<RGE_Master_Combat_Object *>(worldMasters[m_copyId]);
    m_masterType = 50;
    if (other != NULL) {
        m_attackSprite = other->m_attackSprite;
        m_baseArmor = other->m_baseArmor;
        m_defenseTerrainBonus = other->m_defenseTerrainBonus;
        m_maxRange = other->m_maxRange;
        m_blastWidth = other->m_blastWidth;
        m_reloadTime = other->m_reloadTime;
        m_projectileId = other->m_projectileId;
        m_accuracyPercent = other->m_accuracyPercent;
        m_breakOffCombat = other->m_breakOffCombat;
        m_frameDelay = other->m_frameDelay;
        m_graphicDisplacement[0] = other->m_graphicDisplacement[0];
        m_graphicDisplacement[1] = other->m_graphicDisplacement[1];
        m_graphicDisplacement[2] = other->m_graphicDisplacement[2];
        m_blastAttackLevel = other->m_blastAttackLevel;
        m_minRange = other->m_minRange;
        m_displayedArmor = other->m_displayedArmor;
        m_displayedAttack = other->m_displayedAttack;
        m_displayedRange = other->m_displayedRange;
        m_displayedReloadTime = other->m_displayedReloadTime;
        m_accuracyDispersion = other->m_accuracyDispersion;
    }
    if (g_readVersion >= 11.52f) {
        RESULT_CHECK(stream->Read(&m_baseArmor, 2));
    } else {
        RESULT_CHECK(stream->Read(&baseArmor, 1));
        m_baseArmor = baseArmor;
    }
    RESULT_CHECK(stream->Read(&m_attackCount, 2));
    if (m_attackCount > 0) {
        m_attacks = (RGE_Armor_Attack *)calloc(m_attackCount, 4);
        RESULT_CHECK(stream->Read(m_attacks, m_attackCount << 2));
    } else {
        m_attacks = NULL;
    }
    RESULT_CHECK(stream->Read(&m_armorCount, 2));
    if (m_armorCount > 0) {
        m_armors = (RGE_Armor_Attack *)calloc(m_armorCount, 4);
        RESULT_CHECK(stream->Read(m_armors, m_armorCount << 2));
    } else {
        m_armors = NULL;
    }
    RESULT_CHECK(stream->Read(&m_reloadTime, 4));
    RESULT_CHECK(stream->Read(&m_maxRange, 4));
    RESULT_CHECK(stream->Read(&m_accuracyPercent, 2));
    RESULT_CHECK(stream->Read(&m_projectileId, 2));
    RESULT_CHECK(stream->Read(&m_defenseTerrainBonus, 2));
    RESULT_CHECK(stream->Read(&m_maxRange, 4));
    RESULT_CHECK(stream->Read(&m_blastWidth, 4));
    RESULT_CHECK(stream->Read(&m_minRange, 4));
    return Result("", 0);
}

// 0x8927e0
// The acting object's line, then the attack sprite, the base armor, the
// counts of the armors and attacks, the range, the blast, the reload, the
// projectile, the accuracy and the rest; each armor and attack on a line
// of its own; then what the interface shows, computed as load computes it
// before version 7.01 (the best armor of class 4, else the best of all or
// the base armor; the best attack of the classes 3 and 4, else the best of
// all; the range and the reload time); 1.
// TODO(decomp): the frame delay is read with %hd and kept as a byte.
int RGE_Master_Combat_Object::loadText(FILE *infile, MasterSprites *sprites, MasterSounds *sounds, short id)
{
    short attackSprite;
    short breakOffCombat;
    short frameDelay;
    short blastAttackLevel;

    RGE_Master_Action_Object::loadText(infile, sprites, sounds, id);
    m_masterType = 50;
    fscanf(infile, "%hd %hd %hd %hd %hd %f %f %f %hd %hd %hd %hd %f %f %f %hd %f %f", &attackSprite, &m_baseArmor,
           &m_armorCount, &m_attackCount, &m_defenseTerrainBonus, &m_maxRange, &m_blastWidth, &m_reloadTime,
           &m_projectileId, &m_accuracyPercent, &breakOffCombat, &frameDelay, &m_graphicDisplacement[0],
           &m_graphicDisplacement[1], &m_graphicDisplacement[2], &blastAttackLevel, &m_minRange,
           &m_accuracyDispersion);
    if (m_armorCount > 0) {
        m_armors = (RGE_Armor_Attack *)calloc(m_armorCount, 4);
        for (short i = 0; i < m_armorCount; i++)
            fscanf(infile, "%hd %hd", &m_armors[i].type, &m_armors[i].amount);
    } else {
        m_armors = NULL;
    }
    if (m_attackCount > 0) {
        m_attacks = (RGE_Armor_Attack *)calloc(m_attackCount, 4);
        for (short i = 0; i < m_attackCount; i++)
            fscanf(infile, "%hd %hd", &m_attacks[i].type, &m_attacks[i].amount);
    } else {
        m_attacks = NULL;
    }
    m_attackSprite = (attackSprite >= 0 ? (*sprites)[attackSprite] : ref_ptr<RGE_Sprite>()).pointer;
    RGE_Armor_Attack *armors = m_armors;
    m_blastAttackLevel = static_cast<unsigned char>(blastAttackLevel);
    m_breakOffCombat = static_cast<unsigned char>(breakOffCombat);
    m_frameDelay = static_cast<unsigned char>(frameDelay);
    m_displayedArmor = -1;
    if (armors != NULL) {
        for (int i = 0; i < m_armorCount; i++) {
            if (armors[i].type == 4 && armors[i].amount > m_displayedArmor)
                m_displayedArmor = armors[i].amount;
        }
    }
    if (armors == NULL || m_displayedArmor == -1) {
        m_displayedArmor = m_baseArmor;
        if (armors != NULL) {
            for (int i = 0; i < m_armorCount; i++) {
                if (armors[i].amount > m_displayedArmor)
                    m_displayedArmor = armors[i].amount;
            }
        }
    }
    int count = m_attackCount;
    m_displayedAttack = 0;
    if (count > 0) {
        for (int i = 0; i < count; i++) {
            if (m_attacks != NULL) {
                short type = m_attacks[i].type;
                if ((type == 4 || type == 3) && m_attacks[i].amount > m_displayedAttack)
                    m_displayedAttack = m_attacks[i].amount;
            }
        }
        if (m_displayedAttack != 0)
            goto attackSet;
    }
    {
        short best = m_displayedAttack;
        if (m_attacks != NULL && count > 0) {
            for (int i = 0; i < count; i++) {
                if (m_attacks[i].amount > best) {
                    best = m_attacks[i].amount;
                    m_displayedAttack = best;
                }
            }
        }
    }
attackSet:
    m_displayedRange = m_maxRange;
    m_displayedReloadTime = m_reloadTime;
    return 1;
}

// 0x892b80
int RGE_Master_Combat_Object::copyFrom(RGE_Master_Combat_Object *other)
{
    RGE_Master_Action_Object::copyFrom(other);
    m_masterType = 50;
    m_attackSprite = other->m_attackSprite;
    m_baseArmor = other->m_baseArmor;
    m_attackCount = other->m_attackCount;
    if (m_attackCount > 0) {
        m_attacks = (RGE_Armor_Attack *)calloc(m_attackCount, sizeof(RGE_Armor_Attack));
        copyBytesIndexed(m_attacks, other->m_attacks, m_attackCount * (int)sizeof(RGE_Armor_Attack));
    } else {
        m_attacks = NULL;
    }
    m_armorCount = other->m_armorCount;
    if (m_armorCount > 0) {
        m_armors = (RGE_Armor_Attack *)calloc(m_armorCount, sizeof(RGE_Armor_Attack));
        copyBytesIndexed(m_armors, other->m_armors, m_armorCount * (int)sizeof(RGE_Armor_Attack));
    } else {
        m_armors = NULL;
    }
    m_defenseTerrainBonus = other->m_defenseTerrainBonus;
    m_maxRange = other->m_maxRange;
    m_blastWidth = other->m_blastWidth;
    m_reloadTime = other->m_reloadTime;
    m_projectileId = other->m_projectileId;
    m_accuracyPercent = other->m_accuracyPercent;
    m_breakOffCombat = other->m_breakOffCombat;
    m_frameDelay = other->m_frameDelay;
    m_graphicDisplacement[0] = other->m_graphicDisplacement[0];
    m_graphicDisplacement[1] = other->m_graphicDisplacement[1];
    m_graphicDisplacement[2] = other->m_graphicDisplacement[2];
    m_blastAttackLevel = other->m_blastAttackLevel;
    m_minRange = other->m_minRange;
    m_displayedArmor = other->m_displayedArmor;
    m_displayedAttack = other->m_displayedAttack;
    m_displayedRange = other->m_displayedRange;
    m_displayedReloadTime = other->m_displayedReloadTime;
    m_accuracyDispersion = other->m_accuracyDispersion;
    return 1;
}

// 0x892d60
// The acting object's part of a player's copy, then the base armour, the
// attacks and the armours (each list after its count, when it is above 0),
// the reload time, the range, the accuracy, the projectile, the defense
// terrain bonus, the range again, the blast and the minimum range.
Result RGE_Master_Combat_Object::small_save(Stream *outfile)
{
    RESULT_CHECK(RGE_Master_Action_Object::small_save(outfile));
    RESULT_CHECK(outfile->Write(&m_baseArmor, 2));
    RESULT_CHECK(outfile->Write(&m_attackCount, 2));
    if (m_attackCount > 0)
        RESULT_CHECK(outfile->Write(m_attacks, m_attackCount * 4));
    RESULT_CHECK(outfile->Write(&m_armorCount, 2));
    if (m_armorCount > 0)
        RESULT_CHECK(outfile->Write(m_armors, m_armorCount * 4));
    RESULT_CHECK(outfile->Write(&m_reloadTime, 4));
    RESULT_CHECK(outfile->Write(&m_maxRange, 4));
    RESULT_CHECK(outfile->Write(&m_accuracyPercent, 2));
    RESULT_CHECK(outfile->Write(&m_projectileId, 2));
    RESULT_CHECK(outfile->Write(&m_defenseTerrainBonus, 2));
    RESULT_CHECK(outfile->Write(&m_maxRange, 4));
    RESULT_CHECK(outfile->Write(&m_blastWidth, 4));
    RESULT_CHECK(outfile->Write(&m_minRange, 4));
    return Result("", 0);
}
