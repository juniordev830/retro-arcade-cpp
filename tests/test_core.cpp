#include "../collision.hpp"

#include <cassert>
#include <limits>

int main() {
    const Vector2 ordinary(3.0F, 4.0F);
    assert(std::abs(ordinary.magnitude() - 5.0F) < 0.0001F);

    // Squaring 1e20F overflows float even though the magnitude is representable.
    const Vector2 large(1.0e20F, 0.0F);
    assert(std::isfinite(large.magnitude()));
    assert(std::abs(large.magnitude() / 1.0e20F - 1.0F) < 0.0001F);

    const Vector2 sum = Vector2(1.0F, 2.0F) + Vector2(3.0F, 4.0F);
    assert(sum.x == 4.0F);
    assert(sum.y == 6.0F);

    const Vector2 unit = ordinary.normalized();
    assert(std::abs(unit.x - 0.6F) < 0.0001F);
    assert(std::abs(unit.y - 0.8F) < 0.0001F);
    assert(std::abs(ordinary.distanceTo(Vector2(0.0F, 0.0F)) - 5.0F) < 0.0001F);
    const Vector2 zero = Vector2().normalized();
    assert(zero.x == 0.0F && zero.y == 0.0F);

    const float maximum = std::numeric_limits<float>::max();
    const float tiny = std::numeric_limits<float>::denorm_min();
    const float diagonal = std::sqrt(0.5F);
    const Vector2 unitLarge = Vector2(maximum, -maximum).normalized();
    const Vector2 unitTiny = Vector2(tiny, tiny).normalized();
    assert(std::abs(unitLarge.x - diagonal) < 0.0001F);
    assert(std::abs(unitLarge.y + diagonal) < 0.0001F);
    assert(std::abs(unitTiny.x - diagonal) < 0.0001F);
    assert(std::abs(unitTiny.y - diagonal) < 0.0001F);

    // Non-finite inputs cannot define a valid unit vector.
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    for (const Vector2& invalid : {Vector2(inf, 0.0F), Vector2(0.0F, -inf),
                                  Vector2(nan, 1.0F), Vector2(1.0F, nan)}) {
        bool invalidRejected = false;
        try { invalid.normalized(); }
        catch (const std::invalid_argument&) { invalidRejected = true; }
        assert(invalidRejected);
    }

    Entity entity("test", 1.0F, 2.0F);
    entity.velocity = Vector2(2.0F, -1.0F);
    entity.update(0.5F);
    assert(std::abs(entity.position.x - 2.0F) < 0.0001F);
    assert(std::abs(entity.position.y - 1.5F) < 0.0001F);

    bool rejected = false;
    try { entity.update(-0.1F); } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    rejected = false;
    try { entity.update(std::numeric_limits<float>::infinity()); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    rejected = false;
    try { entity.update(std::numeric_limits<float>::quiet_NaN()); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    Entity overflow("overflow", std::numeric_limits<float>::max() / 2.0F, 0.0F);
    overflow.velocity = Vector2(std::numeric_limits<float>::max() / 2.0F, 0.0F);
    rejected = false;
    try { overflow.update(2.0F); } catch (const std::overflow_error&) { rejected = true; }
    assert(rejected);
    assert(overflow.position.x == std::numeric_limits<float>::max() / 2.0F);

    // A displacement outside float can cancel with the initial position.
    Entity cancelled("cancelled displacement", -maximum, maximum);
    cancelled.velocity = Vector2(maximum, -maximum);
    cancelled.update(2.0F);
    assert(cancelled.position.x == maximum);
    assert(cancelled.position.y == -maximum);

    // Zero time must preserve the current position, even with nonzero velocity.
    Entity stationary("stationary", -5.0F, 7.0F);
    stationary.velocity = Vector2(42.0F, -100.0F);
    stationary.update(0.0F);
    assert(stationary.position.x == -5.0F);
    assert(stationary.position.y == 7.0F);

    // Invalid state must be rejected before changing either coordinate.
    Entity invalidPosition("invalid position", 2.0F, 3.0F);
    invalidPosition.position.x = std::numeric_limits<float>::quiet_NaN();
    rejected = false;
    try { invalidPosition.update(0.5F); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    assert(invalidPosition.position.y == 3.0F);

    Entity invalidVelocity("invalid velocity", 2.0F, 3.0F);
    invalidVelocity.velocity.y = std::numeric_limits<float>::infinity();
    rejected = false;
    try { invalidVelocity.update(1.0F); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    assert(invalidVelocity.position.x == 2.0F);
    assert(invalidVelocity.position.y == 3.0F);

    // If only one coordinate overflows, neither coordinate may be committed.
    Entity partialOverflow("partial overflow", 11.0F, std::numeric_limits<float>::max());
    partialOverflow.velocity = Vector2(5.0F, std::numeric_limits<float>::max());
    rejected = false;
    try { partialOverflow.update(2.0F); }
    catch (const std::overflow_error&) { rejected = true; }
    assert(rejected);
    assert(partialOverflow.position.x == 11.0F);
    assert(partialOverflow.position.y == std::numeric_limits<float>::max());

    // AABB collision is symmetric and counts touching edges as contact.
    const AABB2 playerBox(Vector2(10.0F, 10.0F), Vector2(2.0F, 3.0F));
    const AABB2 overlappingBox(Vector2(11.0F, 12.0F), Vector2(1.0F, 1.0F));
    const AABB2 touchingBox(Vector2(13.0F, 10.0F), Vector2(1.0F, 1.0F));
    const AABB2 separatedX(Vector2(13.1F, 10.0F), Vector2(1.0F, 1.0F));
    const AABB2 separatedY(Vector2(10.0F, 14.1F), Vector2(1.0F, 1.0F));
    assert(playerBox.intersects(overlappingBox));
    assert(overlappingBox.intersects(playerBox));
    assert(playerBox.intersects(touchingBox));
    assert(!playerBox.intersects(separatedX));
    assert(!playerBox.intersects(separatedY));

    // Boundary points are contained, while points beyond either axis are not.
    assert(playerBox.contains(Vector2(10.0F, 10.0F)));
    assert(playerBox.contains(Vector2(12.0F, 13.0F)));
    assert(!playerBox.contains(Vector2(12.01F, 13.0F)));
    assert(!playerBox.contains(Vector2(12.0F, 13.01F)));

    // A zero-size box is a valid point collider.
    const AABB2 pointBox(Vector2(-4.0F, 5.0F), Vector2());
    assert(pointBox.contains(Vector2(-4.0F, 5.0F)));
    assert(!pointBox.contains(Vector2(-3.999F, 5.0F)));

    // Constructor validation prevents invalid collision bounds.
    rejected = false;
    try {
        AABB2 invalidCenter(
            Vector2(std::numeric_limits<float>::quiet_NaN(), 0.0F),
            Vector2(1.0F, 1.0F));
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    rejected = false;
    try {
        AABB2 negativeExtent(Vector2(), Vector2(-1.0F, 1.0F));
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    rejected = false;
    try {
        AABB2 infiniteExtent(
            Vector2(),
            Vector2(1.0F, std::numeric_limits<float>::infinity()));
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    // Double intermediates keep extreme finite centers comparable.
    const AABB2 farPositive(
        Vector2(std::numeric_limits<float>::max(), 0.0F), Vector2());
    const AABB2 farNegative(
        Vector2(-std::numeric_limits<float>::max(), 0.0F), Vector2());
    assert(!farPositive.intersects(farNegative));

    // A fast tile can cross completely between discrete frame checks.
    const AABB2 tile(Vector2(0.0F, 0.0F), Vector2(1.0F, 1.0F));
    const AABB2 obstacle(Vector2(10.0F, 0.0F), Vector2(1.0F, 1.0F));
    const auto middle = sweptContact(tile, Vector2(20.0F, 0.0F), obstacle);
    assert(middle && std::abs(*middle - 0.4) < 1e-12);
    assert(!sweptContact(tile, Vector2(), obstacle));
    assert(!sweptContact(tile, Vector2(7.0F, 0.0F), obstacle));
    assert(!sweptContact(tile, Vector2(-20.0F, 0.0F), obstacle));
    assert(sweptContact(tile, Vector2(8.0F, 0.0F), obstacle) == 1.0);
    assert(sweptContact(obstacle, Vector2(-20.0F, 0.0F), tile) == middle);
    assert(sweptContact(obstacle, Vector2(), obstacle) == 0.0);

    // Both axes must overlap at the same instant; exact corner contact counts.
    const AABB2 corner(Vector2(10.0F, 10.0F), Vector2(1.0F, 1.0F));
    assert(!sweptContact(tile, Vector2(20.0F, 0.0F), corner));
    assert(!sweptContact(tile, Vector2(20.0F, 12.0F), corner));
    assert(sweptContact(tile, Vector2(20.0F, 20.0F), corner) == middle);

    const AABB2 originPoint(Vector2(), Vector2{});
    assert(sweptContact(originPoint, Vector2(maximum, 0.0F), farPositive) == 1.0);
    assert(!sweptContact(farNegative, Vector2(maximum, 0.0F), farPositive));

    rejected = false;
    try {
        sweptContact(tile, Vector2(std::numeric_limits<float>::infinity(), 0.0F), tile);
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    AABB2 invalidTile = tile;
    invalidTile.halfExtents.x = -1.0F;
    rejected = false;
    try { sweptContact(tile, Vector2(), invalidTile); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    // Both pieces can move through the same frame without changing their boxes.
    const auto meeting = sweptContact(tile, Vector2(6.0F, 0.0F),
                                      obstacle, Vector2(-10.0F, 0.0F));
    assert(meeting == 0.5);
    assert(sweptContact(obstacle, Vector2(-10.0F, 0.0F),
                        tile, Vector2(6.0F, 0.0F)) == meeting);
    assert(!sweptContact(tile, Vector2(20.0F, 7.0F),
                         obstacle, Vector2(20.0F, 7.0F)));
    assert(sweptContact(tile, Vector2(20.0F, 0.0F), obstacle, Vector2()) == middle);
    assert(sweptContact(tile, Vector2(-10.0F, 0.0F), tile, Vector2(10.0F, 0.0F)) == 0.0);
    assert(tile.center.x == 0.0F && obstacle.center.x == 10.0F);

    // Opposite finite float displacements can have a larger relative displacement.
    assert(sweptContact(farNegative, Vector2(maximum, 0.0F),
                        farPositive, Vector2(-maximum, 0.0F)) == 1.0);
    rejected = false;
    try {
        sweptContact(tile, Vector2(), obstacle,
                     Vector2(0.0F, std::numeric_limits<float>::quiet_NaN()));
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    // The full interval lets a toy tile highlight end when contact ends.
    const auto crossing = sweptContactWindow(tile, Vector2(20.0F, 0.0F), obstacle);
    assert(crossing && crossing->enter == *middle && std::abs(crossing->leave - 0.6) < 1e-12);
    const auto movingWindow = sweptContactWindow(tile, Vector2(6.0F, 0.0F),
                                                  obstacle, Vector2(-10.0F, 0.0F));
    assert(movingWindow && movingWindow->enter == 0.5 && movingWindow->leave == 0.75);

    const AABB2 edge(Vector2(2.0F, 0.0F), Vector2(1.0F, 1.0F));
    const auto apart = sweptContactWindow(tile, Vector2(-2.0F, 0.0F), edge);
    assert(apart && apart->enter == 0.0 && apart->leave == 0.0);
    const auto entire = sweptContactWindow(tile, Vector2(), edge);
    assert(entire && entire->enter == 0.0 && entire->leave == 1.0);
    const AABB2 cornerOnly(Vector2(6.0F, 2.0F), Vector2(1.0F, 1.0F));
    const auto instant = sweptContactWindow(tile, Vector2(8.0F, 8.0F), cornerOnly);
    assert(instant && instant->enter == 0.5 && instant->leave == 0.5);
    const auto frameEnd = sweptContactWindow(tile, Vector2(8.0F, 0.0F), obstacle);
    assert(frameEnd && frameEnd->enter == 1.0 && frameEnd->leave == 1.0);
    assert(!sweptContactWindow(tile, Vector2(7.0F, 0.0F), obstacle));

    return 0;
}
