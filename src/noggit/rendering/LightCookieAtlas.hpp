// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <cstdint>
#include <unordered_set>
#include <vector>

#include <opengl/types.hpp>

#include <QtGui/QImage>

namespace Noggit::Rendering
{
  //! Classify a cookie BLP: 6-wide strip, 6-tall strip, 3x2 grid, or a single 2D face.
  enum class CookieLayout
  {
    None,
    HorizontalStrip,
    VerticalStrip,
    Grid3x2,
    SingleFace
  };

  CookieLayout cookie_image_layout(int width, int height, int* face_size = nullptr);
  bool cubemap_strip_layout(int width, int height, int* face_size, bool* horizontal);

  //! Split mip 0 into six cube faces. Non-strip BLPs are copied onto every face so
  //! 2D gobos still modulate lighting.
  bool split_light_cookie_faces(QImage const& img, std::vector<QImage>& faces, int* face_size);

  //! GPU atlas of point-light cookie faces for the shaded lights.
  //! Stored as a 2D array (6 slices per light) so sampling works on GL 4.1.
  //! Layer 0 is white (no cookie). Bound on texture unit 18.
  class LightCookieAtlas
  {
  public:
    static constexpr int kTextureUnit = 18;
    static constexpr int kFacesPerCookie = 6;
    static constexpr int kMaxCookieLayers = 1 + OpenGL::kMaxGpuPointLights;

    void upload();
    void unload();

    //! Rebuild when the unique successful FDID set (or face size) changes.
    //! `fdids[0..count)` matches UBO slots; 0 means no cookie.
    //! `out_layers[i]` is the atlas layer to sample (0 = white / none).
    void sync(std::uint32_t const* fdids, int count, int* out_layers);

    void bind(int texture_unit = kTextureUnit) const;

    [[nodiscard]] GLuint texture() const { return _texture; }
    [[nodiscard]] bool ready() const { return _texture != 0; }

  private:
    void destroy_texture();
    void ensure_white_atlas();
    bool decode_cookie_faces(std::uint32_t fdid, std::vector<QImage>& faces, int& face_size);
    void upload_layer_faces(int layer, int face_size, std::vector<QImage> const& faces);

    GLuint _texture = 0;
    int _face_size = 0;
    int _layer_count = 0;
    std::vector<std::uint32_t> _unique_fdids;
    std::unordered_set<std::uint32_t> _logged_failures;
    std::unordered_set<std::uint32_t> _logged_ok;
  };
}
