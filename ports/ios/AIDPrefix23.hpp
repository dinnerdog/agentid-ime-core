// Portable CDP22 controller. Use from one serial lane. The read-only
// model, vocabulary and slot mappings must outlive their respective engines.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <functional>
namespace aid_prefix23 {
using Text = std::u16string;
struct Slice {const void *bytes; size_t size;};
struct Offer {Text word; std::string spelling; bool held=false; bool shared=false;};
struct Slot {
    struct Impl;
    std::unique_ptr<Impl> p;
    explicit Slot(Slice data);
    ~Slot();
    Offer suggest(const Text& ctx,const std::string& keys,const Text& first,
                  const Text& second,bool sensitive=false) const;
    int verify()const;
};
}
