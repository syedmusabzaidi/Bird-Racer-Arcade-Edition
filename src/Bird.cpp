// This game is made by Sakhi, Ayaan Imran and Kashan. | MIT License
#include "Bird.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace {
float approach(float value, float goal, float amount) {
    return value + std::clamp(goal - value, -amount, amount);
}
}

const Feature* nextFeature(const Track& track, float distance, Kind kind) {
    const auto& items = track.features();
    auto it = std::upper_bound(items.begin(), items.end(), distance,
        [](float s, const Feature& f) { return s < f.distance; });
    for (; it != items.end(); ++it)
        if (it->kind == kind) return &*it;
    return nullptr;
}

float Bird::magnet(const Track& track, BirdInput input) const {
    const auto& r = config::rings;
    float manual = std::min(1.0f, std::abs(input.yaw));
    if (!assist || manual >= 1 || recovery > 0 || dashTime > 0) return {};
    auto ring = nextFeature(track, current.distance, Kind::Ring);
    if (!ring) return {};
    float gap = ring->distance - current.distance;
    if (gap > r.assistRange) return {};
    float yaw = std::atan2(ring->side - current.side, gap) * RAD2DEG;
    float angle = std::abs(yaw - current.yaw);
    float weight = r.magnet * (1 - manual) * std::max(0.0f, 1 - angle / r.coneDegrees);
    return yaw * weight;
}

float Score::accuracy() const {
    int total = centers + clips + misses;
    return total ? 100.0f * (centers + clips) / total : 0.0f;
}

Bird::Bird(config::Ratings ratings)
    : species(ratings.species), speed(config::physics.cruiseSpeed * config::stats.map(ratings).speed),
      stats(config::stats.map(ratings)), cruise(speed) {}

Pose Bird::pose(float alpha) const {
    if (current.distance == 0) return current;
    auto mix = [alpha](float a, float b) { return a + (b - a) * alpha; };
    return {mix(previous.distance, current.distance), mix(previous.side, current.side),
            mix(previous.yaw, current.yaw), mix(previous.bank, current.bank),
            previous.wheel + alpha*std::remainder(current.wheel-previous.wheel,2*PI)};
}

void Bird::announce(const char* text) {
    event = text;
    eventTime = 0.85f;
    ++eventId;
}

bool Bird::block() {
    if (!shield) return false;
    shield = false;
    immunity = config::shield.hitGrace;
    announce("BLOCKED");
    return true;
}

void Bird::swapPlace(Bird& other) {
    std::swap(current.distance,other.current.distance);
    std::swap(current.side,other.current.side);
    previous = current;
    other.previous = other.current;
    swapDelay = other.swapDelay = 1.5f;
}

float Bird::itemTime(float seconds) const {
    return species == Species::Kingfisher ? seconds * .75f : seconds;
}

void Bird::takeHit() {
    if (species == Species::Phoenix) {
        burst = std::max(burst, 1.6f);
        announce("REBIRTH");
    }
}

void Bird::hit(bool heavy) {
    if (immunity > 0 || boosting || dashTime > 0 || block()) return;
    immunity = heavy ? 1.2f : config::shield.hitGrace;
    cruise = std::max(config::physics.minSpeed, cruise * (1.f - (heavy ? .56f : .30f)/stats.weight));
    surge = launch = 0;
    speed = cruise;
    impact = heavy ? 1.0f : 0.45f;
    stagger = heavy ? 0.0f : 0.32f;
    recovery = heavy ? 1.0f : 0.0f;
    current.yaw = (current.side > 0 ? -18.0f : 18.0f)/stats.weight;
    announce(heavy ? "BACK IN CONTROL" : "SCRAPE!");
    takeHit();
}

void Bird::cross(const Feature& object, float error) {
    if (object.kind == Kind::Ring) {
        // A swap can send a racer back through the same rings.
        int passed = score.centers + score.clips + score.misses;
        if (object.number <= passed) return;
        if (object.number > passed + 1) {
            score.misses += object.number - passed - 1;
            score.combo = 0;
        }
        if (error > object.radius) {
            ++score.misses;
            score.combo = 0;
            announce("MISSED");
            return;
        }
        bool center = error < object.radius * 0.35f;
        if (center) ++score.centers;
        else ++score.clips;
        score.best = std::max(score.best, ++score.combo);
        energy = std::min(1.0f, energy + config::rings.energyReward * (center ? 1.0f : 0.4f));
        surge = center ? 0.85f : 0.35f;
        int combo=std::min(score.combo,3);
        surge*=combo;
        if (object.cluster>0 && score.combo>=object.cluster) {
            burst=std::max(burst,2.8f);
            surge=3.2f;
            announce("Ultimate Boost!");
        } else if (object.cluster>=0) announce(combo==3 ? "3x Boost" : combo==2 ? "2x Boost" : center ? "RING BOOST" : "CLIPPED!");
    } else if (error <= object.radius && object.kind == Kind::Gate) {
        if (object.distance <= lastGate) return;
        lastGate = object.distance;
        launch = 1.45f;
        current.yaw = 0;
        announce("Checkpoint!");
    } else if (object.kind == Kind::Pickup && error <= object.radius) {
        if (stored!=Powerup::None) {
            announce("Item slot full");
            return;
        }
        if (object.distance <= lastPickup || (shield && object.item == Powerup::Shield)) return;
        lastPickup = object.distance;
        stored = object.item;
        itemAge = 0;
        announce(itemName(stored));
    }
}

void Bird::update(const Track& track, BirdInput input, float dt) {
    previous = current;
    if (current.distance >= track.length()) {
        speed = approach(speed,0,dt*42);
        current.distance = std::min(track.length()+85, current.distance + speed*dt);
        current.wheel = std::fmod(current.wheel + speed*dt/.44f,2*PI);
        return;
    }
    const auto& p = config::physics;
    const auto& b = config::boost;
    for (float* timer : {&eventTime, &cooldown, &burst, &slow, &pullTime, &swapDelay, &refillDelay, &surge,
                         &launch, &immunity, &stagger, &recovery})
        *timer = std::max(0.0f, *timer - dt);
    impact = approach(impact, 0, dt * 2.5f);

    if (input.dash && cooldown == 0 && recovery == 0) {
        dashDir = input.dash;
        dashTime = p.dashDuration;
        cooldown = p.dashCooldown;
        announce("SIDE DASH");
    }
    float dodge = 0;
    if (dashTime > 0) {
        float fraction = std::min(dt, dashTime) / p.dashDuration;
        dodge = dashDir * p.dashDistance * fraction;
    }

    if (stored != Powerup::None) itemAge += dt;
    if (input.brake && std::abs(input.yaw) > .15f && recovery == 0) {
        charge = std::min(1.f,charge + dt*stats.drift/1.65f);
    } else if (charge > 0) {
        if (charge >= .08f && recovery == 0) {
            burst = std::max(burst,charge*2.3f);
            announce("DRIFT BOOST");
        }
        charge = 0;
    }
    boosting = input.boost && energy > 0 && recovery == 0;
    if (boosting) {
        energy = std::max(0.0f, energy - dt * b.drainPerSecond / stats.capacity);
        refillDelay = b.refillDelay;
    } else if (refillDelay == 0) {
        energy = std::min(1.0f, energy + dt * b.refillPerSecond * (species == Species::Pelican ? .55f : 1.f));
    }

    const auto& wake = config::slipstream;
    draft = approach(draft, input.drafting ? 1.0f : 0.0f,
        dt * (input.drafting ? wake.buildRate : wake.decayRate));
    if (input.drafting)
        energy = std::min(1.0f, energy + dt * draft * wake.refillPerSecond);

    float aim = magnet(track, input);
    float control = recovery > 0 ? 0.3f : (stagger > 0 ? 0.5f : 1.0f);
    float rate = stats.handling * control * dt;
    float steering = input.yaw * (input.brake ? 48.f : 35.f) * control;
    if (input.yaw == 0) steering = aim;
    current.yaw = approach(current.yaw, steering, p.yawRate * rate * (input.brake ? 1.45f : 1.f));
    current.bank = approach(current.bank, input.yaw * p.maxBank * control, p.bankRate * dt);

    float target = p.cruiseSpeed * stats.speed;
    if (boosting) target += b.extraSpeed;
    target = target * input.pace + draft * wake.extraSpeed;
    float acceleration = (boosting ? b.acceleration : p.acceleration) * stats.acceleration;
    cruise = approach(cruise, target, dt * (input.brake ? 38.f : acceleration));
    float bonus = launch > 0 ? 26.0f : (surge > 0 ? 16.0f * std::min(1.f,surge / 0.85f) : 0.0f);
    if (species == Species::Kingfisher && launch <= 0) bonus *= 1.5f;
    if (burst > 0) bonus += 22;
    bonus = std::min(bonus,36.f);
    float drive = cruise;
    if (slow > 0) {
        drive *= .52f;
        bonus *= .35f;
    }
    speed = std::min(drive + bonus, p.maxSpeed * stats.speed + (bonus > 0 ? 15 : 0));

    float yaw = current.yaw * DEG2RAD;
    drive = speed - bonus;
    float step = dt * (drive * std::cos(yaw) + bonus);
    current.distance += step;
    if (current.distance >= track.length())
        finishFraction = std::clamp((track.length() - previous.distance) / step, 0.0f, 1.0f);
    float pull = recovery > 0 ? 2.4f : (assist ? 0.025f : 0.f);
    if (input.brake) current.side += input.yaw * 7.f * dt;
    current.side += dodge + dt * (drive * std::sin(yaw) - pull * current.side);
    current.wheel = std::fmod(current.wheel + speed * dt / .44f, 2*PI);

    if (pullTime > 0) {
        auto ring = nextFeature(track,previous.distance,Kind::Ring);
        if (ring) {
            current.side = approach(current.side,ring->side,dt*22);
        }
    }
    float radius = p.collisionRadius;
    float limit = Track::width - 2.95f;
    if (std::abs(current.side) > limit) {
        hit(std::abs(current.yaw) > 38);
        current.side = std::copysign(limit, current.side);
        if (current.side*current.yaw>0) current.yaw=0;
    }
    const auto& items = track.features();
    auto it = std::lower_bound(items.begin(), items.end(), current.distance - 5,
        [](const Feature& f, float s) { return f.distance < s; });
    for (; it != items.end(); ++it) {
        const auto& obj = *it;
        float gap = obj.distance - current.distance;
        if (gap > 5) break;
        if (gap < -5 || obj.kind == Kind::Cliff || obj.kind == Kind::Finish) continue;
        if (previous.distance < obj.distance && gap <= 0) {
            float t = (obj.distance - previous.distance) / (current.distance - previous.distance);
            Pose at = pose(t);
            if (obj.kind==Kind::Obstacle) {
                float x=std::abs(at.side-obj.side);
                if (x < obj.radius + radius) hit(x < obj.radius);
            } else cross(obj, std::abs(at.side - obj.side));
        }
    }
    if (current.distance >= track.length())
        score.misses = track.ringCount - score.centers - score.clips;
    dashTime = std::max(0.0f, dashTime - dt);
}
