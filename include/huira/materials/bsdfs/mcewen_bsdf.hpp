#pragma once

#include <memory>
#include <string>
#include <vector>

#include "huira/materials/bsdfs/bsdf.hpp"
#include "huira/units/units.hpp"

namespace huira {
namespace detail {
class McEwenDirectionalAlbedo;
} // namespace detail

/**
 * @brief McEwen BSDF for photometric planetary surface rendering.
 *
 * An empirically derived reflectance model by Alfred S. McEwen (1991) that blends
 * Lambertian and Lommel-Seeliger scattering based on the phase angle (the angle
 * between the incident light and the observer).
 *
 * It effectively captures the photometric properties of rough, dusty planetary
 * surfaces like the Moon. The mixing fraction beta is calculated as exp(-alpha / alpha_0),
 * where alpha is the phase angle and alpha_0 is a 60-degree falloff constant.
 *
 * f(wo, wi) = albedo / pi * ((1 - beta) + 2 beta / (cos_i + cos_o))
 *
 * which is McEwen's lunar-Lambert function, I/F = albedo (2 beta cos_i / (cos_i + cos_o) +
 * (1 - beta) cos_i). Its Lommel-Seeliger part is normalized to equal Lambert's where the light
 * and the viewer are both overhead, so that the albedo is the normal albedo whatever beta is.
 *
 * **The phase function.** beta sets how the light is spread over a disk, not how bright the disk
 * is: in McEwen's function the albedo is itself a function of the phase angle, and a regolith
 * brightens toward zero phase much faster than the change of beta gives. Without a phase
 * function, the default, the albedo is the same at every phase angle, which is right only for
 * a scene seen at one phase angle, with the albedo that the surface has at that angle. With
 * one, given as a table of phase angles and values Phi and a reference phase angle g_ref,
 *
 * f(wo, wi) = albedo * Phi(g) / Phi(g_ref) / pi * ((1 - beta) + 2 beta / (cos_i + cos_o))
 *
 * so the albedo is the surface's at the reference phase angle, and the BSDF carries it to the
 * others. Phi is interpolated linearly between the table's entries, and beyond them is the
 * nearest entry's value; only its ratios matter, so it can be in any unit. For a map of I/F
 * at a standard geometry (i_0, e_0, g_0), as global mosaics are, the reference phase angle is
 * g_0 and the albedo is the map's value divided by 2 beta cos i_0 / (cos i_0 + cos e_0) +
 * (1 - beta) cos i_0, with beta = exp(-g_0 / 60 degrees): 0.5613 for (60, 0, 60) degrees and
 * 0.9037 for (30, 0, 30).
 *
 * The lunar-Lambert function is a fit of I/F, not a physical model, and does not conserve
 * energy: of the light from a direction at cosine mu to the normal, it reflects albedo * rho(mu),
 * where rho rises from 1.09 overhead to 1.84 at the horizon. So that the BSDF never reflects
 * more light than it receives, the albedo is capped, for each pair of directions, at
 * 1 / max(rho(cos_i), rho(cos_o)). At an albedo up to 1 / 1.84 = 0.54 the cap is never reached,
 * and the BSDF is the lunar-Lambert function exactly; above it, the cap applies only where one
 * of the directions is low enough. The BSDF stays reciprocal and continuous. (At an albedo of 1,
 * it reflects 0.89 of the light from overhead, where the function reflects 1.09, and all of the
 * light from near the horizon, where the function reflects up to 1.84.) With a phase function,
 * rho is that of the function times Phi(g) / Phi(g_ref), computed when the BSDF is made, so
 * the cap is reached at a lower albedo where the phase function is above its reference value
 * over much of the hemisphere.
 *
 * @tparam TSpectral The spectral type (e.g., @ref RGB, @ref Visible8)
 */
template <IsSpectral TSpectral>
class McEwenBSDF final : public BSDF<TSpectral> {
  public:
    McEwenBSDF(const McEwenBSDF&) = delete;
    McEwenBSDF& operator=(const McEwenBSDF&) = delete;
    McEwenBSDF(McEwenBSDF&&) = delete;
    McEwenBSDF& operator=(McEwenBSDF&&) = delete;

    McEwenBSDF() noexcept;
    McEwenBSDF(const std::vector<units::Radian>& phase_angles,
               const std::vector<float>& phase_function,
               units::Radian reference_phase);

    /// Whether the BSDF was made with a phase function.
    [[nodiscard]] bool has_phase_function() const noexcept { return !phase_angles_.empty(); }

    [[nodiscard]] float phase_factor(float phase) const noexcept;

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

    std::string type() const override { return "McEwenBSDF"; }

  private:
    /// The phase function's table: its angles, in radians and increasing, and at each its value
    /// over the value at the reference phase angle. Empty without a phase function.
    std::vector<float> phase_angles_;
    std::vector<float> phase_factors_;
    /// rho of the function times the phase function, for the energy cap; null without a phase
    /// function, when the cap uses the table every such BSDF shares.
    std::shared_ptr<const detail::McEwenDirectionalAlbedo> directional_albedo_;
};

} // namespace huira

#include "huira_impl/materials/bsdfs/mcewen_bsdf.ipp"
