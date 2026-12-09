// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#ifndef NOGGIT_LIQUIDTEXTUREMANAGER_HPP
#define NOGGIT_LIQUIDTEXTUREMANAGER_HPP

#include <noggit/ContextObject.hpp>

#include <opengl/types.hpp>

#include <external/tsl/robin_map.h>
#include <external/glm/vec2.hpp>
#include <external/glm/vec3.hpp>

#include <array>

namespace Noggit::Rendering
{
  class LiquidTextureManager
  {
  public:

    explicit LiquidTextureManager(Noggit::NoggitRenderContext context);
    LiquidTextureManager() = delete;

    static constexpr int k_slot_count = 6;

    // Client LiquidType.texture[6] / LiquidTypeXTexture OrderIndex 0-5.
    struct LiquidTextureProfile
    {
      std::array<GLuint, k_slot_count> slot {};
      std::array<unsigned, k_slot_count> slot_frames {};
      glm::vec2 anim {0.f, 0.f};
      glm::vec2 anim2 {0.f, 0.f};
      glm::vec3 param345 {0.f, 0.f, 0.f};
      int type = 0;
      unsigned material_id = 1;
      unsigned color0 = 0;
      unsigned color1 = 0;
    };

    void upload();
    void unload();

    tsl::robin_map<unsigned, LiquidTextureProfile> const& getTextureFrames() { return _texture_frames_map; };

    //! Exact liquid type profile, else id 1, else any loaded profile.
    [[nodiscard]] LiquidTextureProfile const* findProfile(unsigned liquid_type_id) const;

    //! 1x1 black array bound on unused slots so sampler[6] is always valid.
    [[nodiscard]] GLuint dummySlot() const { return _dummy_slot; }

  private:
    bool _uploaded = false;
    GLuint _dummy_slot = 0;

    tsl::robin_map<unsigned, LiquidTextureProfile> _texture_frames_map;

    Noggit::NoggitRenderContext _context;
  };

}


#endif //NOGGIT_LIQUIDTEXTUREMANAGER_HPP
