#pragma once

#include "core/string_id.hpp"

#include <entt/entt.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace raven {

// ── Spatial ──────────────────────────────────────────────────────

/// @brief 2D position and rotation in world space.
struct Transform2D {
    float x = 0.f;        ///< World X position in pixels.
    float y = 0.f;        ///< World Y position in pixels.
    float rotation = 0.f; ///< Rotation in radians.
};

/// @brief Linear velocity vector in pixels per second.
struct Velocity {
    float dx = 0.f; ///< Horizontal speed in pixels/s.
    float dy = 0.f; ///< Vertical speed in pixels/s.
};

// ── Interpolation ───────────────────────────────────────────────

/// @brief Stores the previous tick's position for render interpolation.
struct PreviousTransform {
    float x = 0.f; ///< Previous X position in pixels.
    float y = 0.f; ///< Previous Y position in pixels.
};

// ── Rendering ────────────────────────────────────────────────────

/// @brief Sprite rendering data referencing a frame within a sprite sheet.
struct Sprite {
    StringId sheet_id;    ///< Interned identifier of the SpriteSheet to draw from.
    int frame_x = 0;      ///< Frame column index in the sheet.
    int frame_y = 0;      ///< Frame row index in the sheet.
    int width = 32;       ///< Rendered width in pixels; 0 uses the sheet's frame width.
    int height = 32;      ///< Rendered height in pixels; 0 uses the sheet's frame height.
    int layer = 0;        ///< Render order (higher values draw on top).
    bool flip_x = false;  ///< Flip the sprite horizontally when drawing.
    float offset_x = 0.f; ///< Horizontal render offset from entity center in pixels.
    float offset_y = 0.f; ///< Vertical render offset from entity center in pixels.
};

/// @brief Plays a named clip from the sprite's sheet (see AnimationLibrary).
///
/// update_animation advances it and writes the current frame into the
/// entity's Sprite. If the sheet has no clip by this name, the Sprite keeps
/// its frame. Change clips with systems::play_clip.
struct Animation {
    StringId clip;         ///< Interned clip name (the Aseprite tag).
    int frame = 0;         ///< Index into the clip's frames.
    float elapsed = 0.f;   ///< Seconds spent on the current frame.
    int passes = 0;        ///< Completed passes through the clip.
    bool finished = false; ///< A repeat-limited clip has shown its last frame in full.
};

/// @brief What the player animation last saw of the player's action, so a
/// new swing or dash can be told from one that is still running.
///
/// Added by systems::update_player_animation on first use.
struct ActionAnimation {
    /// @brief Which action drives the clip.
    enum class Kind : uint8_t { None, Melee, GroundSlam, Dash };
    Kind kind = Kind::None; ///< The action seen on the last tick.
    float remaining = 0.f;  ///< Its time remaining then, in seconds.
};

// ── Collision ────────────────────────────────────────────────────

/// @brief Circular hitbox for collision detection (circle-circle checks).
struct CircleHitbox {
    float radius = 6.f;   ///< Hitbox radius in pixels.
    float offset_x = 0.f; ///< X offset from the entity's Transform2D position.
    float offset_y = 0.f; ///< Y offset from the entity's Transform2D position.
};

/// @brief Axis-aligned rectangular hitbox for collision detection.
struct RectHitbox {
    float width = 16.f;   ///< Hitbox width in pixels.
    float height = 16.f;  ///< Hitbox height in pixels.
    float offset_x = 0.f; ///< X offset from the entity's Transform2D position.
    float offset_y = 0.f; ///< Y offset from the entity's Transform2D position.
};

// ── Gameplay ─────────────────────────────────────────────────────

/// @brief Marks an entity as the player and stores player-specific stats.
struct Player {
    float speed = 200.f; ///< Movement speed in pixels per second.
    int lives = 3;       ///< Remaining lives.
};

/// @brief Marks an entity as an enemy with a type classification.
struct Enemy {
    /// @brief Enemy tier affecting behaviour and scoring.
    enum class Type : uint8_t {
        Grunt, ///< Basic enemy.
        Mid,   ///< Mid-tier enemy.
        Boss   ///< Boss enemy.
    };
    Type type = Type::Grunt; ///< This enemy's type.
};

/// @brief Default chance that an enemy of a tier drops a weapon stabilizer
/// on death: bosses always, mids sometimes, grunts never.
/// @param tier The enemy tier.
/// @return Probability from 0 to 1.
[[nodiscard]] constexpr float default_stabilizer_drop(Enemy::Type tier) {
    switch (tier) {
    case Enemy::Type::Boss:
        return 1.f;
    case Enemy::Type::Mid:
        return 0.15f;
    case Enemy::Type::Grunt:
        return 0.f;
    }
    return 0.f;
}

/// @brief Default body damage of a disarmed enemy of a tier. A disarmed
/// enemy charges the player, so it has to be able to hurt.
/// @param tier The enemy tier.
/// @return Damage per contact hit.
[[nodiscard]] constexpr float default_disarmed_contact_damage(Enemy::Type tier) {
    switch (tier) {
    case Enemy::Type::Boss:
        return 30.f;
    case Enemy::Type::Mid:
        return 20.f;
    case Enemy::Type::Grunt:
        return 15.f;
    }
    return 15.f;
}

/// @brief How an enemy is disarmed, from its enemy definition. Enemies
/// without it disarm on the first melee hit, with the tier's default damage.
struct Disarmable {
    int hits_left = 1;           ///< Melee hits still needed to knock the weapon out.
    float contact_damage = 15.f; ///< Body damage once disarmed, if it has none of its own.
};

/// @brief Chance this enemy drops a weapon stabilizer on death, from its
/// enemy definition. Enemies without it use default_stabilizer_drop().
struct StabilizerDrop {
    float chance = 0.f; ///< Probability from 0 to 1.
};

/// @brief Hit points for damageable entities.
struct Health {
    float current = 1.f; ///< Current hit points.
    float max = 1.f;     ///< Maximum hit points.
};

/// @brief Marks an entity as a projectile with ownership tracking.
struct Bullet {
    /// @brief Which side fired this bullet (determines collision rules).
    enum class Owner : uint8_t {
        Player, ///< Fired by the player.
        Enemy   ///< Fired by an enemy.
    };
    Owner owner = Owner::Enemy; ///< Who fired this bullet.
};

/// @brief Remaining lifetime before automatic despawn.
struct Lifetime {
    float remaining = 5.f; ///< Seconds until the entity is destroyed.
};

/// @brief Deals damage on collision with an applicable target.
struct DamageOnContact {
    float damage = 1.f; ///< Amount of damage dealt on contact.
};

/// @brief Temporary invulnerability (e.g. after taking a hit).
struct Invulnerable {
    float remaining = 0.f; ///< Seconds of invulnerability left.
};

/// @brief Post-hit grace period in seconds, shared by every damage source.
/// Long enough that one overlapping bullet clump costs one hit; short
/// enough that tanking through patterns is not viable.
inline constexpr float post_hit_invuln = 0.5f;

/// @brief Score value awarded when this entity is destroyed.
struct ScoreValue {
    int points = 100; ///< Points awarded to the player on kill.
};

// ── Aiming / Shooting ───────────────────────────────────────────

/// @brief Resolved aim direction for shooting. Updated each tick from input.
struct AimDirection {
    float x = 1.f; ///< Aim X component (unit vector).
    float y = 0.f; ///< Aim Y component (unit vector).
};

/// @brief Cooldown timer for shooting. Prevents firing every tick.
struct ShootCooldown {
    float remaining = 0.f; ///< Time until next shot allowed (seconds).
    float rate = 0.2f;     ///< Minimum interval between shots (seconds).
};

// ── Weapon ──────────────────────────────────────────────────────

/// @brief Weapon stats controlling bullet properties and fire behavior.
struct Weapon {
    /// @brief Weapon rarity tier affecting stabilization rules.
    enum class Tier : uint8_t {
        Common,   ///< Basic drops. Can be stabilized.
        Rare,     ///< Mid-tier drops. Can be stabilized.
        Legendary ///< Top-tier drops. Cannot be stabilized.
    };

    Tier tier = Tier::Common;    ///< This weapon's rarity tier.
    float bullet_speed = 300.f;  ///< Bullet travel speed in pixels/sec.
    float bullet_damage = 1.f;   ///< Damage dealt per bullet on contact.
    float bullet_lifetime = 3.f; ///< Bullet lifetime in seconds.
    float bullet_hitbox = 2.f;   ///< Bullet collision radius in pixels.
    float fire_rate = 0.2f;      ///< Minimum interval between shots (seconds).
    int bullet_count = 1;        ///< Bullets per shot.
    float spread_angle = 0.f;    ///< Arc width in degrees (0 = single line).
    StringId bullet_sheet;       ///< Interned sprite sheet ID for bullets.
    int bullet_frame_x = 1;      ///< Frame column in the sheet.
    int bullet_frame_y = 0;      ///< Frame row in the sheet.
    int bullet_width = 8;        ///< Pixel width of bullet frame.
    int bullet_height = 8;       ///< Pixel height of bullet frame.
    bool piercing = false;       ///< Whether bullets pass through targets.
};

// ── Emitter ─────────────────────────────────────────────────────

/// @brief Drives a bullet pattern from the pattern library on an entity.
struct BulletEmitter {
    StringId pattern_name;             ///< Interned name of the PatternDef to execute.
    std::vector<float> cooldowns;      ///< Per-emitter cooldown timers (seconds).
    std::vector<float> current_angles; ///< Per-emitter current rotation angles (degrees).
    bool active = true;                ///< Whether this emitter is currently firing.
    float hold_fire = 0.f; ///< Seconds before it may fire at all; runs down even while inactive.
};

// ── Pickup / Decay ──────────────────────────────────────────────

/// @brief Marks an entity as a weapon pickup that grants its weapon on collection.
struct WeaponPickup {
    Weapon weapon; ///< The weapon stats to give the player.
};

/// @brief Timer for a temporary stolen weapon. Reverts to default when expired.
struct WeaponDecay {
    float remaining = 10.f; ///< Seconds until stolen weapon expires.
};

/// @brief Stores the player's base weapon to revert to after WeaponDecay expires.
struct DefaultWeapon {
    Weapon weapon; ///< The player's original weapon.
};

// ── Enemy AI ────────────────────────────────────────────────────

/// @brief AI behavior configuration for enemy entities.
struct AiBehavior {
    /// @brief Enemy movement archetype.
    enum class Archetype : uint8_t { Chaser, Drifter, Stalker, Coward };

    /// @brief Current behavioral phase (simple state machine).
    enum class Phase : uint8_t { Idle, Advance, Attack, Retreat };

    Archetype archetype = Archetype::Chaser; ///< Movement archetype.
    Phase phase = Phase::Idle;               ///< Current phase.

    float move_speed = 60.f;        ///< Movement speed in pixels/s.
    float activation_range = 200.f; ///< Distance at which AI activates.
    float preferred_range = 0.f;    ///< Desired distance from player (Stalker).
    float attack_range = 80.f;      ///< Range at which emitter activates.
    float phase_timer = 0.f;        ///< Timer for phase transitions.
    float strafe_dir = 1.f;         ///< Strafe direction multiplier (+1/-1).
};

/// @brief Deals damage on spatial overlap (e.g. Chaser body damage).
struct ContactDamage {
    float damage = 15.f;   ///< Damage dealt per hit.
    float cooldown = 0.5f; ///< Minimum interval between hits (seconds).
    float timer = 0.f;     ///< Time until next hit allowed.
};

/// @brief Knockback impulse applied to an enemy when hit by a bullet.
struct Knockback {
    float dx = 0.f;        ///< Knockback velocity X in pixels/s.
    float dy = 0.f;        ///< Knockback velocity Y in pixels/s.
    float remaining = 0.f; ///< Duration remaining in seconds.
};

// ── Player Class ────────────────────────────────────────────────

/// @brief Identifies the player's chosen class (UI/death messages only).
struct ClassId {
    /// @brief Available player classes.
    enum class Id : uint8_t {
        Brawler,      ///< Melee-focused tank class.
        Sharpshooter, ///< Ranged glass-cannon class.
        Knight        ///< Mobile melee class with the dash chain.
    };
    Id id = Id::Brawler; ///< This player's class.
};

/// @brief Persistent stat overrides applied when creating MeleeAttack.
struct MeleeStats {
    float damage = 2.f;        ///< Per-enemy melee damage.
    float range = 30.f;        ///< Arc reach in pixels.
    float half_angle = 0.785f; ///< Half-angle of the melee cone in radians.
    float knockback = 250.f;   ///< Knockback speed on hit.
    float duration = 0.1f;     ///< Active hitbox duration.
};

/// @brief Active ground slam attack (Brawler active ability).
struct GroundSlam {
    float damage = 4.f;       ///< Damage dealt to enemies in radius.
    float radius = 50.f;      ///< Area of effect radius in pixels.
    float knockback = 350.f;  ///< Knockback speed on hit.
    float remaining = 0.15f;  ///< Duration remaining in seconds.
    bool hit_checked = false; ///< Ensures hit check runs exactly once.
};

/// @brief Cooldown timer for ground slam ability.
struct GroundSlamCooldown {
    float remaining = 0.f; ///< Time until next slam allowed (seconds).
    float rate = 2.0f;     ///< Minimum interval between slams (seconds).
};

/// @brief Charged shot state (Sharpshooter passive — modifies shooting).
struct ChargedShot {
    float charge = 0.f;                  ///< Current charge level [0, 1].
    float charge_rate = 0.8f;            ///< Seconds to reach full charge.
    float min_damage_mult = 0.5f;        ///< Damage multiplier at zero charge.
    float max_damage_mult = 3.0f;        ///< Damage multiplier at full charge.
    float min_speed_mult = 1.0f;         ///< Bullet speed multiplier at zero charge.
    float max_speed_mult = 1.8f;         ///< Bullet speed multiplier at full charge.
    float move_penalty = 0.5f;           ///< Movement speed multiplier while charging.
    float full_charge_threshold = 0.95f; ///< Charge level for piercing shots.
    bool charging = false;               ///< Whether currently charging a shot.
    bool was_shooting = false;           ///< Previous frame's shoot state.
};

/// @brief Active concussion shot blast (Sharpshooter active ability).
struct ConcussionShot {
    float radius = 45.f;      ///< Area of effect radius in pixels.
    float knockback = 400.f;  ///< Knockback speed on hit.
    float damage = 1.f;       ///< Damage dealt to enemies in radius.
    float remaining = 0.1f;   ///< Duration remaining in seconds.
    bool hit_checked = false; ///< Ensures hit check runs exactly once.
};

/// @brief Cooldown timer for concussion shot ability.
struct ConcussionShotCooldown {
    float remaining = 0.f; ///< Time until next shot allowed (seconds).
    float rate = 3.0f;     ///< Minimum interval between shots (seconds).
};

// ── Melee / Dash ────────────────────────────────────────────────

/// @brief Active melee attack arc hitbox.
struct MeleeAttack {
    float damage = 2.f;        ///< Per-enemy damage.
    float range = 30.f;        ///< Arc reach in pixels.
    float half_angle = 0.785f; ///< ~45 deg half-angle (90 deg total cone).
    float knockback = 250.f;   ///< Knockback speed on hit.
    float remaining = 0.1f;    ///< Active hitbox duration.
    float aim_x = 1.f;         ///< Aim direction snapshot X.
    float aim_y = 0.f;         ///< Aim direction snapshot Y.
    bool hit_checked = false;  ///< Ensures arc check runs exactly once.
};

/// @brief Cooldown timer between melee attacks.
struct MeleeCooldown {
    float remaining = 0.f; ///< Time until next melee allowed (seconds).
    float rate = 0.4f;     ///< Minimum interval between attacks (seconds).
};

/// @brief Active dash state with burst velocity override.
struct Dash {
    float speed = 400.f;     ///< Dash travel speed in pixels/s.
    float duration = 0.12f;  ///< Total dash duration.
    float remaining = 0.12f; ///< Time remaining in the dash.
    float dir_x = 1.f;       ///< Dash direction X.
    float dir_y = 0.f;       ///< Dash direction Y.
};

/// @brief Cooldown timer between dashes.
struct DashCooldown {
    float remaining = 0.f; ///< Time until next dash allowed (seconds).
    float rate = 0.6f;     ///< Minimum interval between dashes (seconds).
};

/// @brief One follow-up granted by a dash from neutral.
///
/// The token buys either a second dash (dash_system) or the 360-degree
/// spin melee (melee_system) — whichever is used first consumes it, so
/// each dash chain gets mobility or the spin, never both. Expires
/// unspent when the window runs out.
struct DashFollowUp {
    float remaining = 0.35f; ///< Window to spend the follow-up (seconds).
};

/// @brief Tag: this class earns a DashFollowUp when dashing from neutral
/// (the Knight's class talent). Without it a dash grants no follow-up.
struct DashChainTalent {};

// ── Tags (empty structs for filtering) ───────────────────────────

/// @brief Tag: enemy lost its BulletEmitter via melee disarm.
struct Disarmed {};

/// @brief Tag: entity is removed when it leaves the play area.
struct OffScreenDespawn {};

/// @brief Bullet passes through targets instead of being destroyed.
///
/// Tracks targets already damaged so each is hit only once — without this
/// a piercing bullet would re-apply damage every tick while overlapping.
struct Piercing {
    std::vector<entt::entity> hit; ///< Entities this bullet has already damaged.
};

/// @brief Tag: marks a decay stabilizer pickup entity.
struct StabilizerPickup {};

/// @brief Tag: marks a visual-only explosion effect entity.
struct ExplosionVfx {};

// ── Room / Wave ────────────────────────────────────────────────

/// @brief A fire placed in a room ("Fire" entities in LDtk).
///
/// Gives warm light where the room is lit. Needs a Transform2D.
struct Fire {
    float phase = 0.f; ///< Offsets this fire's flicker from the others', in radians.
};

/// @brief Exit entity that transports the player to another room.
struct Exit {
    std::string target_level; ///< LDtk level name to load.
    bool open = false;        ///< Active only after room is cleared.
    float opens_in = 0.f;     ///< Seconds until it opens, once the room is cleared.
};

// ── Audio ───────────────────────────────────────────────────────

/// @brief Sound effect identifiers, mapped to loaded sounds by GameScene.
enum class Sfx : uint8_t {
    Shoot,     ///< Player fired a bullet.
    PlayerHit, ///< Player took damage.
    EnemyHit,  ///< Enemy took bullet damage.
    EnemyDown, ///< Enemy destroyed.
    Pickup,    ///< Weapon or stabilizer collected.
    Dash,      ///< Player dashed.
    Melee,     ///< Player swung melee.
    Count,     ///< Sentinel — keep last.
};

/// @brief Registry-context queue of sound requests for the current tick.
///
/// Systems push effects as gameplay events happen; GameScene drains the
/// queue after the system pipeline and forwards to the AudioEngine. Systems
/// must tolerate the queue being absent (unit tests don't create it).
struct AudioQueue {
    std::vector<Sfx> events; ///< Effects requested this tick, in order.
};

/// @brief Push a sound request if an AudioQueue exists in the registry ctx.
/// @param reg The ECS registry.
/// @param sfx The effect to request.
inline void push_sfx(entt::registry& reg, Sfx sfx) {
    if (auto* queue = reg.ctx().find<AudioQueue>()) {
        queue->events.push_back(sfx);
    }
}

/// @brief Sound id for an Sfx value, matching the config.json "sounds" keys.
/// @param sfx The effect to name.
/// @return Stable identifier string used by AudioEngine::load_sound/play.
[[nodiscard]] constexpr const char* sfx_sound_name(Sfx sfx) {
    switch (sfx) {
    case Sfx::Shoot:
        return "shoot";
    case Sfx::PlayerHit:
        return "player_hit";
    case Sfx::EnemyHit:
        return "enemy_hit";
    case Sfx::EnemyDown:
        return "enemy_down";
    case Sfx::Pickup:
        return "pickup";
    case Sfx::Dash:
        return "dash";
    case Sfx::Melee:
        return "melee";
    case Sfx::Count:
        break;
    }
    return "shoot";
}

// ── Game Context (registry singleton) ──────────────────────────

/// @brief Persistent session state stored in registry context.
struct GameState {
    int score = 0;             ///< Accumulated score for the session.
    int current_wave = 0;      ///< Index of the currently active wave.
    int total_waves = 0;       ///< Total number of waves in the current stage.
    bool room_cleared = false; ///< True when all waves are exhausted.
    bool game_over = false;    ///< True when the player has lost all lives.
    ClassId::Id player_class = ClassId::Id::Brawler; ///< Class used this session.
};

} // namespace raven
