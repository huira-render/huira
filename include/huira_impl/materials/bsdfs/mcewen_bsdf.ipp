#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <memory>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "huira/core/constants.hpp"
#include "huira/materials/sampling_utils.hpp"
#include "huira/util/logger.hpp"

namespace huira {
namespace detail {

/**
 * @brief McEwen's lunar-Lambert function per unit albedo, as a BSDF: (1 - beta) / pi +
 * 2 beta / (pi (cos_i + cos_o)), with beta = exp(-phase / 60 degrees). Its Lommel-Seeliger part
 * is normalized, as McEwen's is, to equal Lambert's at i = e = 0.
 */
template <std::floating_point T>
[[nodiscard]] T mcewen_reflectance(T phase, T cos_i, T cos_o) noexcept
{
    // 60 degrees = pi / 3 radians, so division by (pi / 3) is multiplication by (3 / pi)
    const T beta = std::exp(-phase * (T{3} * std::numbers::inv_pi_v<T>));
    const T lambert = std::numbers::inv_pi_v<T>;
    const T lommel_seeliger = T{2} * std::numbers::inv_pi_v<T> / (cos_i + cos_o);
    return (T{1} - beta) * lambert + beta * lommel_seeliger;
}

/**
 * @brief The light McEwen's lunar-Lambert function reflects per unit albedo, of the light from a
 * direction at cosine mu to the normal (or toward it: the function is reciprocal): rho(mu), the
 * integral of mcewen_reflectance() cos_i over the hemisphere. It is 1.09 overhead and 1.84 at the
 * horizon.
 *
 * Built once, from mcewen_reflectance() itself, in about 3 ms: at nodes evenly spaced in sqrt(mu),
 * by Gauss-Legendre quadrature in polar coordinates about the direction (in which beta, a
 * function of the angle from it, is smooth), over only the azimuths above the surface. The nodes
 * are raised so that interpolating them linearly is above rho at the middle of every cell, then
 * by 1e-3 more, which covers the quadrature's error: the table is never below rho, and at most
 * 2e-3 above it.
 *
 * instance() is the function's own rho, which every McEwenBSDF without a phase function shares.
 * One with a phase function has a table of its own, of the function times the phase function's
 * factor: built the same way, with the quadrature over the angle from the direction (the phase
 * angle) done piece by piece between the phase function's entries, where its slope changes. That
 * takes under 1 ms per entry (0.13 s for a table at every degree).
 */
class McEwenDirectionalAlbedo {
  public:
    [[nodiscard]] static const McEwenDirectionalAlbedo& instance() noexcept
    {
        static const McEwenDirectionalAlbedo table;
        return table;
    }

    /**
     * @brief rho of the function times a factor of the phase angle.
     *
     * @param factor What multiplies the function at a phase angle, in radians: a callable taking
     *        and returning a double, smooth between the breakpoints.
     * @param breakpoints The phase angles within (0, pi) where the factor is not smooth,
     *        increasing.
     */
    template <typename Factor>
    McEwenDirectionalAlbedo(const Factor& factor, const std::vector<double>& breakpoints)
    {
        std::vector<double> bounds;
        bounds.reserve(breakpoints.size() + 2);
        bounds.push_back(0.0);
        bounds.insert(bounds.end(), breakpoints.begin(), breakpoints.end());
        bounds.push_back(std::numbers::pi);
        build_(factor, bounds.data(), bounds.size());
    }

    /// rho at the given cosine to the normal, never below the function's.
    [[nodiscard]] float operator()(float mu) const noexcept
    {
        const float x = std::sqrt(std::clamp(mu, 0.0f, 1.0f)) * static_cast<float>(CELLS);
        const std::size_t i = std::min(static_cast<std::size_t>(x), CELLS - 1);
        const float t = x - static_cast<float>(i);
        return values_[i] + t * (values_[i + 1] - values_[i]);
    }

    /// The largest value of the table.
    [[nodiscard]] float max() const noexcept { return max_; }

  private:
    static constexpr std::size_t CELLS = 64;
    static constexpr std::size_t POINTS = 64; // Gauss-Legendre points per dimension, at most

    /// The points for a piece of the quadrature over the phase angle: POINTS for the whole of it,
    /// and for a part in proportion to its length, half as densely again, and at least 8.
    static constexpr std::size_t MIN_PIECE_POINTS = 8;

    McEwenDirectionalAlbedo() noexcept
    {
        const std::array<double, 2> whole{0.0, std::numbers::pi};
        build_([](double) { return 1.0; }, whole.data(), whole.size());
    }

    /// Gauss-Legendre nodes and weights on [-1, 1], for up to POINTS points.
    struct Rule {
        std::array<double, POINTS> x{};
        std::array<double, POINTS> w{};
        std::size_t points = 0;
    };

    static Rule gauss_legendre_(std::size_t points) noexcept
    {
        Rule rule;
        rule.points = points;
        constexpr double pi = std::numbers::pi;
        const auto n = static_cast<double>(points);
        for (std::size_t i = 0; i < points; ++i) {
            double z = std::cos(pi * (static_cast<double>(i) + 0.75) / (n + 0.5));
            double derivative = 1.0;
            for (int iteration = 0; iteration < 100; ++iteration) {
                double p0 = 1.0;
                double p1 = z;
                for (std::size_t k = 2; k <= points; ++k) {
                    const auto kd = static_cast<double>(k);
                    const double p2 = ((2.0 * kd - 1.0) * z * p1 - (kd - 1.0) * p0) / kd;
                    p0 = p1;
                    p1 = p2;
                }
                derivative = n * (z * p1 - p0) / (z * z - 1.0);
                const double step = p1 / derivative;
                z -= step;
                if (std::abs(step) < 1e-15) {
                    break;
                }
            }
            rule.x[i] = z;
            rule.w[i] = 2.0 / ((1.0 - z * z) * derivative * derivative);
        }
        return rule;
    }

    /// Builds the table for the function times factor(phase angle), with the quadrature over the
    /// phase angle done in the pieces between the given bounds, from 0 to pi.
    template <typename Factor>
    void build_(const Factor& factor, const double* bounds, std::size_t bound_count)
    {
        constexpr double pi = std::numbers::pi;
        const Rule full = gauss_legendre_(POINTS);

        // Each piece of the phase angle has a Gauss-Legendre rule of its own, by its length. One
        // piece, the whole of it, has the full rule.
        const auto piece_points = [&](std::size_t piece) {
            if (bound_count == 2) {
                return POINTS;
            }
            const double share =
                1.5 * static_cast<double>(POINTS) * (bounds[piece + 1] - bounds[piece]) / pi;
            return std::clamp(static_cast<std::size_t>(std::ceil(share)), MIN_PIECE_POINTS, POINTS);
        };
        std::array<Rule, POINTS + 1> rules{}; // by number of points; made where one is needed
        rules[POINTS] = full;
        for (std::size_t piece = 0; piece + 1 < bound_count; ++piece) {
            const std::size_t count = piece_points(piece);
            if (rules[count].points == 0) {
                rules[count] = gauss_legendre_(count);
            }
        }

        // rho at cosine mu, over directions at angle a from the direction (the phase angle) and
        // azimuth p about it, from the plane of the normal: cos_i = mu cos a + s sin a cos p, with
        // s = sqrt(1 - mu^2), above the surface for |p| < p_max(a).
        const auto rho = [&](double mu) {
            const double s = std::sqrt(std::max(0.0, 1.0 - mu * mu));
            double total = 0.0;
            for (std::size_t piece = 0; piece + 1 < bound_count; ++piece) {
                const double a0 = bounds[piece];
                const double half = 0.5 * (bounds[piece + 1] - a0);
                const Rule& rule = rules[piece_points(piece)];
                for (std::size_t k = 0; k < rule.points; ++k) {
                    const double a = a0 + half * (rule.x[k] + 1.0);
                    const double cos_a = std::cos(a);
                    const double sin_a = std::sin(a);
                    double p_max = 0.0;
                    if (s * sin_a > 0.0) {
                        p_max = std::acos(std::clamp(-mu * cos_a / (s * sin_a), -1.0, 1.0));
                    } else {
                        p_max = mu * cos_a > 0.0 ? pi : 0.0;
                    }
                    double inner = 0.0;
                    for (std::size_t m = 0; m < POINTS; ++m) {
                        const double cos_i = mu * cos_a + s * sin_a * std::cos(p_max * full.x[m]);
                        if (cos_i > 0.0) {
                            inner += full.w[m] * mcewen_reflectance(a, cos_i, mu) * cos_i;
                        }
                    }
                    total += half * rule.w[k] * factor(a) * sin_a * p_max * inner;
                }
            }
            return total;
        };

        std::array<double, CELLS + 1> node{};
        for (std::size_t i = 0; i <= CELLS; ++i) {
            const double xi = static_cast<double>(i) / static_cast<double>(CELLS);
            node[i] = rho(xi * xi);
        }
        std::array<double, CELLS + 1> raise{};
        for (std::size_t i = 0; i < CELLS; ++i) {
            const double middle = (static_cast<double>(i) + 0.5) / static_cast<double>(CELLS);
            const double shortfall =
                std::max(0.0, rho(middle * middle) - 0.5 * (node[i] + node[i + 1]));
            raise[i] = std::max(raise[i], shortfall);
            raise[i + 1] = std::max(raise[i + 1], shortfall);
        }
        for (std::size_t i = 0; i <= CELLS; ++i) {
            values_[i] = static_cast<float>(node[i] + raise[i] + 1e-3);
            max_ = std::max(max_, values_[i]);
        }
    }

    std::array<float, CELLS + 1> values_{};
    float max_ = 0.0f;
};

} // namespace detail

template <IsSpectral TSpectral>
McEwenBSDF<TSpectral>::McEwenBSDF() noexcept
{
    // Build the table now, while the scene is set up, rather than at the first eval():
    (void)detail::McEwenDirectionalAlbedo::instance();
}

/**
 * @brief A McEwen BSDF whose albedo follows a phase function: the surface's albedo at phase
 * angle g is the material's times Phi(g) / Phi(reference_phase). See the class.
 *
 * @param phase_angles The table's phase angles, increasing, from 0 to 180 degrees; at least two.
 * @param phase_function Phi at each angle: finite and not negative, in any unit, since only its
 *        ratios are used. Between entries it is interpolated linearly; below the first angle
 *        and above the last it is the first and the last value.
 * @param reference_phase The phase angle at which the material's albedo is the surface's, from
 *        0 to 180 degrees. Phi must be above 0 there.
 * @throws std::runtime_error if the table or the reference phase angle is not as above.
 */
template <IsSpectral TSpectral>
McEwenBSDF<TSpectral>::McEwenBSDF(const std::vector<units::Radian>& phase_angles,
                                  const std::vector<float>& phase_function,
                                  units::Radian reference_phase)
{
    constexpr double pi = std::numbers::pi;
    if (phase_angles.size() != phase_function.size() || phase_angles.size() < 2) {
        HUIRA_THROW_ERROR("McEwenBSDF - A phase function needs at least two phase angles, and a "
                          "value for each: " +
                          std::to_string(phase_angles.size()) + " angle(s) and " +
                          std::to_string(phase_function.size()) + " value(s)");
    }
    std::vector<float> angles(phase_angles.size());
    for (std::size_t i = 0; i < phase_angles.size(); ++i) {
        const double angle = phase_angles[i].to_si();
        // A float holds pi as slightly more than pi, so the upper limit is on the float:
        angles[i] = static_cast<float>(angle);
        if (!(angle >= 0.0) || !(angles[i] <= static_cast<float>(pi)) ||
            (i > 0 && !(angles[i] > angles[i - 1]))) {
            HUIRA_THROW_ERROR("McEwenBSDF - The phase function's angles must be from 0 to 180 "
                              "degrees and increasing: entry " +
                              std::to_string(i) + " is " + std::to_string(angle * 180.0 / pi) +
                              " degrees");
        }
        if (!(phase_function[i] >= 0.f) || !std::isfinite(phase_function[i])) {
            HUIRA_THROW_ERROR("McEwenBSDF - The phase function's values must be finite and not "
                              "negative: entry " +
                              std::to_string(i) + " is " + std::to_string(phase_function[i]));
        }
    }
    const double reference = reference_phase.to_si();
    if (!(reference >= 0.0 && static_cast<float>(reference) <= static_cast<float>(pi))) {
        HUIRA_THROW_ERROR("McEwenBSDF - The reference phase angle must be from 0 to 180 "
                          "degrees: " +
                          std::to_string(reference * 180.0 / pi) + " degrees");
    }

    // The table holds Phi itself until its value at the reference phase angle is known:
    phase_angles_ = std::move(angles);
    phase_factors_ = phase_function;
    const float at_reference = phase_factor(static_cast<float>(reference));
    if (!(at_reference > 0.f)) {
        phase_angles_.clear();
        phase_factors_.clear();
        HUIRA_THROW_ERROR("McEwenBSDF - The phase function must be above 0 at the reference phase "
                          "angle, " +
                          std::to_string(reference * 180.0 / pi) + " degrees");
    }
    for (float& factor : phase_factors_) {
        factor /= at_reference;
    }

    // rho of the function with the phase function, for the energy cap. The quadrature is done in
    // the pieces between the table's angles, where the factor's slope changes.
    std::vector<double> breakpoints;
    for (float angle : phase_angles_) {
        const auto a = static_cast<double>(angle);
        if (a > 0.0 && a < pi) {
            breakpoints.push_back(a);
        }
    }
    directional_albedo_ = std::make_shared<const detail::McEwenDirectionalAlbedo>(
        [this](double phase) {
            return static_cast<double>(phase_factor(static_cast<float>(phase)));
        },
        breakpoints);
}

/**
 * @brief What the phase function multiplies the albedo by at a phase angle: Phi(phase) /
 * Phi(reference phase), and 1 without a phase function.
 *
 * @param phase The phase angle, in radians.
 */
template <IsSpectral TSpectral>
float McEwenBSDF<TSpectral>::phase_factor(float phase) const noexcept
{
    if (phase_angles_.empty()) {
        return 1.0f;
    }
    if (!(phase > phase_angles_.front())) {
        return phase_factors_.front();
    }
    if (!(phase < phase_angles_.back())) {
        return phase_factors_.back();
    }
    // The first angle above the phase angle; the one before it is at or below it.
    const auto above = std::upper_bound(phase_angles_.begin(), phase_angles_.end(), phase);
    const auto i = static_cast<std::size_t>(above - phase_angles_.begin());
    const float t = (phase - phase_angles_[i - 1]) / (phase_angles_[i] - phase_angles_[i - 1]);
    return phase_factors_[i - 1] + t * (phase_factors_[i] - phase_factors_[i - 1]);
}

template <IsSpectral TSpectral>
BSDFRequirements McEwenBSDF<TSpectral>::requirements() const
{
    BSDFRequirements reqs{};
    reqs.needs_albedo = true;
    reqs.needs_normal = true;
    reqs.needs_metallic = false;
    reqs.needs_roughness = false;
    return reqs;
}

template <IsSpectral TSpectral>
TSpectral McEwenBSDF<TSpectral>::eval(const Vec3<float>& wo,
                                      const Vec3<float>& wi,
                                      const Interaction<TSpectral>& isect,
                                      const ShadingParams<TSpectral>& params) const
{
    const float cos_i = glm::dot(wi, isect.normal_s);
    const float cos_o = glm::dot(wo, isect.normal_s);

    if (cos_i <= 0.0f || cos_o <= 0.0f) {
        return TSpectral{0};
    }

    // Phase angle (angle between incoming and outgoing light directions), resolved near 0 (see
    // sampling::angle_between()):
    const float phase = sampling::angle_between(wi, wo);
    const float reflectance = detail::mcewen_reflectance(phase, cos_i, cos_o) * phase_factor(phase);

    // The lunar-Lambert function, a fit of I/F, reflects albedo * rho(mu) of the light from a
    // direction at cosine mu, which is more than all of it at a high albedo: up to 1.84 times
    // the albedo. Where it would, cap the albedo, for this pair of directions, at
    // 1 / max(rho(cos_i), rho(cos_o)), so that it reflects no more than all the light from
    // either. That keeps the BSDF reciprocal and continuous, and leaves the function as it is
    // wherever it conserves energy: always at an albedo up to 1 / 1.84. (With a phase function,
    // rho is that of the function times its factor, and the limit 1 / rho's largest value.)
    const auto& rho = directional_albedo_ != nullptr ? *directional_albedo_
                                                     : detail::McEwenDirectionalAlbedo::instance();
    if (params.albedo.max() * rho.max() <= 1.0f) {
        return params.albedo * reflectance;
    }
    const float cap = 1.0f / std::max(rho(cos_i), rho(cos_o));
    TSpectral albedo = params.albedo;
    for (std::size_t c = 0; c < TSpectral::size(); ++c) {
        albedo[c] = std::min(albedo[c], cap);
    }
    return albedo * reflectance;
}

template <IsSpectral TSpectral>
BSDFSample<TSpectral> McEwenBSDF<TSpectral>::sample(const Vec3<float>& wo,
                                                    const Interaction<TSpectral>& isect,
                                                    const ShadingParams<TSpectral>& params,
                                                    float u1,
                                                    float u2) const
{
    auto hs = sampling::cosine_hemisphere(u1, u2);
    const Vec3<float> wi =
        sampling::local_to_world(hs.direction, isect.tangent, isect.bitangent, isect.normal_s);

    const float cos_i = glm::dot(wi, isect.normal_s);
    const float cos_o = glm::dot(wo, isect.normal_s);

    if (cos_i <= 0.0f || cos_o <= 0.0f) {
        BSDFSample<TSpectral> result{};
        result.wi = wi;
        result.value = TSpectral{0};
        result.pdf = 0.f;
        return result;
    }

    TSpectral f = this->eval(wo, wi, isect, params);

    BSDFSample<TSpectral> result{};
    result.wi = wi;
    result.value = f * PI<float>();
    result.pdf = hs.pdf;
    return result;
}

template <IsSpectral TSpectral>
float McEwenBSDF<TSpectral>::pdf(const Vec3<float>& wo,
                                 const Vec3<float>& wi,
                                 const Interaction<TSpectral>& isect,
                                 const ShadingParams<TSpectral>& params) const
{
    (void)params;

    const float cos_i = glm::dot(wi, isect.normal_s);
    const float cos_o = glm::dot(wo, isect.normal_s);

    if (cos_i <= 0.0f || cos_o <= 0.0f) {
        return 0.0f;
    }

    return cos_i * INV_PI<float>();
}
} // namespace huira
