#include <algorithm>
#include <cmath>
#include <numbers>

#include "huira/core/constants.hpp"
#include "huira/materials/sampling_utils.hpp"

namespace huira {
namespace detail {

/// What Hapke's (1984) correction for macroscopic roughness puts in place of the cosines of
/// incidence and emission, and its shadowing function S divided by the cosine of incidence
/// (which S contains, so the BSDF, the reflectance over that cosine, stays finite at grazing
/// incidence).
struct HapkeRoughness {
    double cos_i;
    double cos_o;
    double shadowing_over_cos_i;
};

/**
 * @brief Hapke's (1984) effective cosines and shadowing function for a surface whose
 * unresolved facets have a mean slope angle theta_bar.
 *
 * Hapke gives two sets of equations, for the incidence angle below the emission angle and above
 * it. They are one set with the two directions named by which is nearer the normal: with
 * E1(x) = exp(-2 / pi cot(theta_bar) cot(x)), E2(x) = exp(-1 / pi cot^2(theta_bar) cot^2(x)) and
 * chi = 1 / sqrt(1 + pi tan^2(theta_bar)),
 *
 *   the nearer's cosine   = chi (cos + sin tan(theta_bar)
 *                           (cos(psi) E2(farther) + sin^2(psi / 2) E2(nearer)) / D)
 *   the farther's cosine  = chi (cos + sin tan(theta_bar)
 *                           (E2(farther) - sin^2(psi / 2) E2(nearer)) / D)
 *   D                     = 2 - E1(farther) - (psi / pi) E1(nearer)
 *   S = (cos_oe / eta(e)) (cos_i / eta(i)) chi / (1 - f + f chi (cos / eta) of the nearer)
 *
 * where eta(x) = chi (cos x + sin x tan(theta_bar) E2(x) / (2 - E1(x))) is a direction's
 * effective cosine when the other is along the normal, and f = exp(-2 tan(psi / 2)).
 *
 * @param tan_theta_bar tan(theta_bar), above 0
 * @param cos_i, cos_o The cosines of incidence and emission, both above 0
 * @param psi The angle between the planes of incidence and emission, from 0 to pi
 */
[[nodiscard]] inline HapkeRoughness
hapke_roughness(double tan_theta_bar, double cos_i, double cos_o, double psi) noexcept
{
    constexpr double pi = std::numbers::pi;
    const double chi = 1.0 / std::sqrt(1.0 + pi * tan_theta_bar * tan_theta_bar);

    // A direction, by its cosine and sine to the normal, and its E1 and E2, which are 0 along the
    // normal, where the cotangent is infinite:
    struct Direction {
        double cos;
        double sin;
        double e1;
        double e2;
    };
    const auto direction = [&](double cosine) {
        const double sine = std::sqrt(std::max(0.0, 1.0 - cosine * cosine));
        if (sine <= 0.0) {
            return Direction{cosine, sine, 0.0, 0.0};
        }
        const double q = cosine / (sine * tan_theta_bar); // cot(theta_bar) cot(x)
        return Direction{cosine, sine, std::exp(-2.0 / pi * q), std::exp(-q * q / pi)};
    };
    const auto eta = [&](const Direction& d) {
        return chi * (d.cos + d.sin * tan_theta_bar * d.e2 / (2.0 - d.e1));
    };

    const Direction in = direction(cos_i);
    const Direction out = direction(cos_o);
    const bool incidence_nearer = cos_i >= cos_o;
    const Direction& nearer = incidence_nearer ? in : out;
    const Direction& farther = incidence_nearer ? out : in;

    const double sin_half_psi = std::sin(0.5 * psi);
    const double sin2_half_psi = sin_half_psi * sin_half_psi;
    const double denominator = 2.0 - farther.e1 - psi / pi * nearer.e1;
    const double of_nearer = (std::cos(psi) * farther.e2 + sin2_half_psi * nearer.e2) / denominator;
    const double of_farther = (farther.e2 - sin2_half_psi * nearer.e2) / denominator;

    HapkeRoughness rough{};
    rough.cos_i =
        chi * (in.cos + in.sin * tan_theta_bar * (incidence_nearer ? of_nearer : of_farther));
    rough.cos_o =
        chi * (out.cos + out.sin * tan_theta_bar * (incidence_nearer ? of_farther : of_nearer));

    // f = exp(-2 tan(psi / 2)), which is 0 across the normal (psi = pi):
    const double f = psi < pi ? std::exp(-2.0 * std::tan(0.5 * psi)) : 0.0;
    const double eta_i = eta(in);
    const double eta_o = eta(out);
    rough.shadowing_over_cos_i =
        rough.cos_o / eta_o / eta_i * chi /
        (1.0 - f + f * chi * nearer.cos / (incidence_nearer ? eta_i : eta_o));
    return rough;
}

} // namespace detail

template <IsSpectral TSpectral>
BSDFRequirements HapkeBSDF<TSpectral>::requirements() const
{
    BSDFRequirements reqs{};
    reqs.needs_albedo = true;
    reqs.needs_normal = true;
    reqs.needs_metallic = false;
    reqs.needs_roughness = false;
    return reqs;
}

template <IsSpectral TSpectral>
float HapkeBSDF<TSpectral>::phase_function_dhg(float cos_alpha) const noexcept
{
    // Double Henyey-Greenstein (DHG) phase function, as Hapke (2012) writes it: the lobe that
    // peaks at zero phase (backward, for b > 0) weighted (1 + c) / 2, and its mirror image
    // weighted (1 - c) / 2.
    auto hg = [](float g, float cos_a) {
        float g2 = g * g;
        float denom = 1.0f + g2 - 2.0f * g * cos_a;
        return (1.0f - g2) / std::pow(denom, 1.5f);
    };

    return 0.5f * (1.0f + c_) * hg(b_, cos_alpha) + 0.5f * (1.0f - c_) * hg(-b_, cos_alpha);
}

template <IsSpectral TSpectral>
float HapkeBSDF<TSpectral>::opposition_effect(float tan_half_alpha) const noexcept
{
    // Shadow-Hiding Opposition Effect (SHOE)
    // B(alpha) = B0 / (1 + (1/h) * tan(alpha/2))
    if (h_ <= 0.0f) {
        return 0.0f;
    }
    return B0_ / (1.0f + (tan_half_alpha / h_));
}

template <IsSpectral TSpectral>
TSpectral HapkeBSDF<TSpectral>::h_function(float mu, const TSpectral& omega) const noexcept
{
    // Analytical approximation of Chandrasekhar's H-function
    // H(mu) = (1 + 2*mu) / (1 + 2*mu * sqrt(1 - omega))
    TSpectral inv_omega = 1.0f - omega;
    TSpectral gamma = inv_omega.sqrt();
    return (1.0f + 2.0f * mu) / (1.0f + gamma * (2.0f * mu));
}

template <IsSpectral TSpectral>
TSpectral HapkeBSDF<TSpectral>::eval(const Vec3<float>& wo,
                                     const Vec3<float>& wi,
                                     const Interaction<TSpectral>& isect,
                                     const ShadingParams<TSpectral>& params) const
{
    const float cos_i = glm::dot(wi, isect.normal_s);
    const float cos_o = glm::dot(wo, isect.normal_s);

    if (cos_i <= 0.0f || cos_o <= 0.0f) {
        return TSpectral{0};
    }

    const TSpectral& omega = params.albedo;

    // Phase angle calculations. tan(alpha / 2) comes from the cross product, which resolves the
    // small phase angles of the opposition surge (see sampling::angle_between()):
    float cos_alpha = std::clamp(glm::dot(wi, wo), -1.0f, 1.0f);
    float tan_half_alpha = sampling::tan_half_angle_between(wi, wo);

    // Single Scattering Phase Function
    float P = phase_function_dhg(cos_alpha);

    // Opposition Effect
    float B = opposition_effect(tan_half_alpha);

    if (tan_mean_slope_ > 0.0) {
        // A rough surface (Hapke 1984): the cosines of the average facet that is lit and seen in
        // place of the surface's, and the shadowing function S.
        //   f = omega / (4 pi) * cos_ie / (cos_ie + cos_oe)
        //       * [ (1 + B) P + H(cos_ie) H(cos_oe) - 1 ] * S / cos_i
        // The angle psi between the planes of incidence and emission is the angle between the
        // directions' parts along the surface, and 0 where either is along the normal (where it
        // does not matter).
        const Vec3<double> n{isect.normal_s};
        const Vec3<double> in_plane_i = Vec3<double>{wi} - static_cast<double>(cos_i) * n;
        const Vec3<double> in_plane_o = Vec3<double>{wo} - static_cast<double>(cos_o) * n;
        const double psi = std::atan2(glm::length(glm::cross(in_plane_i, in_plane_o)),
                                      glm::dot(in_plane_i, in_plane_o));
        const detail::HapkeRoughness rough = detail::hapke_roughness(
            tan_mean_slope_, static_cast<double>(cos_i), static_cast<double>(cos_o), psi);
        if (!(rough.cos_i > 0.0) || !(rough.cos_o > 0.0)) {
            return TSpectral{0};
        }
        const auto cos_ie = static_cast<float>(rough.cos_i);
        const auto cos_oe = static_cast<float>(rough.cos_o);
        const auto geometry =
            static_cast<float>(rough.cos_i / (rough.cos_i + rough.cos_o) *
                               rough.shadowing_over_cos_i / (4.0 * std::numbers::pi));
        TSpectral multiple = h_function(cos_ie, omega) * h_function(cos_oe, omega);
        return omega * geometry * (TSpectral{(1.0f + B) * P - 1.0f} + multiple);
    }

    // Multiple Scattering (H-Functions)
    TSpectral H_i = h_function(cos_i, omega);
    TSpectral H_o = h_function(cos_o, omega);

    // Full Hapke Reflectance Formula:
    // f = (omega / (4 * pi * (cos_i + cos_o))) * [ (1 + B) * P + H(cos_i)*H(cos_o) - 1 ]

    TSpectral lommel_seeliger_base = omega / (4.0f * PI<float>() * (cos_i + cos_o));
    TSpectral bracket_term = TSpectral{(1.0f + B) * P - 1.0f} + (H_i * H_o);

    return lommel_seeliger_base * bracket_term;
}

template <IsSpectral TSpectral>
BSDFSample<TSpectral> HapkeBSDF<TSpectral>::sample(const Vec3<float>& wo,
                                                   const Interaction<TSpectral>& isect,
                                                   const ShadingParams<TSpectral>& params,
                                                   float u1,
                                                   float u2) const
{
    // Cosine-weighted hemisphere sampling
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
    result.value = f * PI<float>(); // f * cos_i / (cos_i / pi)
    result.pdf = hs.pdf;
    return result;
}

template <IsSpectral TSpectral>
float HapkeBSDF<TSpectral>::pdf(const Vec3<float>& wo,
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
