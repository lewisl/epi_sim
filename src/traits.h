#pragma once

#include "helpers.h"
#include <array>
#include <cstdint>
#include <concepts>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <magic_enum/magic_enum.hpp>
#include <cstddef>
#include <fmt/base.h>
#include <fmt/format.h> // only get what I use: about 12k in the executable!
#include <fmt/ranges.h> // for printing containers like vector
#include <fmt/ostream.h> // to use ostream file handles and << >> operators
#include <vector>
#include <string>
#include <span>
#include <ranges>

/*
Note:  these are not what computer languages call type traits.  These are 
people's traits (or agents, per the epidemiology literature) in the simulation.

Most of these trait structs are used as the types of the vectors (semantically, columns)
in the PopData struct, which is an SOA (struct of arrays) pattern for building
the population table for the simulation.

The values of Traits are used in the Histories vectors for some traits important to track during the 
simulation and plot or serialize after the simulation.

Look for `using Structname = temmplate<structnametag>` to see the structs that are instantiated by the compiler.

The templates and generated structs for each template are:

NamedTrait: Agegrp, Status, Condition, Vaxstatus, Ring, Variant, Vax, SDCase

TraitDay: Sickday, Recovday, Deadday, Testday, Quarday, Vaxday

Histarray: VariantHist, VaxHist, SickdayHist, RecovdayHist, TestdayHist, VaxdayHist

And struct Duration stands alone explicitly.
*/


//
// registry of all traits by id and name
// these are all used in PopData associated with 1 column
// some are used for history vectors in Histories
//
enum class TraitID : uint8_t {
  none = 0, 
  status,
  vax,
  variant,
  ring,
  agegrp, 
  condition,
  vaxstatus,
  duration,
  sickday,
  recovday,
  deadday,
  testday,
  quarday,
  vaxday,
  sdcase,
  varianthist,
  vaxhist,
  sickdayhist,
  recovdayhist,
  testdayhist,
  vaxdayhist
};


// sentinels for traits that don't have count or names members
inline const std::vector<std::string> no_names{};
inline const uint16_t no_count = 0;
// 
// TraitEntry holds central defintions for traits that *may* be
// used as history vectors
//
struct TraitEntry {
  TraitID id;
  const std::vector<std::string> & names = no_names;
  const uint16_t & count = no_count;
};

/*
array trait_table is map to names and count lookup for all Trait classes in PopData columns to centralize access to names, count, and reverse lookups
The definition is near the top of traits.cpp.
*/
extern const std::array<
    TraitEntry, magic_enum::enum_count<TraitID>()> trait_table;

// lookups via the TraitID enum
std::string trait_lookup(TraitID id);
std::string trait_lookup(uint8_t id);
uint8_t trait_lookup(std::string str);

// lookups for trait values
std::string_view tr_val_to_string(TraitID id, uint8_t v);
uint8_t tr_val_to_id(TraitID id, std::string_view name);
uint8_t tr_val_to_id(uint8_t id, std::string_view name);

std::optional<uint8_t> trait_name_to_id(
    const std::vector<std::string>& names, const std::string& name,
    bool case_insensitive = false);
// Loaders register names; ordinary trait construction only resolves them.
void register_trait_name(std::vector<std::string>& names, const std::string& name);
void validate_fixed_trait_names();


/*
Template for NamedTrait, traits that have string names, uint8_t value v, and count.
Some are filled at compile time, some filled at runtime loaded by json parameters.
members:
    uint8_t v
    inline static std::vector<std::string> names
    static uint16_t count
*/
template <typename Tag>
struct NamedTrait {
  uint8_t v{};
  inline static std::vector<std::string> names = Tag::initial_names();
  static constexpr uint16_t dim = Tag::count;   // in Condition, Agegrp for compile time value in parameters.h
  inline static uint16_t count = Tag::count;    // runtime settable

  template <std::integral I>  // guard against creating instance out of range of names size
  explicit NamedTrait(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range(fmt::format("Invalid {} value",Tag::label));
    }
    v = static_cast<uint8_t>(value);
  }

  NamedTrait() = default;
  NamedTrait(std::string name) : v(resolve_name(std::move(name))) {}

  static uint8_t resolve_name(std::string name) {
      const auto value = trait_name_to_id(names, name, true);
      if (!value) {
        throw std::invalid_argument(fmt::format("Unknown {} name '{}'", Tag::label, name));
      }
      return *value;
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const NamedTrait&) const = default;
};


/*
Specialize the NamedTrait template for Agegrp
*/
struct AgegrpTag {
  static constexpr std::string_view label = "Agegrp";   // adds a member, optional: for error messages
  static constexpr uint16_t count = 5;                  // compile-time progression dimension
  static std::vector<std::string> initial_names() {
    return {"unknown", "age0_19", "age20_39", "age40_59", "age60_79", "age80_up"};
  }
};
using Agegrp = NamedTrait<AgegrpTag>;
template <> inline std::vector<std::string> NamedTrait<AgegrpTag>::names = AgegrpTag::initial_names(); 
// explicit specialization: makes names initialize in header order, before the
// name-based constants below (template statics otherwise init in unspecified order)

static_assert(sizeof(Agegrp) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Agegrp>);

// constants for Agegrp instances used in PopData and Series
inline const Agegrp UNKNOWN{"unknown"};
inline const Agegrp AGE0_19{"age0_19"};
inline const Agegrp AGE20_39{"age20_39"};
inline const Agegrp AGE40_59{"age40_59"};
inline const Agegrp AGE60_79{"age60_79"};
inline const Agegrp AGE80_UP{"age80_up"};


/*
Specialize the NamedTrait template for Status
*/
struct StatusTag {
  static constexpr std::string_view label = "Status";
  static constexpr uint16_t count = 4;
  static std::vector<std::string> initial_names() {
    return {"none", "unexposed", "infectious", "recovered", "dead"};
  }
};
using Status = NamedTrait<StatusTag>;
template <> inline std::vector<std::string> NamedTrait<StatusTag>::names = StatusTag::initial_names(); 

static_assert(sizeof(Status) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Status>);

// constants for Status instances used in PopData and Series
inline const Status NONE{"none"};
inline const Status UNEXPOSED{"unexposed"};
inline const Status INFECTIOUS{"infectious"};
inline const Status RECOVERED{"recovered"};
inline const Status DEAD{"dead"};

/*
Specialize the NamedTrait template for Condition
*/
struct ConditionTag {
  static constexpr std::string_view label = "Condition";
  static constexpr uint16_t count = 5;
  static std::vector<std::string> initial_names() {
    return {"error", "uninfected", "nil", "mild", "sick", "severe"};
  }
};
using Condition = NamedTrait<ConditionTag>;
template <> inline std::vector<std::string> NamedTrait<ConditionTag>::names = ConditionTag::initial_names(); 

static_assert(sizeof(Condition) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Condition>);

// constants for Condition instances used in PopData
inline const Condition UNINFECTED{"uninfected"};
inline const Condition NIL{"nil"};
inline const Condition MILD{"mild"};
inline const Condition SICK{"sick"};
inline const Condition SEVERE{"severe"};


/*
Specialize the NamedTrait template for Vaxstatus
*/
struct VaxstatusTag {
  static constexpr std::string_view label = "Vaxstatus";
  static constexpr uint16_t count = 4;
  static std::vector<std::string> initial_names() {
    return {"none", "first", "full", "booster", "exhausted"};
  }
};
using Vaxstatus = NamedTrait<VaxstatusTag>;
template <> inline std::vector<std::string> NamedTrait<VaxstatusTag>::names = VaxstatusTag::initial_names(); 

static_assert(sizeof(Vaxstatus) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Vaxstatus>);

namespace Vaxstat {
  inline const Vaxstatus none{trait_name_to_id(Vaxstatus::names, "none").value()};
  inline const Vaxstatus first{trait_name_to_id(Vaxstatus::names, "first").value()};
  inline const Vaxstatus full{trait_name_to_id(Vaxstatus::names, "full").value()};
  inline const Vaxstatus booster{trait_name_to_id(Vaxstatus::names, "booster").value()};
  inline const Vaxstatus exhausted{trait_name_to_id(Vaxstatus::names, "exhausted").value()};
} // namespace Vaxstat


/*
Used in progression to map from a condition to new condition OR status.
do_progression maps outcomes 1..4 to Condition IDs 2..5 (nil..severe).
do_progression maps outcome 0 to Status::Recovered and outcome 5 to
Status::Dead.
Note:  not used in PopData; not associated with any Histories vector
Not compliant with the Trait concept
*/
enum class Progressionmap : uint8_t {
  ToRecover = 0, ToNil, ToMild, ToSick, ToSevere, ToDead
};

namespace Progressmap {
  inline constexpr auto ToRecover = Progressionmap::ToRecover;
  inline constexpr auto ToNil = Progressionmap::ToNil;
  inline constexpr auto ToMild = Progressionmap::ToMild;
  inline constexpr auto ToSick = Progressionmap::ToSick;
  inline constexpr auto ToSevere = Progressionmap::ToSevere;
  inline constexpr auto ToDead = Progressionmap::ToDead;
}


/*
Length of time being infected, per each infection incidence.
Has no string representation.
*/
struct Duration {
  uint8_t v{};

  constexpr Duration() noexcept = default;
  explicit constexpr Duration(uint8_t value) noexcept : v(value) {}
  constexpr Duration& operator=(uint8_t value) noexcept { v = value; return *this; }

  std::string show() const {
    return fmt::format("{}", static_cast<unsigned int>(v));
  }

  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Duration&) const noexcept = default;
  constexpr auto operator<=>(const Duration&) const noexcept = default;

  constexpr Duration& operator++() {
    ++v;
    return *this;
  }

  constexpr Duration operator++(int) {
    Duration copy = *this;
    ++(*this);
    return copy;
  }

  constexpr Duration& operator+=(int rhs) {
    v = static_cast<uint8_t>(v + rhs);
    return *this;
  }

  friend constexpr Duration operator+(Duration lhs, int rhs) {
    lhs += rhs;
    return lhs;
  }
};


/*
Template for Traitday, with single member int16_t, no names array.
*/
template <typename Tag>
struct Traitday {
  int16_t v{};

  constexpr Traitday() noexcept = default;
  explicit constexpr Traitday(int16_t value) noexcept : v(value) {}
  constexpr Traitday& operator=(int16_t value) noexcept { v = value; return *this; }

  std::string show() const { return fmt::format("{}", v); }
  
  // conversion overloads
  explicit constexpr operator int16_t() const noexcept { return v; }
  explicit constexpr operator size_t()  const noexcept { return static_cast<size_t>(v); }

  // comparison operator overloads
  constexpr bool operator==(const Traitday&) const noexcept = default;
  constexpr auto operator<=>(const Traitday&) const noexcept = default;
  friend constexpr bool operator==(Traitday a, int b) noexcept { return a.v == b; }
  friend constexpr std::strong_ordering operator<=>(Traitday a, int b) noexcept { return a.v <=> b; }
};

/* use as:
using Sickday = Traitday<struct SickdayTag>;  
  
std::vector<Sickday> sv;
sv.push_back(Sickday{0});
sv.emplace_back(0);   // also works: emplace_back can call an explicit constructor  
*/
  
//
// Traitday template instances
//
using Sickday = Traitday<struct SickdayTag>;  

using Recovday = Traitday<struct RecovdayTag>;

using Deadday = Traitday<struct DeaddayTag>;

using Testday = Traitday<struct TestdayTag>;

using Quarday = Traitday<struct QuardayTag>;

using Vaxday = Traitday<struct VaxdayTag>;


//
// runtime built trait classes
//

/*
Specialize the NamedTrait template for Ring
*/
struct RingTag {
  static constexpr std::string_view label = "Ring";   // for error messages
  static constexpr uint16_t count = 0;                   // mutable
  static std::vector<std::string> initial_names() {return {};}
};
using Ring = NamedTrait<RingTag>;


/*
Specialize the NamedTrait template for Variant
*/
struct VariantTag {
  static constexpr std::string_view label = "Variant";   // for error messages
  static constexpr uint16_t count = 0;                   // mutable
  static std::vector<std::string> initial_names() {return {};}
};
using Variant = NamedTrait<VariantTag>;


/*
Specialize the NamedTrait template for Vax
*/
struct VaxTag {
  static constexpr std::string_view label = "Vax";   // for error messages
  static constexpr uint16_t count = 0;                   // mutable
  static std::vector<std::string> initial_names() {return {};}
};
using Vax = NamedTrait<VaxTag>;


/*
Specialize the NamedTrait template for SDCase
*/
struct SDCaseTag {
  static constexpr std::string_view label = "SDCase";   // for error messages
  static constexpr uint16_t count = 0;                   // mutable
  static std::vector<std::string> initial_names() {return {};}
};
using SDCase = NamedTrait<SDCaseTag>;


/*
Template for Histarray, used for traits that hold an array of simulation outcomes.
members:
     simulation values of type T array
     uint16_t count
*/
template <typename Tag, typename T> // T is Trait type of values in Histarray
struct Histarray {
  std::array<T, 16> arr{};
  uint16_t count{};

  void set(T t) {
    if (count < arr.size()) {
      arr[count] = t;
    } else {
      std::shift_left(arr.begin(), arr.end(), 1);
      arr.back() = t;
    }
    ++count;
  }

  size_t stored_count() const {
    return std::min<size_t>(count, arr.size());
  }

  T latest() const {
    if (count == 0) return T{};
    return count >= arr.size() ? arr.back() : arr[zidx(count)];
  }

  std::string show() const {
    const auto n = stored_count();
    if (n == 0) return "";
    const auto stored = std::span{arr}.first(n);
    if constexpr (requires(const T& t) { t.show(); }) {
      return fmt::format("{}", fmt::join(
          stored | std::views::transform([](const T& t) { return t.show(); }), "|"));
    } else {
      return fmt::format("{}", fmt::join(stored, "|"));  // primitive T
    }
  }
};

//
// template instances for Histarray
//
using VariantHist = Histarray<struct VariantHistTag, Variant>;

using VaxHist = Histarray<struct VaxHistTag, Vax>;

using SickdayHist = Histarray<struct SickdayHistTag, Sickday>;

using RecovdayHist = Histarray<struct RecovdayHistTag, Recovday>;

using TestdayHist = Histarray<struct TestdayHistTag, Testday>;

using VaxdayHist = Histarray<struct VaxdayHistTag, Vaxday>;



/* trait_from_string<T>(s) -- converts a string name to a trait value.
   Wrappers use their names vectors; ordinary enums use reflection directly.
   Wrappers use checked construction; Ring's zero sentinel uses its default constructor.
   Unknown input returns std::nullopt; named zero sentinels parse successfully.

   Usage:
     auto ret = trait_from_string<Agegrp>("age20_39");
     if (!ret) { // handle bad input }
     Agegrp ag = *ret;
*/
// only used in tests and cases.cpp--so, not for series
template<typename T>
std::optional<T> trait_from_string(const std::string& s) {
  if constexpr (std::is_enum_v<T>) {
    return magic_enum::enum_cast<T>(s, magic_enum::case_insensitive);
  } else {
    const auto value = trait_name_to_id(T::names, s, true);
    if (!value) return std::nullopt;
    if constexpr (std::same_as<T, Ring>) {
      if (*value == 0) return Ring{};
    }
    return T{*value};
  }
}
