#include "mammut/document.h"

namespace mammut {

Document::Document(SoundFormat format, long size, std::filesystem::path path)
    : format_(format),
      size_(size),
      data_(static_cast<size_t>(size) * static_cast<size_t>(format.channels), 0.0f),
      path_(std::move(path))
{
}

}
