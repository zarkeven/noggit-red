// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <util/sExtendableArray.hpp>

#include <cstring>

namespace util
{
  void sExtendableArray::Extend (long pAddition)
  {
    data.resize (data.size() + pAddition);
  }

  void sExtendableArray::Reserve (std::size_t capacity)
  {
    data.reserve (capacity);
  }

  void sExtendableArray::Append (unsigned long pAddition, char const* pAdditionalData)
  {
    auto const old = data.size();
    data.resize (old + pAddition);
    if (pAdditionalData && pAddition)
      std::memcpy (data.data() + old, pAdditionalData, pAddition);
  }

  void sExtendableArray::Insert (unsigned long pPosition, unsigned long pAddition)
  {
    std::vector<char> tmp (pAddition);
    data.insert (data.begin() + pPosition, tmp.begin(), tmp.end());
  }

  void sExtendableArray::Insert (unsigned long pPosition, unsigned long pAddition, const char * pAdditionalData)
  {
    data.insert (data.begin() + pPosition, pAdditionalData, pAdditionalData + pAddition);
  }

  std::vector<char> sExtendableArray::all_data() const
  {
    return data_up_to (data.size());
  }
  std::vector<char> sExtendableArray::data_up_to (std::size_t position) const
  {
    if (position > data.size())
    {
      position = data.size();
    }
    return std::vector<char> (data.begin(), data.begin() + position);
  }

  std::vector<char> sExtendableArray::take_up_to (std::size_t position)
  {
    if (position > data.size())
      position = data.size();
    data.resize (position);
    return std::move (data);
  }

  sExtendableArray::sExtendableArray(unsigned long pSize, const char *pData)
    : data (pData, pData + pSize)
  {}
}
