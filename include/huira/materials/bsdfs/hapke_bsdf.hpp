#pragma once

#include <cmath>
#include <numbers>
#include <string>

#include "huira/materials/bsdfs/bsdf.hpp"
#include "huira/units/units.hpp"
#include "huira/util/logger.hpp"

namespace huira {

/**
 * @brief Hapke BSDF (5-Parameter Model) for planetary regolith, with macroscopic roughness as an
 * option.
 *
 * An implementation of the classic 5-parameter Hapke photometric model,
 * widely used for rendering asteroids, moons, and dusty planetary bodies.
 * * It simulates complex particulate scattering including:
 * - Shadow-Hiding Opposition Effect (Surge in brightness at 0 phase angle)
 * - Double Henyey-Greenstein phase function (Forward/Backward scattering)
 * - Isotropic multiple scattering approximation via Chandrasekhar H-functions
 * - Macroscopic roughness (Hapke 1984), if a mean slope angle is given
 *
 * Parameters:
 * - omega: Single scattering albedo (Provided spatially via params.albedo)
 * - h:     Opposition effect width (porosity/compaction)
 * - B0:    Opposition effect amplitude
 * - b:     DHG phase function asymmetry: the shape of each lobe
 * - c:     DHG phase function partition between the backward and forward lobes, from -1 to 1
 *
 * The phase function is written as Hapke (2012) writes it, which is how most published
 * parameters are given, with g the phase angle:
 *
 * p(g) = (1 + c) / 2 * (1 - b^2) / (1 - 2 b cos g + b^2)^(3/2)
 *      + (1 - c) / 2 * (1 - b^2) / (1 + 2 b cos g + b^2)^(3/2)
 *
 * For b > 0 the first lobe scatters back toward the light and the second forward, so c = 1 is
 * all backward, c = -1 all forward, and c = 0 an equal mix. (Some sources instead give the
 * backward lobe's weight itself, from 0 to 1, which is (1 + c) / 2 in terms of this c, or write
 * the lobes in the other order, which changes the sign of c: check the source's formula.)
 *
 * **Macroscopic roughness.** With a mean slope angle theta_bar above 0, the surface is Hapke's
 * (1984) rough one: unresolved facets, tilted by theta_bar on average, that shadow one another
 * and hide one another from view. The cosines of incidence and emission are replaced by those
 * of the average facet that is both lit and seen, and the result is multiplied by a shadowing
 * function S (Hapke 1984):
 *
 * f cos_i = omega / (4 pi) * cos_ie / (cos_ie + cos_oe)
 *           * ((1 + B) p + H(cos_ie) H(cos_oe) - 1) * S(i, e, psi)
 *
 * with psi the angle between the planes of incidence and emission. It darkens the surface most
 * at large phase angles and toward the limb, and leaves it as it was at zero phase. The default,
 * theta_bar = 0, is the smooth surface of the 5-parameter model exactly.
 *
 * theta_bar stands for the relief at every scale between a particle and whatever the scene's
 * geometry resolves, so it belongs with a mesh too: published parameters are fitted with it
 * (23.4 degrees for the Moon, in Sato et al. 2014), and their other values are not the model
 * that was fitted without it.
 *
 * @tparam TSpectral The spectral type (e.g., @ref RGB, @ref Visible8)
 */
template <IsSpectral TSpectral>
class HapkeBSDF final : public BSDF<TSpectral> {
  public:
    HapkeBSDF(const HapkeBSDF&) = delete;
    HapkeBSDF& operator=(const HapkeBSDF&) = delete;
    HapkeBSDF(HapkeBSDF&&) = delete;
    HapkeBSDF& operator=(HapkeBSDF&&) = delete;

    /// @param mean_slope The mean slope angle of the surface's macroscopic roughness, theta_bar;
    /// 0, the default, is a smooth surface.
    /// @throws std::runtime_error unless h and B0 are finite and non-negative (h = 0 has no
    /// opposition effect), b is within (-1, 1), where the Henyey-Greenstein lobes are finite,
    /// c is from -1 to 1, and the mean slope angle is at least 0 and below 90 degrees.
    HapkeBSDF(float h, float B0, float b, float c, units::Radian mean_slope = units::Radian{0})
        : h_(h), B0_(B0), b_(b), c_(c), tan_mean_slope_(std::tan(mean_slope.to_si()))
    {
        if (!(h >= 0.f) || !std::isfinite(h) || !(B0 >= 0.f) || !std::isfinite(B0) ||
            !(std::abs(b) < 1.f) || !(c >= -1.f && c <= 1.f)) {
            HUIRA_THROW_ERROR("HapkeBSDF - h and B0 must be finite and non-negative, b within "
                              "(-1, 1), and c from -1 to 1: h " +
                              std::to_string(h) + ", B0 " + std::to_string(B0) + ", b " +
                              std::to_string(b) + ", c " + std::to_string(c));
        }
        const double slope = mean_slope.to_si();
        if (!(slope >= 0.0 && slope < 0.5 * std::numbers::pi)) {
            HUIRA_THROW_ERROR("HapkeBSDF - The mean slope angle must be at least 0 and below 90 "
                              "degrees: " +
                              std::to_string(slope * 180.0 / std::numbers::pi) + " degrees");
        }
    }

    [[nodiscard]] BSDFRequirements requirements() const override;

    [[nodiscard]] TSpectral eval(const Vec3<float>& wo,
                                 const Vec3<float>& wi,
                                 const Interaction<TSpectral>& isect,
                                 const ShadingParams<TSpectral>& params) const override;

    [[nodiscard]] BSDFSample<TSpectral> sample(const Vec3<float>& wo,
                                               const Interaction<TSpectral>& isect,
                                               const ShadingParams<TSpectral>& params,
                                               float u1,
                                               float u2) const override;

    [[nodiscard]] float pdf(const Vec3<float>& wo,
                            const Vec3<float>& wi,
                            const Interaction<TSpectral>& isect,
                            const ShadingParams<TSpectral>& params) const override;

    std::string type() const override { return "HapkeBSDF"; }

  private:
    float h_;
    float B0_;
    float b_;
    float c_;
    double tan_mean_slope_; ///< tan(theta_bar); 0 for a smooth surface

    [[nodiscard]] float phase_function_dhg(float cos_alpha) const noexcept;
    [[nodiscard]] float opposition_effect(float tan_half_alpha) const noexcept;
    [[nodiscard]] TSpectral h_function(float mu, const TSpectral& omega) const noexcept;
};

} // namespace huira

#include "huira_impl/materials/bsdfs/hapke_bsdf.ipp"
