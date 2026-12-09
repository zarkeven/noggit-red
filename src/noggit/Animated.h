// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once
#include <noggit/ModelHeaders.h>
#include <math/interpolation.hpp>
#include <cassert>
#include <cstdint>
#include <map>
#include <vector>
#include <memory>
#include <type_traits>
#include <glm/gtc/quaternion.hpp>
#include <glm/ext/quaternion_common.hpp>
#include <ClientFile.hpp>

namespace Animation
{
  using M2AnimFileList = std::vector<std::unique_ptr<BlizzardArchive::ClientFile>>;
  namespace Interpolation
  {
    //! \todo C++0x: Change namespace to "enum class Type : int16_t", remove typedef.
    namespace Type
    {
      typedef int16_t Type_t;
      enum
      {
        NONE,
        LINEAR,
        HERMITE
      };
    }
  }

  template<class FROM, class TO>
  struct Conversion
  {
    inline TO operator()(const FROM& value)
    {
      return TO(value);
    }
  };

  template<>
  inline glm::quat Conversion<packed_quaternion, glm::quat>::operator()(const packed_quaternion& value)
  {
    //! \todo Check if this is really correct.
    return glm::quat(
      static_cast<float>((value.w > 0 ? value.w - 32767 : value.w + 32767) / 32767.0f),
      static_cast<float>((value.x > 0 ? value.x - 32767 : value.x + 32767) / 32767.0f),
      static_cast<float>((value.y > 0 ? value.y - 32767 : value.y + 32767) / 32767.0f),
      static_cast<float>((value.z > 0 ? value.z - 32767 : value.z + 32767) / 32767.0f));
  }

  template<>
  inline float Conversion<int16_t, float>::operator()(const int16_t& value)
  {
    return value / 32767.0f;
  }

  //! \note AnimatedType is the type of data getting animated.
  //! \note DataType is the type of data stored.
  //! \note The conversion from DataType to AnimatedType is done via Animation::Conversion.
  template<class AnimatedType, class DataType = AnimatedType>
  class M2Value
  {
  private:
    typedef uint32_t TimestampType;
    typedef uint32_t AnimationIdType;

    typedef std::vector<AnimatedType> AnimatedTypeVectorType;
    typedef std::vector<TimestampType> TimestampTypeVectorType;

    Animation::Conversion<DataType, AnimatedType> _conversion;

    static const int32_t NO_GLOBAL_SEQUENCE = -1;
    int32_t _globalSequenceID;
    int32_t* _globalSequences;

    Animation::Interpolation::Type::Type_t _interpolationType;

    std::map<AnimationIdType, TimestampTypeVectorType> times;
    std::map<AnimationIdType, AnimatedTypeVectorType> data;

    // for nonlinear interpolations:
    std::map<AnimationIdType, AnimatedTypeVectorType> in;
    std::map<AnimationIdType, AnimatedTypeVectorType> out;

  public:
    bool has_keys(AnimationIdType anim) const
    {
      auto const it = data.find(anim);
      return it != data.end() && !it->second.empty();
    }

    //! WotLK+ tracks are per-sequence. A timeline with only slot 0 (static
    //! RGB on itk_lightning, etc.) is used for every sequence; missing slots
    //! fall back to 0 rather than evaluating as "no keys".
    AnimationIdType resolve_track_sequence(AnimationIdType anim) const
    {
      if (has_keys(anim))
      {
        return anim;
      }
      if (anim != AnimationIdType() && has_keys(AnimationIdType()))
      {
        return AnimationIdType();
      }
      return anim;
    }

    bool uses(AnimationIdType anim)
    {
      if (_globalSequenceID != NO_GLOBAL_SEQUENCE)
      {
        anim = AnimationIdType();
      }

      return has_keys(resolve_track_sequence(anim));
    }

    AnimatedType getValue (AnimationIdType anim, TimestampType time, int animtime)
    {
      if (_globalSequenceID != NO_GLOBAL_SEQUENCE)
      {
        // wowdev: duration 0 means the global clock does not wrap. Using t=0
        // froze UV scrolls (waterfalls) whose loop timestamp is 0.
        int32_t const loop = _globalSequences[_globalSequenceID];
        if (loop > 0)
        {
          time = static_cast<TimestampType>(animtime % loop);
        }
        else
        {
          time = static_cast<TimestampType>(animtime);
        }
        anim = AnimationIdType();
      }
      else
      {
        anim = resolve_track_sequence(anim);
      }

      TimestampTypeVectorType& timestampVector = times[anim];
      AnimatedTypeVectorType& dataVector = data[anim];
      AnimatedTypeVectorType& inVector = in[anim];
      AnimatedTypeVectorType& outVector = out[anim];

      if (dataVector.empty())
      {
        return AnimatedType();
      }

      AnimatedType result = dataVector[0];

      if (!timestampVector.empty())
      {
        TimestampType max_time = timestampVector.back();
        if (max_time > 0)
        {
          time %= max_time;
        }
        else
        {
          time = TimestampType();
        }

        size_t pos = 0;
        for (size_t i = 0; i < timestampVector.size() - 1; ++i)
        {
          if (time >= timestampVector[i] && time < timestampVector[i + 1])
          {
            pos = i;
            break;
          }
        }

        if (pos == timestampVector.size() - 1 || _interpolationType == Animation::Interpolation::Type::NONE)
        {
          result = dataVector[pos];
        }
        else
        {

          TimestampType t1 = timestampVector[pos];
          TimestampType t2 = timestampVector[pos + 1];
          const float percentage = (time - t1) / static_cast<float>(t2 - t1);

          switch (_interpolationType)
          {
          case Animation::Interpolation::Type::LINEAR:
          {
            //result = math::interpolation::linear (percentage, dataVector[pos], dataVector[pos + 1]);
            if constexpr (std::is_same_v<AnimatedType, glm::quat>)
            {
              result = glm::slerp(dataVector[pos], dataVector[pos + 1], percentage);
            }
            else
            {
              result = glm::mix(dataVector[pos], dataVector[pos + 1], percentage);
            }
           
          }
            break;

          case Animation::Interpolation::Type::HERMITE:
          {
            result = math::interpolation::hermite(percentage, dataVector[pos], dataVector[pos + 1], inVector[pos], outVector[pos]);
          }
            break;
          }
        }
      }

      return result;
    }

    template<typename T>
    static T const* try_get_array(BlizzardArchive::ClientFile const& f
                                , std::uint32_t ofs
                                , std::uint32_t count
                                , std::uint32_t elems_per_entry = 1)
    {
      if (count == 0 || elems_per_entry == 0)
      {
        return nullptr;
      }
      std::uint64_t const bytes = static_cast<std::uint64_t>(count) * elems_per_entry * sizeof(T);
      if (ofs > f.getSize() || bytes > f.getSize() - ofs)
      {
        return nullptr;
      }
      return f.get<T>(ofs);
    }

    //! wowlib AnimCache::sequence_base: a non-null animation_files[j] is the
    //! exclusive source for that sequence (AFM2/AFSB window). Empty/missing
    //! windows stay empty — never fall back to the M2 with .anim-relative
    //! offsets (that painted FX as frozen solid cards).
    M2Value (const AnimationBlock& animationBlock
             , const BlizzardArchive::ClientFile& file
             , int32_t* globalSequences
             , const M2AnimFileList& animation_files = M2AnimFileList())
    {
      assert(animationBlock.nTimes == animationBlock.nKeys);

      _interpolationType = animationBlock.type;

      _globalSequences = globalSequences;
      _globalSequenceID = animationBlock.seq;
      if (_globalSequenceID != NO_GLOBAL_SEQUENCE)
      {
        assert(_globalSequences && "Animation said to have global sequence, but pointer to global sequence data is nullptr");
      }

      if (animationBlock.nTimes == 0)
      {
        return;
      }

      AnimationBlockHeader const* timestampHeaders = try_get_array<AnimationBlockHeader>(
        file, animationBlock.ofsTimes, animationBlock.nTimes);
      AnimationBlockHeader const* keyHeaders = try_get_array<AnimationBlockHeader>(
        file, animationBlock.ofsKeys, animationBlock.nKeys);
      if (!timestampHeaders || !keyHeaders)
      {
        return;
      }

      auto sequence_source = [&](std::uint32_t j) -> BlizzardArchive::ClientFile const*
      {
        if (j < animation_files.size() && animation_files[j])
        {
          return animation_files[j].get();
        }
        return &file;
      };

      for (std::uint32_t j = 0; j < animationBlock.nTimes; ++j)
      {
        BlizzardArchive::ClientFile const* src = sequence_source(j);
        TimestampType const* timestamps = try_get_array<TimestampType>(
          *src, timestampHeaders[j].ofsEntries, timestampHeaders[j].nEntries);
        if (!timestamps)
        {
          continue;
        }
        for (std::uint32_t i = 0; i < timestampHeaders[j].nEntries; ++i)
        {
          times[j].push_back(timestamps[i]);
        }
      }

      std::uint32_t const key_stride =
        (_interpolationType == Animation::Interpolation::Type::HERMITE) ? 3u : 1u;

      for (std::uint32_t j = 0; j < animationBlock.nKeys; ++j)
      {
        BlizzardArchive::ClientFile const* src = sequence_source(j);
        DataType const* keys = try_get_array<DataType>(
          *src, keyHeaders[j].ofsEntries, keyHeaders[j].nEntries, key_stride);
        if (!keys)
        {
          continue;
        }

        switch (_interpolationType)
        {
        case Animation::Interpolation::Type::NONE:
        case Animation::Interpolation::Type::LINEAR:
          for (std::uint32_t i = 0; i < keyHeaders[j].nEntries; ++i)
          {
            data[j].push_back(_conversion(keys[i]));
          }
          break;

        case Animation::Interpolation::Type::HERMITE:
          for (std::uint32_t i = 0; i < keyHeaders[j].nEntries; ++i)
          {
            data[j].push_back(_conversion(keys[i * 3]));
            in[j].push_back(_conversion(keys[i * 3 + 1]));
            out[j].push_back(_conversion(keys[i * 3 + 2]));
          }
          break;
        }
      }
    }

    void apply(AnimatedType function(const AnimatedType))
    {
      switch (_interpolationType)
      {
      case Animation::Interpolation::Type::NONE:
      case Animation::Interpolation::Type::LINEAR:
        for (std::uint32_t i = 0; i < data.size(); ++i)
        {
          for (std::uint32_t j = 0; j < data[i].size(); ++j)
          {
            data[i][j] = function(data[i][j]);
          }
        }
        break;

      case Animation::Interpolation::Type::HERMITE:
        for (std::uint32_t i = 0; i < data.size(); ++i)
        {
          for (std::uint32_t j = 0; j < data[i].size(); ++j)
          {
            data[i][j] = function(data[i][j]);
            in[i][j] = function(in[i][j]);
            out[i][j] = function(out[i][j]);
          }
        }
        break;
      }
    }
  };
};
