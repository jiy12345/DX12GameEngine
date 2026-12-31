#include "ECS/World.h"

#include <cstdio>
#include <stdexcept>

using namespace DX12GameEngine::ECS;

namespace
{
    // Release에서도 검사를 제거하지 않습니다.
    #define CHECK(expr) do { if (!(expr)) throw std::logic_error(#expr); } while (false)

    struct Position { int x; };
    struct Velocity { int x; };
    struct Fragile
    {
        explicit Fragile(int n) : value(n)
        {
            if (n < 0) throw std::runtime_error("construction");
        }
        int value;
    };

    void TestLifetime()
    {
        static_assert(Detail::NextGeneration(UINT32_MAX - 1) == UINT32_MAX);
        static_assert(Detail::NextGeneration(UINT32_MAX) == 0);
        World world;
        CHECK(!world.IsAlive({}));
        CHECK(!world.Destroy({UINT32_MAX, 1}));
        const auto a = world.Create();
        const auto b = world.Create();
        const auto c = world.Create();
        CHECK(world.Add<Position>(a, 1));
        CHECK(world.Add<Position>(b, 2));
        CHECK(world.Add<Position>(c, 3));
        CHECK(!world.Add<Position>(c, 4));
        CHECK(world.Add<Velocity>(b, 5));
        CHECK(world.Remove<Position>(b));
        CHECK(!world.Remove<Position>(b));
        CHECK(world.TryGet<Position>(c)->x == 3);
        CHECK(world.Add<Position>(b, 6));
        CHECK(world.Destroy(b));
        CHECK(!world.Destroy(b));
        const auto next = world.Create();
        CHECK(b.index == next.index && b.generation != next.generation);
        CHECK(!world.TryGet<Position>(next) && !world.TryGet<Velocity>(next));
        CHECK(!world.Add<Position>(b, 1));
        CHECK(world.Add<Position>(next, 7));
        CHECK(!world.Remove<Position>(b) && !world.Destroy(b));
        CHECK(!world.TryGet<Position>(b) && world.TryGet<Position>(next)->x == 7);
        CHECK(world.Destroy(a));
        CHECK(world.TryGet<Position>(next)->x == 7);
    }

    void TestQuery()
    {
        World world;
        int matches = 0;
        world.Query<Position, Velocity>([&](Entity, Position&, Velocity&) { ++matches; });
        CHECK(matches == 0);
        for (int i = 0; i < 1000; ++i)
        {
            const auto id = world.Create();
            CHECK(world.Add<Position>(id, i));
            if (i % 2 == 0) CHECK(world.Add<Velocity>(id, 2));
            if (i % 3 == 0) CHECK(world.Add<bool>(id, true));
        }
        world.Query<Position, bool, Velocity>([&](Entity id, Position& p, bool& enabled, Velocity& v)
        {
            CHECK(enabled && p.x % 6 == 0);
            CHECK(id.index == static_cast<uint32_t>(p.x));
            p.x += v.x;
            ++matches;
        });
        CHECK(matches == 167);

        int count = 0;
        world.Query<Position>([&](Entity id, const Position& p)
        {
            const int i = static_cast<int>(id.index);
            CHECK(p.x == i + (i % 6 == 0 ? 2 : 0));
            ++count;
        });
        CHECK(count == 1000);
    }

    struct Reentrant
    {
        Reentrant(World& world, Entity id)
        {
            CHECK(!world.TryGet<Fragile>(id));
            world.Query<Fragile>([](Entity, Fragile&) { CHECK(false); });
            CHECK(!world.Destroy(id));
        }
    };

    void TestRecovery()
    {
        World world;
        const auto a = world.Create();
        const auto b = world.Create();
        CHECK(world.Add<Fragile>(a, 5));
        try
        {
            world.Add<Fragile>(b, -1);
            CHECK(false);
        }
        catch (const std::runtime_error&) {}
        CHECK(!world.TryGet<Fragile>(b));
        CHECK(world.TryGet<Fragile>(a)->value == 5);
        CHECK(world.Add<Fragile>(b, 2));
        CHECK(world.Add<Reentrant>(a, world, a));
        CHECK(world.TryGet<Fragile>(a)->value == 5);
        int nested = 0;
        try
        {
            world.Query<Fragile>([&](Entity id, Fragile&)
            {
                world.Query<Fragile>([&](Entity, Fragile&) { ++nested; });
                CHECK(!world.IsAlive(world.Create()));
                CHECK(!world.Destroy(id));
                CHECK(!world.Add<Position>(id, 1));
                CHECK(!world.Remove<Fragile>(id));
                throw std::runtime_error("callback");
            });
            CHECK(false);
        }
        catch (const std::runtime_error&) {}
        CHECK(nested == 2);
        CHECK(world.Destroy(a) && world.Destroy(b));
        world.Query<Fragile>([](Entity, Fragile&) { CHECK(false); });
    }
}

int main()
{
    try
    {
        TestLifetime();
        TestQuery();
        TestRecovery();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "ECS test failed: %s\n", error.what());
        return 1;
    }
}
