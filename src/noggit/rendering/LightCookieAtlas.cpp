// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/rendering/LightCookieAtlas.hpp>

#include <noggit/Log.h>
#include <noggit/TextureManager.h>
#include <noggit/application/NoggitApplication.hpp>

#include <opengl/context.hpp>
#include <opengl/context.inl>
#include <opengl/scoped.hpp>

#include <ClientData.hpp>
#include <Listfile.hpp>

#include <QtGui/QColor>
#include <QtGui/QImage>

#include <algorithm>
#include <cstring>

namespace Noggit::Rendering
{
  CookieLayout cookie_image_layout(int width, int height, int* face_size)
  {
    if (width <= 0 || height <= 0)
    {
      return CookieLayout::None;
    }

    if (width == height * 6)
    {
      if (face_size)
      {
        *face_size = height;
      }
      return CookieLayout::HorizontalStrip;
    }

    if (height == width * 6)
    {
      if (face_size)
      {
        *face_size = width;
      }
      return CookieLayout::VerticalStrip;
    }

    if (width % 3 == 0 && height % 2 == 0 && width / 3 == height / 2 && width / 3 > 0)
    {
      if (face_size)
      {
        *face_size = width / 3;
      }
      return CookieLayout::Grid3x2;
    }

    // 2D gobos (square or not) are copied onto every cube face so they still shade.
    if (face_size)
    {
      *face_size = std::max(width, height);
    }
    return CookieLayout::SingleFace;
  }

  bool cubemap_strip_layout(int width, int height, int* face_size, bool* horizontal)
  {
    CookieLayout const layout = cookie_image_layout(width, height, face_size);
    if (layout == CookieLayout::HorizontalStrip)
    {
      if (horizontal)
      {
        *horizontal = true;
      }
      return true;
    }
    if (layout == CookieLayout::VerticalStrip)
    {
      if (horizontal)
      {
        *horizontal = false;
      }
      return true;
    }
    return false;
  }

  bool split_light_cookie_faces(QImage const& img, std::vector<QImage>& faces, int* face_size)
  {
    faces.clear();
    int native_face = 0;
    CookieLayout const layout = cookie_image_layout(img.width(), img.height(), &native_face);
    if (layout == CookieLayout::None || native_face <= 0)
    {
      return false;
    }

    faces.reserve(6);
    switch (layout)
    {
    case CookieLayout::HorizontalStrip:
      for (int i = 0; i < 6; ++i)
      {
        faces.push_back(img.copy(i * native_face, 0, native_face, native_face));
      }
      break;
    case CookieLayout::VerticalStrip:
      for (int i = 0; i < 6; ++i)
      {
        faces.push_back(img.copy(0, i * native_face, native_face, native_face));
      }
      break;
    case CookieLayout::Grid3x2:
      for (int i = 0; i < 6; ++i)
      {
        int const x = (i % 3) * native_face;
        int const y = (i / 3) * native_face;
        faces.push_back(img.copy(x, y, native_face, native_face));
      }
      break;
    case CookieLayout::SingleFace:
      for (int i = 0; i < 6; ++i)
      {
        faces.push_back(img.copy());
      }
      break;
    default:
      return false;
    }

    if (face_size)
    {
      *face_size = native_face;
    }
    return faces.size() == 6;
  }

  namespace
  {
    constexpr int kMaxFaceSize = 256;

    void pack_rgba_image(QImage const& src, int size, std::vector<std::uint8_t>& out)
    {
      QImage img = src;
      if (img.format() != QImage::Format_RGBA8888)
      {
        img = img.convertToFormat(QImage::Format_RGBA8888);
      }
      if (img.width() != size || img.height() != size)
      {
        img = img.scaled(size, size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        if (img.format() != QImage::Format_RGBA8888)
        {
          img = img.convertToFormat(QImage::Format_RGBA8888);
        }
      }

      out.resize(static_cast<std::size_t>(size) * static_cast<std::size_t>(size) * 4u);
      for (int y = 0; y < size; ++y)
      {
        std::memcpy(out.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(size) * 4u
                   , img.constScanLine(y)
                   , static_cast<std::size_t>(size) * 4u);
      }
    }

    QImage make_white_face(int size)
    {
      QImage img(std::max(1, size), std::max(1, size), QImage::Format_RGBA8888);
      img.fill(QColor(255, 255, 255, 255));
      return img;
    }
  }

  void LightCookieAtlas::destroy_texture()
  {
    if (_texture)
    {
      gl.deleteTextures(1, &_texture);
      _texture = 0;
    }
    _face_size = 0;
    _layer_count = 0;
  }

  void LightCookieAtlas::upload()
  {
    ensure_white_atlas();
  }

  void LightCookieAtlas::unload()
  {
    destroy_texture();
    _unique_fdids.clear();
    _logged_failures.clear();
    _logged_ok.clear();
  }

  void LightCookieAtlas::ensure_white_atlas()
  {
    if (_texture && _layer_count >= 1 && _face_size >= 1)
    {
      return;
    }

    destroy_texture();
    gl.genTextures(1, &_texture);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, _texture);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BASE_LEVEL, 0);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);

    _face_size = 1;
    _layer_count = 1;
    gl.texImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 1, 1, kFacesPerCookie, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    std::vector<QImage> white(6, make_white_face(1));
    upload_layer_faces(0, 1, white);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, 0);
  }

  bool LightCookieAtlas::decode_cookie_faces(std::uint32_t fdid, std::vector<QImage>& faces, int& face_size)
  {
    faces.clear();
    face_size = 0;

    auto* app = Noggit::Application::NoggitApplication::instance();
    if (!app || !app->hasClientData() || fdid == 0)
    {
      return false;
    }

    auto* cd = app->clientData();
    auto* lf = cd ? const_cast<BlizzardArchive::Listfile::Listfile*>(cd->listfile()) : nullptr;
    BlizzardArchive::Listfile::FileKey const key(fdid, lf);

    QImage img = decode_blp_to_qimage(key);
    if (img.isNull())
    {
      if (_logged_failures.insert(fdid).second)
      {
        LogError << "Point-light cookie FileDataID " << fdid << " could not be decoded." << std::endl;
      }
      return false;
    }

    if (!split_light_cookie_faces(img, faces, &face_size) || faces.size() != 6)
    {
      if (_logged_failures.insert(fdid).second)
      {
        LogError << "Point-light cookie FileDataID " << fdid << " is " << img.width() << "x" << img.height()
                 << " (unusable cookie layout); ignored for shading." << std::endl;
      }
      faces.clear();
      return false;
    }

    if (_logged_ok.insert(fdid).second)
    {
      CookieLayout const layout = cookie_image_layout(img.width(), img.height(), nullptr);
      char const* layout_name = "2D";
      if (layout == CookieLayout::HorizontalStrip)
        layout_name = "h-strip";
      else if (layout == CookieLayout::VerticalStrip)
        layout_name = "v-strip";
      else if (layout == CookieLayout::Grid3x2)
        layout_name = "3x2";
      Log << "Point-light cookie FileDataID " << fdid << " decoded " << img.width() << "x" << img.height()
          << " (" << layout_name << ", face " << face_size << ")." << std::endl;
    }

    return true;
  }

  void LightCookieAtlas::upload_layer_faces(int layer, int face_size, std::vector<QImage> const& faces)
  {
    if (!_texture || faces.size() != 6 || layer < 0)
    {
      return;
    }

    std::vector<std::uint8_t> packed;
    for (int face = 0; face < 6; ++face)
    {
      pack_rgba_image(faces[static_cast<std::size_t>(face)], face_size, packed);
      gl.texSubImage3D(GL_TEXTURE_2D_ARRAY
                      , 0
                      , 0
                      , 0
                      , layer * kFacesPerCookie + face
                      , face_size
                      , face_size
                      , 1
                      , GL_RGBA
                      , GL_UNSIGNED_BYTE
                      , packed.data());
    }
  }

  void LightCookieAtlas::sync(std::uint32_t const* fdids, int count, int* out_layers)
  {
    count = std::clamp(count, 0, OpenGL::kMaxGpuPointLights);

    std::vector<std::uint32_t> unique;
    unique.reserve(static_cast<std::size_t>(count));
    std::vector<QImage> decoded_faces[OpenGL::kMaxGpuPointLights];
    bool decoded_ok[OpenGL::kMaxGpuPointLights]{};

    auto find_unique = [&](std::uint32_t id) -> int
    {
      for (int i = 0; i < static_cast<int>(unique.size()); ++i)
      {
        if (unique[static_cast<std::size_t>(i)] == id)
        {
          return i;
        }
      }
      return -1;
    };

    int atlas_face = 1;
    for (int i = 0; i < count; ++i)
    {
      out_layers[i] = 0;
      std::uint32_t const id = fdids[i];
      if (id == 0)
      {
        continue;
      }

      int existing = find_unique(id);
      if (existing >= 0)
      {
        continue;
      }

      int face_size = 0;
      std::vector<QImage> faces;
      if (!decode_cookie_faces(id, faces, face_size))
      {
        continue;
      }

      int const slot = static_cast<int>(unique.size());
      if (slot >= OpenGL::kMaxGpuPointLights)
      {
        break;
      }

      unique.push_back(id);
      decoded_faces[slot] = std::move(faces);
      decoded_ok[slot] = true;
      atlas_face = std::max(atlas_face, std::min(face_size, kMaxFaceSize));
    }

    for (int i = 0; i < count; ++i)
    {
      std::uint32_t const id = fdids[i];
      if (id == 0)
      {
        out_layers[i] = 0;
        continue;
      }
      int const u = find_unique(id);
      out_layers[i] = (u >= 0 && decoded_ok[u]) ? (u + 1) : 0;
    }

    bool const same = (unique == _unique_fdids) && _texture && _layer_count == static_cast<int>(unique.size()) + 1
                   && _face_size == atlas_face;
    if (same)
    {
      return;
    }

    _unique_fdids = unique;
    destroy_texture();

    int const layers = static_cast<int>(unique.size()) + 1;
    gl.genTextures(1, &_texture);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, _texture);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BASE_LEVEL, 0);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);

    _face_size = atlas_face;
    _layer_count = layers;
    gl.texImage3D(GL_TEXTURE_2D_ARRAY
                 , 0
                 , GL_RGBA8
                 , atlas_face
                 , atlas_face
                 , layers * kFacesPerCookie
                 , 0
                 , GL_RGBA
                 , GL_UNSIGNED_BYTE
                 , nullptr);

    std::vector<QImage> white(6, make_white_face(atlas_face));
    upload_layer_faces(0, atlas_face, white);

    for (int u = 0; u < static_cast<int>(unique.size()); ++u)
    {
      if (!decoded_ok[u])
      {
        continue;
      }
      upload_layer_faces(u + 1, atlas_face, decoded_faces[u]);
    }

    gl.bindTexture(GL_TEXTURE_2D_ARRAY, 0);
  }

  void LightCookieAtlas::bind(int texture_unit) const
  {
    gl.activeTexture(static_cast<GLenum>(GL_TEXTURE0 + texture_unit));
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, _texture);
    gl.activeTexture(GL_TEXTURE0);
  }
}
