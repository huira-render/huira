#include <utility>

#include "huira/concepts/spectral_concepts.hpp"
#include "huira/units/units.hpp"

namespace huira {
/**
 * @brief Set the focal length of the camera (in millimeters).
 * @param focal_length Focal length in millimeters
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_focal_length(units::Millimeter focal_length) const
{
    this->get_()->set_focal_length(focal_length);
}

/**
 * @brief Get the focal length of the camera (in millimeters).
 * @return units::Millimeter Focal length in millimeters
 */
template <IsSpectral TSpectral>
units::Millimeter CameraModelHandle<TSpectral>::focal_length() const
{
    return this->get_()->focal_length();
}

/**
 * @brief Set the f-stop (focal ratio) of the camera. The aperture diameter this gives is kept if
 * the focal length later changes; see CameraModel::set_fstop().
 * @param fstop F-stop value
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_fstop(float fstop) const
{
    this->get_()->set_fstop(fstop);
}

/**
 * @brief Get the f-stop (focal ratio) of the camera.
 * @return float F-stop value
 */
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::fstop() const
{
    return this->get_()->fstop();
}

/**
 * @brief Set the aperture's diameter, which is kept if the focal length changes. See
 * CameraModel::set_aperture_diameter().
 * @param diameter The aperture's diameter.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_aperture_diameter(units::Millimeter diameter) const
{
    this->get_()->set_aperture_diameter(diameter);
}

/// Get the aperture's diameter.
template <IsSpectral TSpectral>
units::Millimeter CameraModelHandle<TSpectral>::aperture_diameter() const
{
    return this->get_()->aperture_diameter();
}

/**
 * @brief Set the distortion model for the camera.
 * @tparam TDistortion Distortion model type
 * @tparam Args Constructor arguments for the distortion model
 * @param args Arguments to construct the distortion model
 */
template <IsSpectral TSpectral>
template <IsDistortion<TSpectral> TDistortion, typename... Args>
void CameraModelHandle<TSpectral>::set_distortion(Args&&... args) const
{
    this->get_()->template set_distortion<TDistortion>(std::forward<Args>(args)...);
}

/**
 * @brief Set Brown-Conrady distortion coefficients.
 * @param coeffs Brown distortion coefficients
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_brown_conrady_distortion(BrownCoefficients coeffs) const
{
    this->get_()->set_brown_conrady_distortion(coeffs);
}

/**
 * @brief Set OpenCV distortion coefficients.
 * @param coeffs OpenCV distortion coefficients
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_opencv_distortion(OpenCVCoefficients coeffs) const
{
    this->get_()->set_opencv_distortion(coeffs);
}

/**
 * @brief Set Owen distortion coefficients.
 * @param coeffs Owen distortion coefficients
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_owen_distortion(OwenCoefficients coeffs) const
{
    this->get_()->set_owen_distortion(coeffs);
}

/**
 * @brief Delete the distortion model from the camera.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::delete_distortion() const
{
    this->get_()->delete_distortion();
}

/**
 * @brief Set the sensor model for the camera.
 * @tparam TSensor Sensor model type
 * @tparam Args Constructor arguments for the sensor
 * @param args Arguments to construct the sensor
 */
template <IsSpectral TSpectral>
template <IsSensor<TSpectral> TSensor, typename... Args>
void CameraModelHandle<TSpectral>::set_sensor(Args&&... args) const
{
    this->get_()->template set_sensor<TSensor>(std::forward<Args>(args)...);
}

/**
 * @brief Configure the sensor using pixel pitch and resolution.
 *
 * This method sets the sensor resolution, pixel pitch, and principal point. It also computes the
 * intrinsics based on the new configuration.
 * @param resolution Sensor resolution
 * @param pitch_x Pixel pitch in x direction (micrometers)
 * @param pitch_y Pixel pitch in y direction (micrometers)
 * @param cx Principal point x coordinate, in the camera's pixel convention (see
 *           set_pixel_convention()). Defaults to the center of the sensor.
 * @param cy Principal point y coordinate, likewise.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::configure_sensor_from_pitch(
    const Resolution& resolution,
    units::Micrometer pitch_x,
    std::optional<units::Micrometer> pitch_y,
    std::optional<float> cx,
    std::optional<float> cy)
{
    this->get_()->configure_sensor_from_pitch(resolution, pitch_x, pitch_y, cx, cy);
}

/**
 * @brief Configure the sensor using physical size and resolution.
 *
 * This method sets the sensor resolution, physical size, and principal point. It also computes the
 * intrinsics based on the new configuration.
 * @param resolution Sensor resolution
 * @param width Sensor width in millimeters
 * @param height Sensor height in millimeters
 * @param cx Principal point x coordinate, in the camera's pixel convention (see
 *           set_pixel_convention()). Defaults to the center of the sensor.
 * @param cy Principal point y coordinate, likewise.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::configure_sensor_from_size(
    const Resolution& resolution,
    units::Millimeter width,
    std::optional<units::Millimeter> height,
    std::optional<float> cx,
    std::optional<float> cy)
{
    this->get_()->configure_sensor_from_size(resolution, width, height, cx, cy);
}

/**
 * @brief Set the intrinsic matrix for the camera. Mat3 is indexed K[column][row], so cx is
 * K[2][0]; see CameraModel::set_intrinsic_matrix().
 * @param intrinsic_matrix 3x3 intrinsic matrix
 * @param resolution Sensor resolution
 * @param anchor_focal_length Anchor focal length in millimeters
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_intrinsic_matrix(const Mat3<float>& intrinsic_matrix,
                                                        const Resolution& resolution,
                                                        units::Millimeter anchor_focal_length)
{
    this->get_()->set_intrinsic_matrix(intrinsic_matrix, resolution, anchor_focal_length);
}

/**
 * @brief Set the intrinsic parameters for the camera. See CameraModel::set_intrinsics().
 * @param fx Focal length in x direction, in pixels
 * @param fy Focal length in y direction, in pixels
 * @param cx Principal point x coordinate, in the camera's pixel convention
 * @param cy Principal point y coordinate, in the camera's pixel convention
 * @param resolution Sensor resolution
 * @param anchor_focal_length Anchor focal length in millimeters
 * @param skew Skew, in pixels; 0 for perpendicular pixel axes.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_intrinsics(float fx,
                                                  float fy,
                                                  float cx,
                                                  float cy,
                                                  const Resolution& resolution,
                                                  units::Millimeter anchor_focal_length,
                                                  float skew)
{
    this->get_()->set_intrinsics(fx, fy, cx, cy, resolution, anchor_focal_length, skew);
}

/// Get the camera matrix, in the camera's pixel convention. See CameraModel::intrinsic_matrix().
template <IsSpectral TSpectral>
Mat3<float> CameraModelHandle<TSpectral>::intrinsic_matrix() const
{
    return this->get_()->intrinsic_matrix();
}

/// Get the sensor's resolution.
template <IsSpectral TSpectral>
Resolution CameraModelHandle<TSpectral>::resolution() const
{
    return this->get_()->resolution();
}

/// Get the pixel pitch, along x and along y.
template <IsSpectral TSpectral>
std::pair<units::Micrometer, units::Micrometer> CameraModelHandle<TSpectral>::pixel_pitch() const
{
    return this->get_()->pixel_pitch();
}

/**
 * @brief Add a filter to the camera's filter wheel, and select it if it is the first. See
 * CameraModel::add_filter().
 * @param name The filter's name, unused by the wheel's other filters.
 * @param transmission The fraction of the light the filter passes, per bin, from 0 to 1.
 * @param flat The filter's flat (see flat_from_flat_field()), or none.
 * @return The filter's index, in the order added.
 */
template <IsSpectral TSpectral>
std::size_t CameraModelHandle<TSpectral>::add_filter(const std::string& name,
                                                     const TSpectral& transmission,
                                                     std::optional<Image<float>> flat) const
{
    return this->get_()->add_filter(name, transmission, std::move(flat));
}

/**
 * @brief Add a filter that passes the same fraction of the light in every bin. See
 * CameraModel::add_filter().
 * @param name The filter's name, unused by the wheel's other filters.
 * @param transmission The fraction of the light the filter passes, from 0 to 1.
 * @param flat The filter's flat (see flat_from_flat_field()), or none.
 * @return The filter's index, in the order added.
 */
template <IsSpectral TSpectral>
std::size_t CameraModelHandle<TSpectral>::add_filter(const std::string& name,
                                                     double transmission,
                                                     std::optional<Image<float>> flat) const
{
    return this->get_()->add_filter(
        name, TSpectral(static_cast<float>(transmission)), std::move(flat));
}

/// Select a filter of the filter wheel by index, in the order added. See
/// CameraModel::select_filter().
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::select_filter(std::size_t index) const
{
    this->get_()->select_filter(index);
}

/// Select a filter of the filter wheel by name. See CameraModel::select_filter().
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::select_filter(const std::string& name) const
{
    this->get_()->select_filter(name);
}

/// Replace the flat of the filter at an index, or remove it (none). See
/// CameraModel::set_filter_flat().
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_filter_flat(std::size_t index,
                                                   std::optional<Image<float>> flat) const
{
    this->get_()->set_filter_flat(index, std::move(flat));
}

/// Replace the flat of the filter with a name, or remove it (none). See
/// CameraModel::set_filter_flat().
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_filter_flat(const std::string& name,
                                                   std::optional<Image<float>> flat) const
{
    this->get_()->set_filter_flat(name, std::move(flat));
}

/// Empty the filter wheel: the camera then has a clear filter, with no flat.
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::clear_filters() const
{
    this->get_()->clear_filters();
}

/// The number of filters in the filter wheel; 0 without one.
template <IsSpectral TSpectral>
std::size_t CameraModelHandle<TSpectral>::filter_count() const
{
    return this->get_()->filter_count();
}

/// The index of the selected filter, or none if the wheel is empty.
template <IsSpectral TSpectral>
std::optional<std::size_t> CameraModelHandle<TSpectral>::selected_filter_index() const
{
    return this->get_()->selected_filter_index();
}

/// The name of the selected filter, or none if the wheel is empty.
template <IsSpectral TSpectral>
std::optional<std::string> CameraModelHandle<TSpectral>::selected_filter_name() const
{
    return this->get_()->selected_filter_name();
}

/// The name of the filter at an index.
template <IsSpectral TSpectral>
std::string CameraModelHandle<TSpectral>::filter_name(std::size_t index) const
{
    return this->get_()->filter(index).name;
}

/// The index of the filter with a name.
template <IsSpectral TSpectral>
std::size_t CameraModelHandle<TSpectral>::filter_index(const std::string& name) const
{
    return this->get_()->filter_index(name);
}

/// The transmission, per bin, of the filter at an index.
template <IsSpectral TSpectral>
TSpectral CameraModelHandle<TSpectral>::filter_transmission(std::size_t index) const
{
    return this->get_()->filter(index).transmission;
}

/// The transmission, per bin, of the filter with a name.
template <IsSpectral TSpectral>
TSpectral CameraModelHandle<TSpectral>::filter_transmission(const std::string& name) const
{
    return this->get_()->filter(name).transmission;
}

/// The flat of the filter at an index, or none if it has none.
template <IsSpectral TSpectral>
std::optional<Image<float>> CameraModelHandle<TSpectral>::filter_flat(std::size_t index) const
{
    const auto& flat = this->get_()->filter(index).flat;
    return flat ? std::optional<Image<float>>(*flat) : std::nullopt;
}

/// The flat of the filter with a name, or none if it has none.
template <IsSpectral TSpectral>
std::optional<Image<float>> CameraModelHandle<TSpectral>::filter_flat(const std::string& name) const
{
    const auto& flat = this->get_()->filter(name).flat;
    return flat ? std::optional<Image<float>>(*flat) : std::nullopt;
}

/**
 * @brief A filter's flat from a flat field taken through it: each pixel's response relative to
 * the principal point's, with the falloff the renderer gives each pixel divided out, normalized
 * to the median of a central square. See CameraModel::flat_from_flat_field().
 * @param flat_field The flat field, bias and dark subtracted, at the sensor's resolution, in any
 *        scale.
 * @param central_fraction The side of the square the result is normalized to, as a fraction of
 *        the shorter side of the sensor (5% by default).
 * @return The flat, for add_filter() or set_filter_flat().
 */
template <IsSpectral TSpectral>
Image<float> CameraModelHandle<TSpectral>::flat_from_flat_field(const Image<float>& flat_field,
                                                                float central_fraction) const
{
    return this->get_()->flat_from_flat_field(flat_field, central_fraction);
}

/**
 * @brief Set the sensor quantum efficiency.
 * @param qe Quantum efficiency value
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_quantum_efficiency(double qe) const
{
    this->set_sensor_quantum_efficiency(TSpectral(static_cast<float>(qe)));
}

/**
 * @brief Set the sensor quantum efficiency.
 * @param qe Quantum efficiency value
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_quantum_efficiency(TSpectral qe) const
{
    this->get_()->sensor_->set_quantum_efficiency(qe);
}

/**
 * @brief Set the sensor's full well capacity: the most electrons a pixel holds.
 * @param fwc Full well capacity, in e-
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_full_well_capacity(float fwc) const
{
    this->get_()->sensor_->set_full_well_capacity(fwc);
}

/**
 * @brief Turn the sensor's noise on (the default) or off: shot noise, read noise, and row and
 * column noise. Off, each pixel collects the expected number of electrons. Independent of
 * enable_sensor_imperfections(). See SensorModel::enable_noise().
 * @param noise True to simulate noise, false not to
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_sensor_noise(bool noise) const
{
    this->get_()->sensor_->enable_noise(noise);
}

/**
 * @brief Turn the sensor's imperfections on (the default) or off: the dark current (single
 * value, map and hot pixels), PRNU, the selected filter's flat, and the bias map. Off, each
 * pixel's gain is 1 and the bias is the bias level; the settings are kept. Independent of
 * enable_sensor_noise(). See SensorModel::enable_imperfections().
 * @param imperfections True to simulate imperfections, false not to
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_sensor_imperfections(bool imperfections) const
{
    this->get_()->sensor_->enable_imperfections(imperfections);
}

/**
 * @brief Set the sensor's read noise: the noise of each pixel's readout, in e- RMS.
 * @param read_noise Read noise, in e- RMS
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_read_noise(float read_noise) const
{
    this->get_()->sensor_->set_read_noise(read_noise);
}

/**
 * @brief Set the sensor's row noise: noise shared by a row's pixels, different in every readout,
 * in e- RMS. 0 by default. See SensorModel::set_row_noise().
 * @param row_noise Row noise, in e- RMS
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_row_noise(float row_noise) const
{
    this->get_()->sensor_->set_row_noise(row_noise);
}

/**
 * @brief Set the sensor's column noise: noise shared by a column's pixels, different in every
 * readout, in e- RMS. 0 by default. See SensorModel::set_column_noise().
 * @param column_noise Column noise, in e- RMS
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_column_noise(float column_noise) const
{
    this->get_()->sensor_->set_column_noise(column_noise);
}

/**
 * @brief Set the sensor's frame-transfer smear, by the time it takes to shift its image by one
 * row: every pixel of a column gains that time's worth of the light on the rest of the column.
 * 0 by default, for a sensor that does not smear. See
 * SensorModel::set_frame_transfer_row_time().
 * @param row_time The time to shift the image by one row
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_frame_transfer_row_time(units::Second row_time) const
{
    this->get_()->sensor_->set_frame_transfer_row_time(row_time);
}

/**
 * @brief Set the sensor's PRNU: the standard deviation of each pixel's gain (0.01 is 1%), a fixed
 * pattern made from the noise seed. 0 by default. See SensorModel::set_prnu().
 * @param prnu The standard deviation of each pixel's gain
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_prnu(float prnu) const
{
    this->get_()->sensor_->set_prnu(prnu);
}

/**
 * @brief Give the sensor hot pixels: a fraction of its pixels, a fixed pattern made from the
 * noise seed, that gather a dark current of their own on top of the sensor's. Off by default; a
 * fraction of 0 turns them off. See SensorModel::set_hot_pixels().
 * @param fraction The fraction of the pixels that are hot, from 0 to 1
 * @param dark_current The hot pixels' median dark current, in e-/s (above 0 with a fraction)
 * @param spread The standard deviation of the natural log of their dark currents
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_hot_pixels(float fraction,
                                                         float dark_current,
                                                         float spread) const
{
    this->get_()->sensor_->set_hot_pixels(fraction, dark_current, spread);
}

/**
 * @brief Set the sensor dark current, the same for every pixel. A dark current map, while one is
 * set, takes its place. See SensorModel::set_dark_current().
 * @param dark_current Dark current, in e-/s
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_dark_current(float dark_current) const
{
    this->get_()->sensor_->set_dark_current(dark_current);
}

/**
 * @brief Set the dark current of each pixel, in place of the one dark current for all.
 *
 * dark_current_from_master_dark() gives the map from a master dark and a master bias. See
 * SensorModel::set_dark_current_map().
 *
 * @param electrons_per_second The dark current of each pixel, in e-/s, at the sensor's
 *        resolution.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_dark_current_map(
    Image<float> electrons_per_second) const
{
    this->get_()->sensor_->set_dark_current_map(std::move(electrons_per_second));
}

/// Clear the sensor's dark current map, so that every pixel has the dark current again.
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::clear_sensor_dark_current_map() const
{
    this->get_()->sensor_->clear_dark_current_map();
}

/**
 * @brief Set the sensor bias level, the same for every pixel. An absolute bias map, while one is
 * set, takes its place; a relative one is added to it. See SensorModel::set_bias_level_dn().
 * @param bias_level Bias level, in DN
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_bias_level(float bias_level) const
{
    this->get_()->sensor_->set_bias_level_dn(bias_level);
}

/**
 * @brief Set the bias of each pixel (BiasMapKind::Absolute, the default: a master bias), or its
 * offset from the bias level (BiasMapKind::Relative). See SensorModel::set_bias_map().
 *
 * @param bias_dn The bias, or the offsets from the bias level, of each pixel, in DN, at the
 *        sensor's resolution.
 * @param kind What the values are.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_bias_map(Image<float> bias_dn, BiasMapKind kind) const
{
    this->get_()->sensor_->set_bias_map(std::move(bias_dn), kind);
}

/// Clear the sensor's bias map, so that every pixel has the bias level again.
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::clear_sensor_bias_map() const
{
    this->get_()->sensor_->clear_bias_map();
}

/**
 * @brief Set the sensor's bit depth: its ADC's, so DN run from 0 to 2^bit_depth - 1.
 * @param bit_depth Bit depth, in bits
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_bit_depth(int bit_depth) const
{
    this->get_()->sensor_->set_bit_depth(bit_depth);
}

/**
 * @brief Set the sensor conversion gain (e-/ADU).
 *
 * Sets the conversion gain of the sensor, which defines how many electrons correspond to one ADU
 * (Analog-to-Digital Unit). This affects the sensor's sensitivity and noise characteristics.  This
 * value is frequently found on sensor datasheets.  A larger value will make the resulting image
 * darker.
 *
 * @param gain Gain value
 * @throws std::runtime_error if gain is not positive or finite.
 * @see set_sensor_gain_db, set_sensor_unity_db
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_conversion_gain(float gain) const
{
    this->get_()->sensor_->set_conversion_gain(gain);
}

/**
 * @brief Set the sensor gain in decibels (dB).
 *
 * Sets the gain of the sensor in decibels, a logarithmic representation of the
 * sensor's amplification. A larger value produces a brighter image. This is the
 * convention used by most machine-vision cameras.
 *
 * The dB value maps onto the conversion gain (e-/ADU) as:
 *     conversion_gain = 10^((unity_db - gain_db) / 20)
 * so at gain_db == unity_db the conversion gain is exactly 1 e-/ADU.
 *
 * @param gain_db Gain in dB
 * @throws std::runtime_error if gain_db is not finite.
 * @see set_sensor_unity_db, set_sensor_conversion_gain
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_gain_db(float gain_db) const
{
    this->get_()->sensor_->set_gain_db(gain_db);
}

/**
 * @brief Set the reference level (in dB) for the sensor's gain-in-dB scale.
 *
 * unity_db defines where the dB scale is anchored: it is the gain_db value at
 * which the conversion gain equals exactly 1 e-/ADU (i.e. one electron maps to
 * one ADU, before bias). Changing unity_db shifts the entire dB scale without
 * altering the underlying conversion gain.
 *
 * This is useful for matching a real camera's datasheet, where "0 dB" is
 * typically defined relative to the camera's own baseline analog gain rather
 * than to 1 e-/ADU. For example, if a camera reports a conversion gain of
 * 3.16 e-/ADU at its 0 dB setting, set unity_db to 10 (since
 * 20*log10(3.16) ≈ 10) and set_sensor_gain_db(0) will then reproduce that
 * camera's 0 dB behavior.
 *
 * Defaults to 0, meaning gain_db = 0 corresponds to 1 e-/ADU.
 *
 * @param unity_db Reference level in dB
 * @throws std::runtime_error if unity_db is not finite.
 * @see set_sensor_gain_db
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_unity_db(float unity_db) const
{
    this->get_()->sensor_->set_unity_db(unity_db);
}

/**
 * @brief Set the sensor's roll about the optical axis. See CameraModel::set_sensor_roll().
 * @param angle The roll angle (any angle unit).
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_roll(units::Radian angle) const
{
    this->get_()->set_sensor_roll(angle);
}

/**
 * @brief Seed the sensor's noise, so that its frames can be reproduced.
 *
 * Setting the same seed again repeats the same sequence of frames. The seed also makes the
 * sensor's PRNU and hot pixels, so another seed gives another sensor's. Sensors get distinct
 * seeds by default. See SensorModel::set_noise_seed().
 *
 * @param seed Any value.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_sensor_noise_seed(std::uint64_t seed) const
{
    this->get_()->sensor_->set_noise_seed(seed);
}

/// Get the seed of the sensor's noise. See set_sensor_noise_seed().
template <IsSpectral TSpectral>
std::uint64_t CameraModelHandle<TSpectral>::sensor_noise_seed() const
{
    return this->get_()->sensor_->noise_seed();
}

/// Get the sensor's quantum efficiency, per spectral bin.
template <IsSpectral TSpectral>
TSpectral CameraModelHandle<TSpectral>::sensor_quantum_efficiency() const
{
    return this->get_()->sensor_->quantum_efficiency();
}

/// Get the sensor's full well capacity, in electrons.
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_full_well_capacity() const
{
    return this->get_()->sensor_->full_well_capacity();
}

/// Whether the sensor's noise is on (the default). See enable_sensor_noise().
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::sensor_noise_enabled() const
{
    return this->get_()->sensor_->noise_enabled();
}

/// Whether the sensor's imperfections are on (the default). See enable_sensor_imperfections().
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::sensor_imperfections_enabled() const
{
    return this->get_()->sensor_->imperfections_enabled();
}

/// Get the sensor's read noise, in electrons.
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_read_noise() const
{
    return this->get_()->sensor_->read_noise();
}

/// Get the sensor's row noise, in e- RMS. See set_sensor_row_noise().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_row_noise() const
{
    return this->get_()->sensor_->row_noise();
}

/// Get the sensor's column noise, in e- RMS. See set_sensor_column_noise().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_column_noise() const
{
    return this->get_()->sensor_->column_noise();
}

/// Get the time the sensor takes to shift its image by one row, 0 for one that does not smear.
/// See set_sensor_frame_transfer_row_time().
template <IsSpectral TSpectral>
units::Second CameraModelHandle<TSpectral>::sensor_frame_transfer_row_time() const
{
    return this->get_()->sensor_->frame_transfer_row_time();
}

/// Get the sensor's PRNU: the standard deviation of each pixel's gain. See set_sensor_prnu().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_prnu() const
{
    return this->get_()->sensor_->prnu();
}

/// Get each pixel's gain from the PRNU, or 1 everywhere without it.
template <IsSpectral TSpectral>
Image<float> CameraModelHandle<TSpectral>::sensor_prnu_map() const
{
    return this->get_()->sensor_->prnu_map();
}

/// Get the fraction of the sensor's pixels that are hot. See set_sensor_hot_pixels().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_hot_pixel_fraction() const
{
    return this->get_()->sensor_->hot_pixel_fraction();
}

/// Get the hot pixels' median dark current, in e-/s. See set_sensor_hot_pixels().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_hot_pixel_dark_current() const
{
    return this->get_()->sensor_->hot_pixel_dark_current();
}

/// Get the spread of the hot pixels' dark currents. See set_sensor_hot_pixels().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_hot_pixel_spread() const
{
    return this->get_()->sensor_->hot_pixel_spread();
}

/// Get each pixel's dark current as a hot pixel, in e-/s: 0 for the pixels that aren't hot.
template <IsSpectral TSpectral>
Image<float> CameraModelHandle<TSpectral>::sensor_hot_pixel_map() const
{
    return this->get_()->sensor_->hot_pixel_map();
}

/// Get the sensor's dark current, in electrons per second.
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_dark_current() const
{
    return this->get_()->sensor_->dark_current();
}

/// Whether the sensor has a dark current map. See set_sensor_dark_current_map().
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::has_sensor_dark_current_map() const
{
    return this->get_()->sensor_->has_dark_current_map();
}

/// Get the dark current of each pixel, in e-/s: the dark current map, or the dark current
/// everywhere if none is set.
template <IsSpectral TSpectral>
Image<float> CameraModelHandle<TSpectral>::sensor_dark_current_map() const
{
    return this->get_()->sensor_->dark_current_map();
}

/// Get the sensor's bias level, in digital numbers.
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_bias_level() const
{
    return this->get_()->sensor_->bias_level_dn();
}

/// Whether the sensor has a bias map. See set_sensor_bias_map().
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::has_sensor_bias_map() const
{
    return this->get_()->sensor_->has_bias_map();
}

/// What the values of the sensor's bias map are (BiasMapKind::Absolute if none is set).
template <IsSpectral TSpectral>
BiasMapKind CameraModelHandle<TSpectral>::sensor_bias_map_kind() const
{
    return this->get_()->sensor_->bias_map_kind();
}

/// Get the bias of each pixel, in DN: an absolute bias map, a relative one added to the bias
/// level, or the bias level everywhere if none is set.
template <IsSpectral TSpectral>
Image<float> CameraModelHandle<TSpectral>::sensor_bias_map() const
{
    return this->get_()->sensor_->bias_map();
}

/// Get the sensor's bit depth.
template <IsSpectral TSpectral>
int CameraModelHandle<TSpectral>::sensor_bit_depth() const
{
    return this->get_()->sensor_->bit_depth();
}

/// Get the sensor's conversion gain, in electrons per digital number.
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_conversion_gain() const
{
    return this->get_()->sensor_->conversion_gain();
}

/// Get the sensor's gain, in decibels. See set_sensor_gain_db().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_gain_db() const
{
    return this->get_()->sensor_->gain_db();
}

/// Get the gain, in decibels, at which the sensor's conversion gain is unity.
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::sensor_unity_db() const
{
    return this->get_()->sensor_->unity_db();
}

/// The sensor's roll about the optical axis. See CameraModel::set_sensor_roll().
template <IsSpectral TSpectral>
units::Radian CameraModelHandle<TSpectral>::sensor_roll() const
{
    return this->get_()->sensor_roll();
}

/// The sensor's orientation relative to the camera. See CameraModel::sensor_orientation().
template <IsSpectral TSpectral>
Rotation<double> CameraModelHandle<TSpectral>::sensor_orientation() const
{
    return this->get_()->sensor_orientation();
}

/**
 * @brief Set the aperture model for the camera.
 * @tparam TAperture Aperture model type
 * @tparam Args Constructor arguments for the aperture
 * @param args Arguments to construct the aperture
 */
template <IsSpectral TSpectral>
template <IsAperture TAperture, typename... Args>
void CameraModelHandle<TSpectral>::set_aperture(Args&&... args) const
{
    this->get_()->template set_aperture<TAperture>(std::forward<Args>(args)...);
}

/**
 * @brief Turn the aperture's diffraction pattern on (the default) or off. See
 * CameraModel::enable_diffraction().
 * @param diffraction True to turn it on, false to turn it off.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_diffraction(bool diffraction) const
{
    this->get_()->enable_diffraction(diffraction);
}

/// Whether the aperture's diffraction pattern is on (the default).
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::diffraction_enabled() const
{
    return this->get_()->diffraction_enabled();
}

/**
 * @brief Set a point spread function (PSF) in place of the aperture's diffraction pattern. See
 * CameraModel::set_psf().
 * @tparam TPSF PSF model type
 * @tparam Args Constructor arguments for the PSF
 * @param args Arguments to construct the PSF
 */
template <IsSpectral TSpectral>
template <IsPSF TPSF, typename... Args>
void CameraModelHandle<TSpectral>::set_psf(Args&&... args) const
{
    this->get_()->template set_psf<TPSF>(std::forward<Args>(args)...);
}

/**
 * @brief Set a measured (user-supplied) PSF in place of the aperture's diffraction pattern. See
 * CameraModel::set_measured_psf().
 *
 * @param data Measured PSF samples, centered on the image, taken whole.
 * @param samples_per_pixel Measurement samples per sensor pixel per axis.
 * @param sampling What the samples are: the PSF's intensity at points, or the light a pixel
 *                 centered there receives (see PSFSampling).
 * @param focus Whether the samples are a point's in focus, which the camera's focus blurs, or
 *              already hold its defocus (see PSFFocus).
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_measured_psf(const Image<TSpectral>& data,
                                                    float samples_per_pixel,
                                                    PSFSampling sampling,
                                                    PSFFocus focus) const
{
    this->get_()->set_measured_psf(data, samples_per_pixel, sampling, focus);
}

/// Remove a PSF that was set, going back to the aperture's diffraction pattern, if it is on.
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::clear_psf() const
{
    this->get_()->clear_psf();
}

/// Whether a PSF was set in place of the aperture's diffraction pattern.
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::has_set_psf() const
{
    return this->get_()->has_set_psf();
}

/**
 * @brief Set scattered light, in angles. See CameraModel::set_scatter().
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_scatter(float fraction,
                                               float slope,
                                               units::Radian shoulder_angle,
                                               std::optional<units::Radian> outer_angle) const
{
    this->get_()->set_scatter(fraction, slope, shoulder_angle, outer_angle);
}

/// Turn scattered light off (the default).
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::disable_scatter() const
{
    this->get_()->disable_scatter();
}

/// Whether scattered light is on.
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::scatter_enabled() const
{
    return this->get_()->scatter_enabled();
}

/**
 * @brief Set the veiling glare alpha value.
 * @param alpha Veiling glare alpha (0 to 1)
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_veiling_glare(float alpha) const
{
    this->get_()->set_veiling_glare(alpha);
}

/**
 * @brief Disable veiling glare effects.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::disable_veiling_glare() const
{
    this->get_()->disable_veiling_glare();
}

/**
 * @brief Choose whether the PSF and scattered light blur resolved bodies. See
 * CameraModel::enable_psf_convolution().
 * @param convolve_psf True (the default) to blur resolved bodies, false to leave them sharp.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_psf_convolution(bool convolve_psf) const
{
    this->get_()->enable_psf_convolution(convolve_psf);
}

/// Whether the PSF and scattered light blur resolved bodies (the default).
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::psf_convolution_enabled() const
{
    return this->get_()->psf_convolution_enabled();
}

/**
 * @brief The light an unresolved source puts in each pixel around it, per channel, as the
 * renderer draws it. See CameraModel::psf_image().
 */
template <IsSpectral TSpectral>
Image<TSpectral> CameraModelHandle<TSpectral>::psf_image(int radius,
                                                         float x_offset,
                                                         float y_offset,
                                                         std::optional<units::Meter> range) const
{
    return this->get_()->psf_image(radius, x_offset, y_offset, range);
}

/// The aperture's diffraction pattern alone, in focus. See CameraModel::diffraction_image().
template <IsSpectral TSpectral>
Image<TSpectral>
CameraModelHandle<TSpectral>::diffraction_image(int radius, float x_offset, float y_offset) const
{
    return this->get_()->diffraction_image(radius, x_offset, y_offset);
}

/// The scattered light alone, in focus. See CameraModel::scatter_image().
template <IsSpectral TSpectral>
Image<TSpectral>
CameraModelHandle<TSpectral>::scatter_image(int radius, float x_offset, float y_offset) const
{
    return this->get_()->scatter_image(radius, x_offset, y_offset);
}

/// The defocus blur alone, of a point at a range or a star. See CameraModel::defocus_image().
template <IsSpectral TSpectral>
Image<TSpectral> CameraModelHandle<TSpectral>::defocus_image(
    int radius, float x_offset, float y_offset, std::optional<units::Meter> range) const
{
    return this->get_()->defocus_image(radius, x_offset, y_offset, range);
}

/**
 * @brief Build everything the camera's optics need for the next render, now, so that the time
 * is not spent in the render. See CameraModel::precompute().
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::precompute() const
{
    this->get_()->precompute();
}

/**
 * @brief Whether everything the next render needs from the camera's optics is built and up to
 * date. See CameraModel::is_precomputed().
 */
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::is_precomputed() const
{
    return this->get_()->is_precomputed();
}

/**
 * @brief Choose whether a render builds an out-of-date camera itself (the default) or throws.
 * See CameraModel::enable_auto_precompute().
 * @param auto_precompute True for the render to build what is out of date, false to throw.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_auto_precompute(bool auto_precompute) const
{
    this->get_()->enable_auto_precompute(auto_precompute);
}

/// Whether a render builds an out-of-date camera itself. See enable_auto_precompute().
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::auto_precompute_enabled() const
{
    return this->get_()->auto_precompute_enabled();
}

/**
 * @brief Turn depth of field on (the default) or off. See CameraModel::enable_depth_of_field().
 * @param depth_of_field True to turn depth of field on, false to turn it off.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_depth_of_field(bool depth_of_field) const
{
    this->get_()->enable_depth_of_field(depth_of_field);
}

/// Whether depth of field is on (the default).
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::depth_of_field_enabled() const
{
    return this->get_()->depth_of_field_enabled();
}

/**
 * @brief Turn motion blur on (the default) or off. See CameraModel::enable_motion_blur().
 * @param motion_blur True to turn motion blur on, false to turn it off.
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::enable_motion_blur(bool motion_blur) const
{
    this->get_()->enable_motion_blur(motion_blur);
}

/// Whether motion blur is on (the default).
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::motion_blur_enabled() const
{
    return this->get_()->motion_blur_enabled();
}

/**
 * @brief Focus the camera at a distance.
 *
 * Positive values focus in front of the camera, infinity focuses at infinity, and negative
 * values focus past infinity. See CameraModel::set_focus_distance().
 *
 * @param focus_distance Focus distance (any length unit).
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_focus_distance(units::Meter focus_distance) const
{
    this->get_()->set_focus_distance(focus_distance);
}

/**
 * @brief Focus the camera in diopters: the reciprocal of the focus distance.
 *
 * 0 focuses at infinity and negative values focus past infinity. See
 * CameraModel::set_focus_diopters().
 *
 * @param diopters The reciprocal of the focus distance (diopters).
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_focus_diopters(units::Diopter diopters) const
{
    this->get_()->set_focus_diopters(diopters);
}

/**
 * @brief Focus the camera by the sensor's offset from the infinity-focus position.
 *
 * 0 focuses at infinity, positive values (sensor farther from the lens) focus in front of the
 * camera, and negative values focus past infinity. See CameraModel::set_focus_sensor_offset().
 *
 * @param offset Sensor offset (any length unit).
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_focus_sensor_offset(units::Micrometer offset) const
{
    this->get_()->set_focus_sensor_offset(offset);
}

/// Get the distance the camera is focused at: negative past infinity, +inf at infinity.
template <IsSpectral TSpectral>
units::Meter CameraModelHandle<TSpectral>::focus_distance() const
{
    return this->get_()->focus_distance();
}

/// Get the focus in diopters: the reciprocal of focus_distance(), 0 at infinity.
template <IsSpectral TSpectral>
units::Diopter CameraModelHandle<TSpectral>::focus_diopters() const
{
    return this->get_()->focus_diopters();
}

/// Get the focus as the sensor's offset from the infinity-focus position.
template <IsSpectral TSpectral>
units::Micrometer CameraModelHandle<TSpectral>::focus_sensor_offset() const
{
    return this->get_()->focus_sensor_offset();
}

/// The radius, in pixel widths, of the defocus blur of a point at a range, or of a star. See
/// CameraModel::defocus_blur_radius().
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::defocus_blur_radius(std::optional<units::Meter> range) const
{
    return this->get_()->defocus_blur_radius(range);
}

/**
 * @brief Set the pixel coordinate convention used for the principal point and projected
 * positions. The default is PixelConvention::opencv(). See CameraModel::set_pixel_convention().
 * @param convention The convention, e.g. PixelConvention::fits().
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::set_pixel_convention(PixelConvention convention) const
{
    this->get_()->set_pixel_convention(convention);
}

/// Get the pixel coordinate convention used for the principal point and projected positions.
template <IsSpectral TSpectral>
PixelConvention CameraModelHandle<TSpectral>::pixel_convention() const
{
    return this->get_()->pixel_convention();
}

/**
 * @brief Project a 3D point in camera coordinates onto the image plane.
 * @param point_camera_coords 3D point in camera coordinates (meters)
 * @return Pixel 2D point on the image plane, in the camera's pixel convention
 */
template <IsSpectral TSpectral>
Pixel CameraModelHandle<TSpectral>::project_point(const Vec3<float>& point_camera_coords) const
{
    return this->get_()->project_point(point_camera_coords);
}

/**
 * @brief Project a 3D point in camera coordinates onto the image plane, if it is in the field
 * of view.
 * @return The position in the camera's pixel convention, or NaN in both coordinates for a point
 *         outside the field of view.
 */
template <IsSpectral TSpectral>
Pixel CameraModelHandle<TSpectral>::try_project_point(const Vec3<float>& point_camera_coords) const
{
    return this->get_()->try_project_point(point_camera_coords);
}

/// Whether a point in camera coordinates is in the camera's field of view.
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::in_fov(const Vec3<float>& point_camera_coords) const
{
    return this->get_()->in_fov(point_camera_coords);
}

/**
 * @brief Cast a pinhole camera ray through a position on the image, in the camera's pixel
 * convention. See CameraModel::cast_ray().
 */
template <IsSpectral TSpectral>
Ray<TSpectral> CameraModelHandle<TSpectral>::cast_ray(const Pixel& pixel) const
{
    return this->get_()->cast_ray(pixel);
}

/**
 * @brief Cast a camera ray through a position on the image, sampling the aperture when depth
 * of field is on. See CameraModel::cast_ray().
 */
template <IsSpectral TSpectral>
Ray<TSpectral> CameraModelHandle<TSpectral>::cast_ray(const Pixel& pixel,
                                                      Sampler<float>& sampler) const
{
    return this->get_()->cast_ray(pixel, sampler);
}

/**
 * @brief Cast a pinhole camera ray through integer coordinates in the camera's pixel
 * convention. See CameraModel::cast_ray().
 */
template <IsSpectral TSpectral>
Ray<TSpectral> CameraModelHandle<TSpectral>::cast_ray(int x, int y) const
{
    return this->get_()->cast_ray(x, y);
}

/**
 * @brief As cast_ray(), but empty where the lens distortion has no inverse, rather than
 * throwing. See CameraModel::try_cast_ray().
 */
template <IsSpectral TSpectral>
std::optional<Ray<TSpectral>> CameraModelHandle<TSpectral>::try_cast_ray(const Pixel& pixel) const
{
    return this->get_()->try_cast_ray(pixel);
}

/**
 * @brief The power a pixel receives per unit of radiance, in m^2 sr: its solid angle times the
 * aperture area projected along the direction to its center. This is the falloff the renderer
 * gives each pixel, which flat_from_flat_field() divides out of a flat field. See
 * CameraModel::pixel_radiance_to_power().
 * @param x Pixel column.
 * @param y Pixel row, from the top.
 */
template <IsSpectral TSpectral>
float CameraModelHandle<TSpectral>::pixel_radiance_to_power(int x, int y) const
{
    return this->get_()->pixel_radiance_to_power(x, y);
}

/**
 * @brief Create a new frame buffer with the camera's resolution.
 * @return FrameBuffer<TSpectral> Frame buffer
 */
template <IsSpectral TSpectral>
FrameBuffer<TSpectral> CameraModelHandle<TSpectral>::make_frame_buffer() const
{
    return this->get_()->make_frame_buffer();
}

/**
 * @brief Set whether to use Blender's camera convention (-z forward, y up).
 * @param value True to use Blender convention
 */
template <IsSpectral TSpectral>
void CameraModelHandle<TSpectral>::use_blender_convention(bool value) const
{
    this->get_()->use_blender_convention(value);
}

/// Whether the camera uses Blender's convention (-z forward, y up).
template <IsSpectral TSpectral>
bool CameraModelHandle<TSpectral>::uses_blender_convention() const
{
    return this->get_()->uses_blender_convention();
}

/// A summary of the camera's settings, one per line. See CameraModel::describe().
template <IsSpectral TSpectral>
std::string CameraModelHandle<TSpectral>::describe() const
{
    return this->get_()->describe();
}
} // namespace huira
