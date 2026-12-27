#pragma once

#include <memory>

#include "huira/concepts/spectral_concepts.hpp"
#include "huira/core/types.hpp"
#include "huira/sampling/sampler.hpp"
#include "huira/units/units.hpp"

namespace huira {

/**
 * @brief Abstract base class for optical apertures.
 *
 * Defines the interface for all aperture types: the area, which light is gathered over; sampling
 * points across it, for resolved bodies' depth of field; and the bounding radius. Unresolved
 * sources' diffraction pattern and defocus blur are those of a circular aperture of the bounding
 * radius, whatever the aperture's shape: the blur is a uniform disc (see PsfTables and GridPsf).
 *
 * @tparam TSpectral The spectral type (e.g., @ref RGB, @ref Visible8)
 */
template <IsSpectral TSpectral>
class Aperture {
  public:
    virtual ~Aperture() = default;

    virtual units::SquareMeter get_area() const = 0;
    virtual void set_area(units::SquareMeter area) = 0;

    virtual Vec2<float> sample(Sampler<float>& sample) const = 0;

    virtual units::Meter get_bounding_radius() const = 0;
};

template <typename T>
struct is_aperture : std::false_type {};

template <template <typename> class Derived, typename TSpectral>
    requires std::derived_from<Derived<TSpectral>, Aperture<TSpectral>>
struct is_aperture<Derived<TSpectral>> : std::true_type {};

template <typename T>
concept IsAperture = is_aperture<T>::value;
} // namespace huira
