#include <doctest/doctest.h>

#include <lumenika/math/Vec3.h>

using namespace lmnk::math;

TEST_SUITE("Vec3")
{
    TEST_CASE("vec3len returns Euclidean length")
    {
        const float v[3] = { 3.0f, 4.0f, 12.0f };
        CHECK(vec3len(v) == doctest::Approx(13.0f));
    }

    TEST_CASE("vec3dot returns scalar product")
    {
        const float a[3] = { 1.0f, 2.0f, 3.0f };
        const float b[3] = { 4.0f, -5.0f, 6.0f };
        CHECK(vec3dot(a, b) == doctest::Approx(12.0f));
    }

    TEST_CASE("vec3cross follows right-handed orientation")
    {
        const float x[3] = { 1.0f, 0.0f, 0.0f };
        const float y[3] = { 0.0f, 1.0f, 0.0f };
        const auto z = vec3cross(x, y);

        CHECK(z[0] == doctest::Approx(0.0f));
        CHECK(z[1] == doctest::Approx(0.0f));
        CHECK(z[2] == doctest::Approx(1.0f));
    }

    TEST_CASE("vec3cross is anti-commutative")
    {
        const float x[3] = { 1.0f, 0.0f, 0.0f };
        const float y[3] = { 0.0f, 1.0f, 0.0f };
        const auto xy = vec3cross(x, y);
        const auto yx = vec3cross(y, x);

        CHECK(xy[0] == doctest::Approx(-yx[0]));
        CHECK(xy[1] == doctest::Approx(-yx[1]));
        CHECK(xy[2] == doctest::Approx(-yx[2]));
    }

    TEST_CASE("vec3normalize returns unit vector")
    {
        const float v[3] = { 0.0f, 3.0f, 4.0f };
        const auto n = vec3normalize(v);

        CHECK(n[0] == doctest::Approx(0.0f));
        CHECK(n[1] == doctest::Approx(0.6f));
        CHECK(n[2] == doctest::Approx(0.8f));
        CHECK(vec3len(n.data()) == doctest::Approx(1.0f));
    }

    TEST_CASE("vec3dot of vector with itself equals squared length")
    {
        const float v[3] = { -2.0f, 3.0f, 6.0f };
        const float l = vec3len(v);
        CHECK(vec3dot(v, v) == doctest::Approx(l * l));
    }

    TEST_CASE("vec3normalize leaves unit vector unchanged")
    {
        const float v[3] = { 0.0f, 0.0f, 1.0f };
        const auto n = vec3normalize(v);

        CHECK(n[0] == doctest::Approx(0.0f));
        CHECK(n[1] == doctest::Approx(0.0f));
        CHECK(n[2] == doctest::Approx(1.0f));
    }

    TEST_CASE("vec3normalize of zero vector returns zero vector")
    {
        const float zero[3] = { 0.0f, 0.0f, 0.0f };
        const auto n = vec3normalize(zero);

        CHECK(n[0] == doctest::Approx(0.0f));
        CHECK(n[1] == doctest::Approx(0.0f));
        CHECK(n[2] == doctest::Approx(0.0f));
    }

    TEST_CASE("vec3sub returns component-wise difference")
    {
        const float a[3] = { 5.0f, 1.0f, -2.0f };
        const float b[3] = { 2.0f, -3.0f, 4.0f };
        const auto d = vec3sub(a, b);

        CHECK(d[0] == doctest::Approx(3.0f));
        CHECK(d[1] == doctest::Approx(4.0f));
        CHECK(d[2] == doctest::Approx(-6.0f));
    }

    TEST_CASE("vec3len of zero vector is zero")
    {
        const float zero[3] = { 0.0f, 0.0f, 0.0f };
        CHECK(vec3len(zero) == doctest::Approx(0.0f));
    }

    TEST_CASE("operator- matches vec3sub")
    {
        const Vec3 a{ 5.0f, 1.0f, -2.0f };
        const Vec3 b{ 2.0f, -3.0f, 4.0f };
        const Vec3 d = a - b;

        CHECK(d.x == doctest::Approx(3.0f));
        CHECK(d.y == doctest::Approx(4.0f));
        CHECK(d.z == doctest::Approx(-6.0f));
    }

    TEST_CASE("operator+ returns component-wise sum")
    {
        const Vec3 a{ 1.0f, 2.0f, 3.0f };
        const Vec3 b{ 4.0f, -1.0f, 0.5f };
        const Vec3 s = a + b;

        CHECK(s.x == doctest::Approx(5.0f));
        CHECK(s.y == doctest::Approx(1.0f));
        CHECK(s.z == doctest::Approx(3.5f));
    }

    TEST_CASE("operator* scales a vector, commutative with scalar on either side")
    {
        const Vec3 v{ 1.0f, -2.0f, 3.0f };

        const Vec3 r1 = v * 2.0f;
        CHECK(r1.x == doctest::Approx(2.0f));
        CHECK(r1.y == doctest::Approx(-4.0f));
        CHECK(r1.z == doctest::Approx(6.0f));

        const Vec3 r2 = 2.0f * v;
        CHECK(r2 == r1);
    }

    TEST_CASE("operator== compares components exactly")
    {
        const Vec3 a{ 1.0f, 2.0f, 3.0f };
        const Vec3 b{ 1.0f, 2.0f, 3.0f };
        const Vec3 c{ 1.0f, 2.0f, 3.5f };

        CHECK(a == b);
        CHECK_FALSE(a == c);
    }
}
