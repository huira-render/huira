// The Lommel-Seeliger, McEwen and Hapke BSDFs, against the independent reference in
// reference/photometry.hpp. (test_bsdf_contract.cpp checks their sampling.)

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <vector>

#include "bsdf_testing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "huira/huira.hpp"
#include "reference/photometry.hpp"

using namespace huira;
using namespace huira::test;
namespace ref = reference::photometry;

namespace {

/// Light and viewer from overhead to 1.45 rad (83 degrees), on the same side, across and
/// opposite, and at zero phase.
std::vector<Angles> angle_sets()
{
    std::vector<Angles> all;
    for (double i : {0.0, 0.3, 0.7, 1.1, 1.45}) {
        for (double e : {0.0, 0.4, 0.7, 0.9, 1.2, 1.45}) {
            for (double azimuth : {0.0, 0.5, 1.5, 2.5, std::numbers::pi}) {
                all.push_back({i, e, azimuth});
            }
        }
    }
    return all;
}

/// A light 0.7 rad from the normal, and a viewer at the given phase angle from it, both
/// rounded to float, as a renderer's directions are.
struct NearOpposition {
    Vec3<float> wi;
    Vec3<float> wo;
    double i; ///< The angles of the float directions, in double
    double e;
    double phase;
};

NearOpposition near_opposition(const Interaction<RGB>& isect, double phase, double azimuth)
{
    const Vec3<float> wi = direction(isect, 0.7, 0.0);
    // Rotate wi by the phase angle about an axis perpendicular to it:
    const Vec3<double> a = glm::normalize(Vec3<double>(wi));
    Vec3<double> t1;
    Vec3<double> t2;
    {
        const Vec3<double> any =
            std::abs(a.z) < 0.9 ? Vec3<double>{0, 0, 1} : Vec3<double>{1, 0, 0};
        t1 = glm::normalize(glm::cross(a, any));
        t2 = glm::cross(a, t1);
    }
    const Vec3<double> axis = t1 * std::cos(azimuth) + t2 * std::sin(azimuth);
    const Vec3<double> b = a * std::cos(phase) + axis * std::sin(phase);
    const auto wo = Vec3<float>(glm::normalize(b));
    const Vec3<double> wi_d{wi};
    const Vec3<double> wo_d{wo};
    const double angle = std::atan2(glm::length(glm::cross(wi_d, wo_d)), glm::dot(wi_d, wo_d));
    return {wi,
            wo,
            std::acos(glm::dot(wi_d, Vec3<double>(isect.normal_s)) / glm::length(wi_d)),
            std::acos(glm::dot(wo_d, Vec3<double>(isect.normal_s)) / glm::length(wo_d)),
            angle};
}

ShadingParams<RGB> shading(RGB albedo)
{
    ShadingParams<RGB> params;
    params.albedo = albedo;
    return params;
}

bool close(double a, double b, double relative)
{
    return std::abs(a - b) <= relative * std::abs(b);
}

const RGB ALBEDO{0.9f, 0.5f, 0.1f};

/// Albedos at which McEwen's lunar-Lambert function never reflects more light than it receives
/// (it reflects up to 1.84 times the albedo), so that McEwenBSDF is the function exactly.
const RGB MCEWEN_ALBEDO{0.54f, 0.3f, 0.1f};

/// A phase function for McEwenBSDF, as a table: Phi at each phase angle, in degrees.
struct PhaseTable {
    std::vector<double> degrees;
    std::vector<double> values;

    /// Phi at a phase angle in radians, written apart from the BSDF's: a search from the start
    /// for the entries on each side, a straight line between them, and the end values beyond.
    [[nodiscard]] double operator()(double g) const
    {
        const double d = g * 180.0 / std::numbers::pi;
        if (d <= degrees.front()) {
            return values.front();
        }
        for (std::size_t k = 1; k < degrees.size(); ++k) {
            if (d <= degrees[k]) {
                const double t = (d - degrees[k - 1]) / (degrees[k] - degrees[k - 1]);
                return (1.0 - t) * values[k - 1] + t * values[k];
            }
        }
        return values.back();
    }

    [[nodiscard]] std::vector<units::Radian> angles() const
    {
        std::vector<units::Radian> all;
        for (double d : degrees) {
            all.emplace_back(units::Degree(d));
        }
        return all;
    }

    [[nodiscard]] std::vector<float> floats() const
    {
        return std::vector<float>(values.begin(), values.end());
    }
};

/// A surge toward zero phase and a fall toward 180 degrees, over the whole range of phase
/// angles, and one over part of it.
const PhaseTable SURGE{{0, 5, 20, 45, 60, 90, 120, 180}, {4.0, 3.1, 2.2, 1.5, 1.2, 0.8, 0.5, 0.1}};
const PhaseTable PARTIAL{{20, 40, 90}, {0.9, 0.5, 0.2}};

/// The radiance factor I/F = pi f cos i of a surface's green channel, seen at zero phase with
/// the light and the viewer at angle i from the normal.
double radiance_factor_at_zero_phase(const BSDF<RGB>& bsdf, double i)
{
    const Interaction<RGB> isect = surface();
    const Vec3<float> w = direction(isect, i, 0.3);
    return std::numbers::pi * bsdf.eval(w, w, isect, shading(ALBEDO))[1] * std::cos(i);
}

} // namespace

TEST_CASE("A Lommel-Seeliger surface reflects albedo / (4 pi (cos i + cos e))", "[materials][bsdf]")
{
    const LommelSeeligerBSDF<RGB> bsdf;
    const Interaction<RGB> isect = surface();
    for (const Angles& a : angle_sets()) {
        const RGB f = bsdf.eval(a.wo(isect), a.wi(isect), isect, shading(ALBEDO));
        INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth);
        for (std::size_t c = 0; c < RGB::size(); ++c) {
            CHECK(close(f[c], ref::lommel_seeliger(ALBEDO[c], a.i, a.e), 1e-5));
        }
    }
}

TEST_CASE("A Lommel-Seeliger disk at full phase is evenly bright to its limb", "[materials][bsdf]")
{
    // At zero phase (i = e), I/F = w cos i / (4 (2 cos i)) = w / 8 wherever the light falls: the
    // flat disk of dark, dusty bodies, where a Lambertian disk darkens as cos i.
    const LommelSeeligerBSDF<RGB> lommel_seeliger;
    const LambertianBSDF<RGB> lambertian;
    for (double i : {0.0, 0.5, 1.0, 1.4}) {
        INFO("i = e = " << i);
        CHECK(close(radiance_factor_at_zero_phase(lommel_seeliger, i), ALBEDO[1] / 8.0, 1e-4));
        CHECK(close(radiance_factor_at_zero_phase(lambertian, i), ALBEDO[1] * std::cos(i), 1e-4));
    }
}

TEST_CASE("A McEwen surface mixes Lambert's law with Lommel-Seeliger's in the proportion "
          "exp(-g / 60 degrees)",
          "[materials][bsdf]")
{
    // f(i, e, g) = (1 - L(g)) a / pi + L(g) LS(i, e): at fixed i and e, f is a line in L, with
    // the value a / pi at L = 0 and a value proportional to 1 / (cos i + cos e) at L = 1.
    // Through two azimuths, at phase angles g1 and g2, the line gives f at any other.
    const McEwenBSDF<RGB> bsdf;
    const Interaction<RGB> isect = surface();
    const ShadingParams<RGB> params = shading(MCEWEN_ALBEDO);
    std::vector<double> at_l1; // f at L = 1, times cos i + cos e
    for (double i : {0.3, 0.8, 1.3}) {
        for (double e : {0.2, 0.9, 1.4}) {
            const Angles a1{i, e, 0.3};
            const Angles a2{i, e, 2.8};
            const double l1 = ref::mcewen_l(ref::phase_angle(i, e, a1.azimuth));
            const double l2 = ref::mcewen_l(ref::phase_angle(i, e, a2.azimuth));
            const double f1 = bsdf.eval(a1.wo(isect), a1.wi(isect), isect, params)[1];
            const double f2 = bsdf.eval(a2.wo(isect), a2.wi(isect), isect, params)[1];
            const double slope = (f2 - f1) / (l2 - l1);
            INFO("i " << i << ", e " << e);

            for (double azimuth : {1.0, 1.7, std::numbers::pi}) {
                const Angles a{i, e, azimuth};
                const double l = ref::mcewen_l(ref::phase_angle(i, e, azimuth));
                const double f = bsdf.eval(a.wo(isect), a.wi(isect), isect, params)[1];
                INFO("azimuth " << azimuth);
                CHECK(close(f, f1 + (l - l1) * slope, 1e-4));
            }
            CHECK(close(f1 - l1 * slope, ref::lambert(MCEWEN_ALBEDO[1]), 1e-4));
            at_l1.push_back((f1 + (1.0 - l1) * slope) * (std::cos(i) + std::cos(e)));
        }
    }
    for (double value : at_l1) {
        CHECK(close(value, at_l1.front(), 1e-4));
    }
}

TEST_CASE("A McEwen surface reflects as McEwen's lunar-Lambert function", "[materials][bsdf]")
{
    // Its Lommel-Seeliger part is normalized to equal Lambert's at i = e = 0, so a disk at full
    // phase, where L = 1, has I/F = A from its center to its limb: the normal albedo.
    const McEwenBSDF<RGB> bsdf;
    const Interaction<RGB> isect = surface();
    for (const Angles& a : angle_sets()) {
        const RGB f = bsdf.eval(a.wo(isect), a.wi(isect), isect, shading(MCEWEN_ALBEDO));
        const double l = ref::mcewen_l(ref::phase_angle(a.i, a.e, a.azimuth));
        INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth);
        for (std::size_t c = 0; c < RGB::size(); ++c) {
            CHECK(close(f[c], ref::lunar_lambert(MCEWEN_ALBEDO[c], l, a.i, a.e), 1e-4));
        }
    }
    for (double i : {0.0, 0.5, 1.0, 1.4}) {
        INFO("i = e = " << i);
        CHECK(close(radiance_factor_at_zero_phase(bsdf, i), ALBEDO[1], 1e-3));
    }
}

TEST_CASE("A bright McEwen surface reflects no more light than it receives", "[materials][bsdf]")
{
    // Of the light from a direction at cosine mu, the lunar-Lambert function reflects
    // albedo * rho(mu), more than all of it at a high albedo. McEwenBSDF caps the albedo at
    // 1 / max(rho(cos i), rho(cos e)). rho is computed here independently of the BSDF, from the
    // reference function, by quadrature in rings about the direction.
    const McEwenBSDF<RGB> bsdf;
    const Interaction<RGB> isect = surface();
    std::map<double, double> rho;
    const auto rho_at = [&](double angle) {
        if (!rho.contains(angle)) {
            const Vec3<float> w = direction(isect, angle, 0.0);
            rho[angle] = integrate_sphere(
                [&](const Vec3<float>& wi) {
                    const double cos_i = glm::dot(wi, isect.normal_s);
                    if (cos_i <= 0.0) {
                        return 0.0;
                    }
                    const double phase = std::acos(std::clamp<double>(glm::dot(wi, w), -1.0, 1.0));
                    return ref::lunar_lambert(1.0, ref::mcewen_l(phase), std::acos(cos_i), angle) *
                           cos_i;
                },
                w);
        }
        return rho[angle];
    };
    CHECK(std::abs(rho_at(0.0) - 1.085) < 2e-3);
    CHECK(std::abs(rho_at(1.5707) - 1.840) < 3e-3);

    // At an albedo of 1, the BSDF is the function with the albedo capped so, to the table's
    // accuracy, and never above it:
    const ShadingParams<RGB> white = shading(RGB{1.f});
    for (const Angles& a : angle_sets()) {
        const double f = bsdf.eval(a.wo(isect), a.wi(isect), isect, white)[1];
        const double function =
            ref::lunar_lambert(1.0, ref::mcewen_l(ref::phase_angle(a.i, a.e, a.azimuth)), a.i, a.e);
        const double capped = function * std::min(1.0, 1.0 / std::max(rho_at(a.i), rho_at(a.e)));
        INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth << ": " << f
                  << ", the function capped " << capped);
        CHECK(f <= capped * (1.0 + 2e-4));
        CHECK(f >= capped * (1.0 - 3e-3));
    }

    // It reflects no more light than it receives, from overhead to the horizon, and near the
    // horizon, where the function reflects most, nearly all of it; overhead, where the function
    // reflects 1.09 of it, the caps of lower directions leave 0.89.
    for (double theta : {0.0, 0.5, 1.0, 1.4, 1.55, 1.569}) {
        const double light = reflected(bsdf, isect, white, direction(isect, theta, 0.3));
        INFO("light from " << theta << " rad: reflects " << light);
        CHECK(light <= 1.0 + 1e-3);
        if (theta >= 1.4) {
            CHECK(light >= 0.99);
        }
    }
    CHECK(std::abs(reflected(bsdf, isect, white, direction(isect, 0.0, 0.0)) - 0.889) < 0.01);
}

TEST_CASE("A McEwen surface with a phase function is the lunar-Lambert function times "
          "Phi(g) / Phi(g_ref)",
          "[materials][bsdf]")
{
    // Dark enough that the function conserves energy with the phase function too, so that the
    // BSDF is the function exactly.
    const RGB albedo{0.1f, 0.05f, 0.02f};
    const Interaction<RGB> isect = surface();
    struct Case {
        const PhaseTable* table;
        double reference; // degrees
    };
    // A reference phase angle at an entry, between two, and beyond the table:
    for (const Case& k : {Case{&SURGE, 60.0},
                          Case{&SURGE, 42.3},
                          Case{&PARTIAL, 30.0},
                          Case{&PARTIAL, 5.0},
                          Case{&PARTIAL, 150.0}}) {
        const McEwenBSDF<RGB> bsdf(
            k.table->angles(), k.table->floats(), units::Degree(k.reference));
        REQUIRE(bsdf.has_phase_function());
        const double at_reference = (*k.table)(k.reference * std::numbers::pi / 180.0);
        for (const Angles& a : angle_sets()) {
            const RGB f = bsdf.eval(a.wo(isect), a.wi(isect), isect, shading(albedo));
            const double g = ref::phase_angle(a.i, a.e, a.azimuth);
            const double factor = (*k.table)(g) / at_reference;
            INFO("reference " << k.reference << " degrees; i " << a.i << ", e " << a.e << ", g "
                              << g << ": factor " << factor);
            CHECK(close(bsdf.phase_factor(static_cast<float>(g)), factor, 1e-4));
            for (std::size_t c = 0; c < RGB::size(); ++c) {
                CHECK(close(f[c],
                            factor * ref::lunar_lambert(albedo[c], ref::mcewen_l(g), a.i, a.e),
                            2e-4));
            }
        }
    }
}

TEST_CASE("A McEwen surface's albedo is its albedo at the reference phase angle",
          "[materials][bsdf]")
{
    // A map of I/F at a standard geometry gives the albedo there: its value over the
    // lunar-Lambert function's at that geometry, 0.5613 for incidence 60, emission 0 and phase
    // 60 degrees, and 0.9037 for 30, 0 and 30. With the geometry's phase angle as the
    // reference, the surface then has the map's I/F at that geometry, whatever the phase
    // function is, and I/F changes with the phase angle as the phase function says.
    const Interaction<RGB> isect = surface();
    const Vec3<float> overhead = direction(isect, 0.0, 0.0);
    struct Standard {
        double degrees;
        double function;
    };
    for (const Standard& s : {Standard{60.0, 0.5613}, Standard{30.0, 0.9037}}) {
        const double g = s.degrees * std::numbers::pi / 180.0;
        const double function =
            std::numbers::pi * ref::lunar_lambert(1.0, ref::mcewen_l(g), g, 0.0) * std::cos(g);
        CHECK(std::abs(function - s.function) < 5e-5);

        const double map_value = 0.045; // the Moon's mean at 643 nm, at 60 degrees
        const RGB albedo{static_cast<float>(map_value / function)};
        const Vec3<float> light = direction(isect, g, 0.0);
        for (const PhaseTable* table : {&SURGE, &PARTIAL}) {
            const McEwenBSDF<RGB> bsdf(table->angles(), table->floats(), units::Degree(s.degrees));
            const double iof = std::numbers::pi *
                               bsdf.eval(overhead, light, isect, shading(albedo))[1] * std::cos(g);
            INFO("standard phase angle " << s.degrees << " degrees");
            CHECK(close(iof, map_value, 1e-4));
        }
    }

    // Seen from overhead with the light at 20 degrees, the surface with the surge is brighter
    // than one without a phase function, of the same albedo at 60 degrees, by Phi(20) / Phi(60):
    const McEwenBSDF<RGB> none;
    const McEwenBSDF<RGB> surge(SURGE.angles(), SURGE.floats(), units::Degree(60.0));
    const Vec3<float> light = direction(isect, 20.0 * std::numbers::pi / 180.0, 0.0);
    const ShadingParams<RGB> params = shading(RGB{0.08f});
    CHECK(close(surge.eval(overhead, light, isect, params)[1],
                (2.2 / 1.2) * none.eval(overhead, light, isect, params)[1],
                1e-4));
}

TEST_CASE("A McEwen surface with a constant phase function is one without", "[materials][bsdf]")
{
    const McEwenBSDF<RGB> none;
    CHECK(!none.has_phase_function());
    CHECK(none.phase_factor(0.3f) == 1.f);
    // Two entries at the ends leave the quadrature for the energy cap as it is without a phase
    // function, so the BSDF is the same to the bit, at an albedo the cap applies to as well; an
    // entry between them divides the quadrature, which the cap's table then follows to 3e-3.
    const std::vector<units::Radian> ends{units::Degree(0.0), units::Degree(180.0)};
    const McEwenBSDF<RGB> constant(ends, {2.f, 2.f}, units::Degree(30.0));
    const std::vector<units::Radian> three{
        units::Degree(0.0), units::Degree(60.0), units::Degree(180.0)};
    const McEwenBSDF<RGB> divided(three, {0.5f, 0.5f, 0.5f}, units::Degree(100.0));
    const Interaction<RGB> isect = surface();
    for (const RGB& albedo : {MCEWEN_ALBEDO, RGB{1.f}}) {
        for (const Angles& a : angle_sets()) {
            INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth);
            const RGB f = none.eval(a.wo(isect), a.wi(isect), isect, shading(albedo));
            CHECK(constant.eval(a.wo(isect), a.wi(isect), isect, shading(albedo)) == f);
            const RGB g = divided.eval(a.wo(isect), a.wi(isect), isect, shading(albedo));
            for (std::size_t c = 0; c < RGB::size(); ++c) {
                CHECK(close(g[c], f[c], 3e-3));
            }
        }
    }
}

TEST_CASE("A bright McEwen surface with a phase function reflects no more light than it receives",
          "[materials][bsdf]")
{
    // The phase function multiplies what the function reflects, by more than 3 near zero phase
    // here, so the albedo is capped by rho of the function times the phase function's factor.
    // rho is computed here independently of the BSDF, as in the test without a phase function.
    const double reference = 60.0 * std::numbers::pi / 180.0;
    const McEwenBSDF<RGB> bsdf(SURGE.angles(), SURGE.floats(), units::Radian(reference));
    const Interaction<RGB> isect = surface();
    std::map<double, double> rho;
    const auto rho_at = [&](double angle) {
        if (!rho.contains(angle)) {
            const Vec3<float> w = direction(isect, angle, 0.0);
            rho[angle] = integrate_sphere(
                [&](const Vec3<float>& wi) {
                    const double cos_i = glm::dot(wi, isect.normal_s);
                    if (cos_i <= 0.0) {
                        return 0.0;
                    }
                    const double phase = std::acos(std::clamp<double>(glm::dot(wi, w), -1.0, 1.0));
                    return SURGE(phase) / SURGE(reference) *
                           ref::lunar_lambert(1.0, ref::mcewen_l(phase), std::acos(cos_i), angle) *
                           cos_i;
                },
                w);
        }
        return rho[angle];
    };
    // More than the function's own 1.09 overhead, where much of the hemisphere is at a phase
    // angle below the reference:
    CHECK(rho_at(0.0) > 1.2);

    const ShadingParams<RGB> white = shading(RGB{1.f});
    for (const Angles& a : angle_sets()) {
        const double f = bsdf.eval(a.wo(isect), a.wi(isect), isect, white)[1];
        const double g = ref::phase_angle(a.i, a.e, a.azimuth);
        const double function =
            SURGE(g) / SURGE(reference) * ref::lunar_lambert(1.0, ref::mcewen_l(g), a.i, a.e);
        const double capped = function * std::min(1.0, 1.0 / std::max(rho_at(a.i), rho_at(a.e)));
        INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth << ": " << f
                  << ", the function capped " << capped);
        CHECK(f <= capped * (1.0 + 5e-4));
        CHECK(f >= capped * (1.0 - 4e-3));
    }
    // It reflects no more light than it receives, from overhead to the horizon. The surge is
    // about the direction the light comes from, so the integral is taken in rings about that
    // direction (reflected() takes them about its mirror image, where other BSDFs peak).
    for (double theta : {0.0, 0.5, 1.0, 1.4, 1.55, 1.569}) {
        const Vec3<float> wo = direction(isect, theta, 0.3);
        const double light = integrate_sphere(
            [&](const Vec3<float>& wi) {
                const float cos_i = glm::dot(wi, isect.normal_s);
                if (cos_i <= 0.f) {
                    return 0.0;
                }
                return static_cast<double>(bsdf.eval(wo, wi, isect, white)[1]) * cos_i;
            },
            wo);
        INFO("light from " << theta << " rad: reflects " << light);
        CHECK(light <= 1.0 + 1e-3);
        if (theta >= 1.4) {
            CHECK(light >= 0.99);
        }
    }
}

TEST_CASE("A McEwen surface's phase function is checked when the BSDF is made", "[materials][bsdf]")
{
    using Angles = std::vector<units::Radian>;
    const Angles two{units::Degree(10.0), units::Degree(90.0)};
    const units::Radian reference = units::Degree(30.0);
    CHECK_NOTHROW(McEwenBSDF<RGB>(two, {2.f, 1.f}, reference));
    // An angle for each value, and at least two:
    CHECK_THROWS(McEwenBSDF<RGB>(two, {2.f, 1.f, 0.5f}, reference));
    CHECK_THROWS(McEwenBSDF<RGB>(Angles{units::Degree(10.0)}, {2.f}, reference));
    CHECK_THROWS(McEwenBSDF<RGB>(Angles{}, {}, reference));
    // Angles from 0 to 180 degrees, increasing:
    CHECK_THROWS(
        McEwenBSDF<RGB>(Angles{units::Degree(-1.0), units::Degree(90.0)}, {2.f, 1.f}, reference));
    CHECK_THROWS(
        McEwenBSDF<RGB>(Angles{units::Degree(10.0), units::Degree(181.0)}, {2.f, 1.f}, reference));
    CHECK_THROWS(
        McEwenBSDF<RGB>(Angles{units::Degree(90.0), units::Degree(10.0)}, {2.f, 1.f}, reference));
    CHECK_THROWS(
        McEwenBSDF<RGB>(Angles{units::Degree(10.0), units::Degree(10.0)}, {2.f, 1.f}, reference));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK_THROWS(
        McEwenBSDF<RGB>(Angles{units::Degree(10.0), units::Radian(nan)}, {2.f, 1.f}, reference));
    CHECK_NOTHROW(
        McEwenBSDF<RGB>(Angles{units::Degree(0.0), units::Degree(180.0)}, {2.f, 1.f}, reference));
    // Values finite and not negative, and above 0 at the reference phase angle:
    CHECK_THROWS(McEwenBSDF<RGB>(two, {2.f, -1.f}, reference));
    CHECK_THROWS(McEwenBSDF<RGB>(two, {2.f, std::numeric_limits<float>::infinity()}, reference));
    CHECK_THROWS(McEwenBSDF<RGB>(two, {std::numeric_limits<float>::quiet_NaN(), 1.f}, reference));
    CHECK_THROWS(McEwenBSDF<RGB>(two, {1.f, 0.f}, units::Degree(120.0)));
    CHECK_NOTHROW(McEwenBSDF<RGB>(two, {1.f, 0.f}, units::Degree(20.0)));
    // A reference phase angle from 0 to 180 degrees:
    CHECK_THROWS(McEwenBSDF<RGB>(two, {2.f, 1.f}, units::Degree(-5.0)));
    CHECK_THROWS(McEwenBSDF<RGB>(two, {2.f, 1.f}, units::Degree(200.0)));
    CHECK_THROWS(McEwenBSDF<RGB>(two, {2.f, 1.f}, units::Radian(nan)));
    CHECK_NOTHROW(McEwenBSDF<RGB>(two, {2.f, 1.f}, units::Degree(180.0)));

    // as they are through the scene:
    Scene<RGB> scene;
    CHECK_THROWS(scene.new_bsdf_mcewen(two, {2.f, -1.f}, reference));
    CHECK(scene.new_bsdf_mcewen(two, {2.f, 1.f}, reference, "moon").get()->type() == "McEwenBSDF");
    CHECK(scene.new_bsdf_mcewen("plain").get()->type() == "McEwenBSDF");
}

TEST_CASE("A Lommel-Seeliger or McEwen surface reflects nothing toward a viewer below it",
          "[materials][bsdf]")
{
    const LommelSeeligerBSDF<RGB> lommel_seeliger;
    const McEwenBSDF<RGB> mcewen;
    const Interaction<RGB> isect = surface();
    const ShadingParams<RGB> params = shading(ALBEDO);
    const Vec3<float> wi = direction(isect, 0.5, 0.0);
    for (const BSDF<RGB>* bsdf : {static_cast<const BSDF<RGB>*>(&lommel_seeliger),
                                  static_cast<const BSDF<RGB>*>(&mcewen)}) {
        for (double theta : {1.6, 2.5, 3.1}) {
            const Vec3<float> wo = direction(isect, theta, 1.0);
            INFO(bsdf->type() << ", viewer at " << theta << " rad");
            CHECK(bsdf->eval(wo, wi, isect, params) == RGB{0.f});
            CHECK(bsdf->pdf(wo, wi, isect, params) == 0.f);
            CHECK(!bsdf->sample(wo, isect, params, 0.4f, 0.4f).is_valid());
        }
    }
}

TEST_CASE("A Hapke surface reflects as Hapke's model", "[materials][bsdf]")
{
    // Each channel's albedo is its own single scattering albedo, from black to one that absorbs
    // nothing, and the model is not linear in it.
    const RGB albedo{1.f, 0.6f, 0.f};
    const std::array<ref::HapkeParameters, 6> models{{
        {0.0, 0.06, 1.0, 0.3, 0.3},  // a narrow surge, scattering mostly back
        {0.0, 0.4, 0.5, -0.2, -0.6}, // a broad surge, and b < 0: the lobes swap
        {0.0, 0.01, 2.0, 0.8, 1.0},  // a sharp surge, and one strong lobe, backward
        {0.0, 0.3, 1.0, 0.5, -1.0},  // one lobe, forward
        {0.0, 0.0, 1.0, 0.0, 0.0},   // no surge (h = 0), isotropic
        {0.0, 0.2, 0.0, 0.95, 0.0},  // no surge (B0 = 0), sharp lobes both ways, equally
    }};
    const Interaction<RGB> isect = surface();
    for (const ref::HapkeParameters& m : models) {
        const HapkeBSDF<RGB> bsdf(static_cast<float>(m.h),
                                  static_cast<float>(m.b0),
                                  static_cast<float>(m.b),
                                  static_cast<float>(m.c));
        for (const Angles& a : angle_sets()) {
            const RGB f = bsdf.eval(a.wo(isect), a.wi(isect), isect, shading(albedo));
            const double phase = ref::phase_angle(a.i, a.e, a.azimuth);
            INFO("h " << m.h << ", B0 " << m.b0 << ", b " << m.b << ", c " << m.c << "; i " << a.i
                      << ", e " << a.e << ", g " << phase);
            for (std::size_t c = 0; c < RGB::size(); ++c) {
                ref::HapkeParameters channel = m;
                channel.w = albedo[c];
                const double expected = ref::hapke(channel, a.i, a.e, phase);
                CHECK(std::abs(f[c] - expected) <= 1e-4 * expected + 1e-9);
            }
        }
    }
}

TEST_CASE("Hapke's c divides the particles' scattering between a backward and a forward lobe",
          "[materials][bsdf]")
{
    // With faint particles and no surge, only single scattering is left: f = LS p(g). The
    // phase function is Hapke's (2012): (1 + c) / 2 of the Henyey-Greenstein lobe that peaks at
    // zero phase, and (1 - c) / 2 of its mirror image. The lobes are written out here, so that
    // this does not depend on the reference's reading of c.
    const double b = 0.4;
    const auto lobe = [&](double cos_g) {
        return (1.0 - b * b) / std::pow(1.0 - 2.0 * b * cos_g + b * b, 1.5);
    };
    const LommelSeeligerBSDF<RGB> lommel_seeliger;
    const Interaction<RGB> isect = surface();
    const ShadingParams<RGB> faint = shading(RGB{1e-5f});
    struct Case {
        float c;
        double backward;
        double forward;
    };
    for (const Case& k : {Case{1.f, 1.0, 0.0},
                          Case{0.f, 0.5, 0.5},
                          Case{-1.f, 0.0, 1.0},
                          Case{0.32f, 0.66, 0.34}}) {
        const HapkeBSDF<RGB> hapke(0.f, 0.f, static_cast<float>(b), k.c);
        for (const Angles& a : angle_sets()) {
            const double cos_g = std::cos(ref::phase_angle(a.i, a.e, a.azimuth));
            const double p = k.backward * lobe(cos_g) + k.forward * lobe(-cos_g);
            const double ls = lommel_seeliger.eval(a.wo(isect), a.wi(isect), isect, faint)[1];
            INFO("c " << k.c << "; i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth);
            CHECK(close(hapke.eval(a.wo(isect), a.wi(isect), isect, faint)[1], ls * p, 2e-4));
        }
    }
    // So a surface of backscattering particles (c > 0, as the Moon's) is brighter seen from the
    // light's side than from across it, and one of forward scattering particles the reverse:
    const Vec3<float> wi = direction(isect, 1.4, 0.0);
    const Vec3<float> same_side = direction(isect, 1.4, 0.2);
    const Vec3<float> across = direction(isect, 1.4, std::numbers::pi - 0.2);
    const HapkeBSDF<RGB> backward(0.f, 0.f, 0.4f, 0.5f);
    const HapkeBSDF<RGB> forward(0.f, 0.f, 0.4f, -0.5f);
    CHECK(backward.eval(same_side, wi, isect, faint)[1] >
          backward.eval(across, wi, isect, faint)[1]);
    CHECK(forward.eval(same_side, wi, isect, faint)[1] < forward.eval(across, wi, isect, faint)[1]);
}

TEST_CASE("Hapke's and McEwen's surfaces resolve phase angles near opposition", "[materials][bsdf]")
{
    // A narrow opposition surge changes over phase angles of h radians. acos of the dot product
    // of float directions cannot tell angles below 3.5e-4 rad apart (they come out as 0 or about
    // 3.5e-4), which put the surge 15% low at h = 0.001.
    const Interaction<RGB> isect = surface();
    const RGB albedo{0.9f, 0.5f, 0.1f};
    const ShadingParams<RGB> params = shading(albedo);
    const ref::HapkeParameters narrow{0.0, 0.001, 1.0, 0.3, 0.6};
    const HapkeBSDF<RGB> hapke(0.001f, 1.f, 0.3f, 0.6f);
    const McEwenBSDF<RGB> mcewen;
    for (double phase : {0.0, 1e-6, 1e-5, 3e-5, 1e-4, 3e-4, 1e-3, 3e-3}) {
        for (double azimuth : {0.0, 1.0, 2.5}) {
            const NearOpposition g = near_opposition(isect, phase, azimuth);
            INFO("phase " << phase << " rad (" << g.phase << " between the float directions), "
                          << "azimuth " << azimuth);
            const RGB h = hapke.eval(g.wo, g.wi, isect, params);
            const RGB m = mcewen.eval(g.wo, g.wi, isect, shading(MCEWEN_ALBEDO));
            for (std::size_t c = 0; c < RGB::size(); ++c) {
                ref::HapkeParameters channel = narrow;
                channel.w = albedo[c];
                CHECK(close(h[c], ref::hapke(channel, g.i, g.e, g.phase), 1e-4));
                CHECK(close(m[c],
                            ref::lunar_lambert(MCEWEN_ALBEDO[c], ref::mcewen_l(g.phase), g.i, g.e),
                            1e-5));
            }
        }
    }
}

TEST_CASE("A Hapke surface brightens by B0 p(0) times Lommel-Seeliger's law at opposition",
          "[materials][bsdf]")
{
    // Overhead, the directions are exact and the phase angle is 0.
    const Interaction<RGB> isect = surface();
    const Vec3<float> overhead = direction(isect, 0.0, 0.0);
    const ShadingParams<RGB> params = shading(ALBEDO);
    const LommelSeeligerBSDF<RGB> lommel_seeliger;
    const float ls = lommel_seeliger.eval(overhead, overhead, isect, params)[1];
    for (float b0 : {0.5f, 1.f, 2.f}) {
        for (float h : {0.01f, 0.06f, 0.4f}) {
            const HapkeBSDF<RGB> surge(h, b0, 0.3f, 0.6f);
            const HapkeBSDF<RGB> none(h, 0.f, 0.3f, 0.6f);
            const float added = surge.eval(overhead, overhead, isect, params)[1] -
                                none.eval(overhead, overhead, isect, params)[1];
            INFO("B0 " << b0 << ", h " << h);
            CHECK(close(added, ls * b0 * ref::double_henyey_greenstein(0.3, 0.6, 0.0), 1e-4));
        }
    }
    // A surge of no width adds nothing, whatever its amplitude:
    const HapkeBSDF<RGB> no_width(0.f, 2.f, 0.3f, 0.6f);
    const HapkeBSDF<RGB> none(0.f, 0.f, 0.3f, 0.6f);
    CHECK(no_width.eval(overhead, overhead, isect, params) ==
          none.eval(overhead, overhead, isect, params));
}

TEST_CASE("A Hapke surface with black particles reflects nothing, and one with isotropic, faint "
          "particles is Lommel-Seeliger's",
          "[materials][bsdf]")
{
    // With w = 0 there is nothing to scatter; as w goes to 0 with p = 1 and no surge, the H
    // functions go to 1 and only single scattering is left.
    const HapkeBSDF<RGB> hapke(0.06f, 0.f, 0.f, 0.5f);
    const LommelSeeligerBSDF<RGB> lommel_seeliger;
    const Interaction<RGB> isect = surface();
    for (const Angles& a : angle_sets()) {
        INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth);
        CHECK(hapke.eval(a.wo(isect), a.wi(isect), isect, shading(RGB{0.f})) == RGB{0.f});
        const ShadingParams<RGB> faint = shading(RGB{1e-5f});
        CHECK(close(hapke.eval(a.wo(isect), a.wi(isect), isect, faint)[1],
                    lommel_seeliger.eval(a.wo(isect), a.wi(isect), isect, faint)[1],
                    1e-4));
    }
}

TEST_CASE("A rough Hapke surface reflects as Hapke's model with his roughness correction",
          "[materials][bsdf]")
{
    // Against the reference, which writes the correction as Hapke (1984) does, in two cases by
    // which of the incidence and emission angles is larger, and takes the azimuth from the
    // angles; the BSDF has one case and takes it from the directions.
    const RGB albedo{1.f, 0.6f, 0.05f};
    const std::array<ref::HapkeParameters, 3> models{{
        {0.0, 0.07, 1.7, 0.24, 0.32}, // of the order of the Moon's
        {0.0, 0.0, 0.0, 0.0, 0.0},    // isotropic particles and no surge
        {0.0, 0.3, 1.0, -0.4, -0.5},  // a broad surge, scattering forward
    }};
    const Interaction<RGB> isect = surface();
    for (double degrees : {5.0, 23.4, 40.0}) {
        const double theta_bar = degrees * std::numbers::pi / 180.0;
        for (const ref::HapkeParameters& m : models) {
            const HapkeBSDF<RGB> bsdf(static_cast<float>(m.h),
                                      static_cast<float>(m.b0),
                                      static_cast<float>(m.b),
                                      static_cast<float>(m.c),
                                      units::Degree(degrees));
            for (const Angles& a : angle_sets()) {
                const RGB f = bsdf.eval(a.wo(isect), a.wi(isect), isect, shading(albedo));
                INFO("mean slope " << degrees << " degrees, h " << m.h << ", B0 " << m.b0 << ", b "
                                   << m.b << ", c " << m.c << "; i " << a.i << ", e " << a.e
                                   << ", azimuth " << a.azimuth);
                for (std::size_t c = 0; c < RGB::size(); ++c) {
                    ref::HapkeParameters channel = m;
                    channel.w = albedo[c];
                    const double expected =
                        ref::hapke_rough(channel, theta_bar, a.i, a.e, a.azimuth);
                    CHECK(std::abs(f[c] - expected) <= 3e-4 * expected + 1e-9);
                }
            }
        }
    }
}

TEST_CASE("A Hapke surface with no mean slope is the smooth one, and a slight slope is close to it",
          "[materials][bsdf]")
{
    const HapkeBSDF<RGB> smooth(0.06f, 1.f, 0.3f, 0.3f);
    const HapkeBSDF<RGB> none(0.06f, 1.f, 0.3f, 0.3f, units::Degree(0.0));
    const HapkeBSDF<RGB> slight(0.06f, 1.f, 0.3f, 0.3f, units::Degree(0.5));
    const Interaction<RGB> isect = surface();
    const ShadingParams<RGB> params = shading(ALBEDO);
    for (const Angles& a : angle_sets()) {
        INFO("i " << a.i << ", e " << a.e << ", azimuth " << a.azimuth);
        const RGB f = smooth.eval(a.wo(isect), a.wi(isect), isect, params);
        CHECK(none.eval(a.wo(isect), a.wi(isect), isect, params) == f);
        const RGB near = slight.eval(a.wo(isect), a.wi(isect), isect, params);
        for (std::size_t c = 0; c < RGB::size(); ++c) {
            CHECK(close(near[c], f[c], 1e-2));
        }
    }
}

TEST_CASE("Hapke's roughness casts no shadows at zero phase or under an overhead light, and "
          "darkens a surface lit from the side",
          "[materials][bsdf]")
{
    // With faint, isotropic particles and no surge, only single scattering is left:
    // f cos i = w / (4 pi) mu0_e / (mu0_e + mu_e) S.
    const double w = 1e-5;
    const ShadingParams<RGB> faint = shading(RGB{static_cast<float>(w)});
    const double degrees = 23.4; // the Moon's, in Sato et al. (2014)
    const HapkeBSDF<RGB> rough(0.f, 0.f, 0.f, 0.f, units::Degree(degrees));
    const HapkeBSDF<RGB> smooth(0.f, 0.f, 0.f, 0.f);
    const Interaction<RGB> isect = surface();

    // Seen from the light, no facet's shadow shows, and both effective cosines are the same: the
    // disk is as evenly bright as a smooth one, I/F = w / 8.
    for (double i : {0.0, 0.5, 1.0, 1.4}) {
        const Vec3<float> toward = direction(isect, i, 0.3);
        INFO("i = e = " << i);
        CHECK(close(std::numbers::pi * rough.eval(toward, toward, isect, faint)[1] * std::cos(i),
                    w / 8.0,
                    2e-4));
    }

    // Under an overhead light S = 1 and the light's effective cosine is chi, the viewer's
    // eta(e), written out here:
    const double t = std::tan(degrees * std::numbers::pi / 180.0);
    const double chi = 1.0 / std::sqrt(1.0 + std::numbers::pi * t * t);
    const auto eta = [&](double x) {
        const double q = std::cos(x) / (std::sin(x) * t);
        return chi * (std::cos(x) + std::sin(x) * t * std::exp(-q * q / std::numbers::pi) /
                                        (2.0 - std::exp(-2.0 * q / std::numbers::pi)));
    };
    const Vec3<float> overhead = direction(isect, 0.0, 0.0);
    for (double e : {0.3, 0.9, 1.3}) {
        const Vec3<float> viewer = direction(isect, e, 1.0);
        const double expected = w / (4.0 * std::numbers::pi) * chi / (chi + eta(e));
        INFO("e = " << e);
        CHECK(close(rough.eval(viewer, overhead, isect, faint)[1], expected, 2e-4));
        // and the same with the light and the viewer exchanged: the BSDF is reciprocal
        CHECK(close(rough.eval(overhead, viewer, isect, faint)[1], expected, 2e-4));
    }

    // At the geometry lunar mosaics are normalized to (light at 60 degrees, viewer overhead),
    // the Moon's roughness takes 8% off the smooth surface's brightness:
    const Vec3<float> light = direction(isect, std::numbers::pi / 3.0, 0.0);
    const double ratio = rough.eval(overhead, light, isect, faint)[1] /
                         static_cast<double>(smooth.eval(overhead, light, isect, faint)[1]);
    CHECK(std::abs(ratio - 0.9173) < 1e-3);
}

TEST_CASE("Hapke's parameters are checked when the BSDF is made", "[materials][bsdf]")
{
    constexpr float NaN = std::numeric_limits<float>::quiet_NaN();
    constexpr float INF = std::numeric_limits<float>::infinity();

    // h and B0 are finite and non-negative:
    CHECK_THROWS(HapkeBSDF<RGB>(-0.01f, 1.f, 0.3f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(NaN, 1.f, 0.3f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(INF, 1.f, 0.3f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, -1.f, 0.3f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, NaN, 0.3f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, INF, 0.3f, 0.5f));
    // b is within (-1, 1), where the lobes are finite:
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 1.f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, -1.f, 0.5f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, NaN, 0.5f));
    // c is from -1 to 1:
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, -1.1f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 1.1f));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, NaN));

    // and the limits themselves are allowed:
    CHECK_NOTHROW(HapkeBSDF<RGB>(0.f, 0.f, 0.f, 0.f));
    CHECK_NOTHROW(HapkeBSDF<RGB>(1e3f, 1e3f, 0.999f, 1.f));
    CHECK_NOTHROW(HapkeBSDF<RGB>(0.06f, 1.f, -0.999f, -1.f));

    // The mean slope angle is at least 0 and below 90 degrees, in any unit of angle:
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Degree(-1.0)));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Degree(90.0)));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Radian(2.0)));
    CHECK_THROWS(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Radian(static_cast<double>(NaN))));
    CHECK_NOTHROW(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Degree(0.0)));
    CHECK_NOTHROW(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Radian(0.4)));
    CHECK_NOTHROW(HapkeBSDF<RGB>(0.06f, 1.f, 0.3f, 0.5f, units::Degree(89.0)));

    // as they are through the scene:
    Scene<RGB> scene;
    CHECK_THROWS(scene.new_bsdf_hapke(0.06f, -1.f, 0.3f, 0.5f));
    CHECK(scene.new_bsdf_hapke(0.06f, 1.f, 0.3f, 0.5f).get()->type() == "HapkeBSDF");
    CHECK_THROWS(scene.new_bsdf_hapke(0.06f, 1.f, 0.3f, 0.5f, units::Degree(120.0)));
    CHECK(scene.new_bsdf_hapke(0.06f, 1.f, 0.3f, 0.5f, units::Degree(23.4), "moon").get()->type() ==
          "HapkeBSDF");
    CHECK(scene.new_bsdf_hapke(0.06f, 1.f, 0.3f, 0.5f, "smooth").get()->type() == "HapkeBSDF");
}
