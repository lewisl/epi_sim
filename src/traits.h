#pragma once

#include "traits.h"
#include "helpers.h"
#include <array>
#include <cstdint>
#include <concepts>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <magic_enum/magic_enum.hpp>
#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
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
Traits whose name tables are defined in source and immutable after initialization

use as:

  Status person_status = UNEXPOSED;
  person_status = INFECTIOUS;    
  person_status = RECOVERED;   
*/

//
// Agegrp: fixed names with one-byte PopData storage.
//
struct Agegrp {
  uint8_t v{};
  inline static const std::vector<std::string> names{
      "unknown", "age0_19", "age20_39", "age40_59", "age60_79", "age80_up"};
  // A compile-time dimension of the progression arrays; checked at setup.
  static constexpr uint16_t count = 5;

  template <std::integral I>
  explicit Agegrp(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Agegrp value");
    }
    v = static_cast<uint8_t>(value);
  }

  Agegrp() = default;
  Agegrp(std::string name) : v(resolve_name(std::move(name))) {}

  static uint8_t resolve_name(std::string name) {
      const auto value = trait_name_to_id(names, name, true);
      if (!value) {
        throw std::invalid_argument(fmt::format("Unknown Agegrp name '{}'", name));
      }
      return *value;
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Agegrp&) const = default;
};



static_assert(sizeof(Agegrp) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Agegrp>);

// constants for Agegrp instances used in PopData and Series
inline const Agegrp UNKNOWN{"unknown"};
inline const Agegrp AGE0_19{"age0_19"};
inline const Agegrp AGE20_39{"age20_39"};
inline const Agegrp AGE40_59{"age40_59"};
inline const Agegrp AGE60_79{"age60_79"};
inline const Agegrp AGE80_UP{"age80_up"};

//
// Status: fixed names with one-byte PopData storage.
//
struct Status {
  uint8_t v{};
  inline static const std::vector<std::string> names{
      "none", "unexposed", "infectious", "recovered", "dead"};
  inline static const uint16_t count = static_cast<uint16_t>(names.size() - 1);

  Status() = default;
  template <std::integral I>
  explicit Status(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Status value");
    }
    v = static_cast<uint8_t>(value);
  }
  Status(std::string name) : v(resolve_name(std::move(name))) {}

  static uint8_t resolve_name(std::string name) {
    return trait_name_to_id(names, name, true).value_or(0);
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Status&) const = default;
};

static_assert(sizeof(Status) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Status>);

// constants for Status instances used in PopData and Series
inline const Status NONE{"none"};
inline const Status UNEXPOSED{"unexposed"};
inline const Status INFECTIOUS{"infectious"};
inline const Status RECOVERED{"recovered"};
inline const Status DEAD{"dead"};

//
// Condition: fixed names with one-byte PopData storage.
//
struct Condition {
  uint8_t v{};
  inline static const std::vector<std::string> names{
      "error", "uninfected", "nil", "mild", "sick", "severe"};
  // A compile-time dimension of the progression arrays; checked at setup.
  static constexpr uint16_t count = 5;

  Condition() = default;
  template <std::integral I>
  explicit Condition(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Condition value");
    }
    v = static_cast<uint8_t>(value);
  }
  Condition(std::string name) : v(resolve_name(std::move(name))) {}

  static uint8_t resolve_name(std::string name) {
    return trait_name_to_id(names, name, true).value_or(1);
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Condition&) const = default;
};

static_assert(sizeof(Condition) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Condition>);

// constants for Condition instances used in PopData
inline const Condition UNINFECTED{"uninfected"};
inline const Condition NIL{"nil"};
inline const Condition MILD{"mild"};
inline const Condition SICK{"sick"};
inline const Condition SEVERE{"severe"};

/* 
Vaxstatus: fixed names with one-byte PopData storage.
values: none=0, first, full, booster, exhausted
*/
struct Vaxstatus {
  uint8_t v{};
  inline static const std::vector<std::string> names{
      "none", "first", "full", "booster", "exhausted"};
  inline static const uint16_t count = static_cast<uint16_t>(names.size());

  template <std::integral I>
  explicit Vaxstatus(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Vaxstatus value");
    }
    v = static_cast<uint8_t>(value);
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Vaxstatus&) const = default;
};

static_assert(sizeof(Vaxstatus) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Vaxstatus>);

static_assert(sizeof(Vaxstatus) == sizeof(uint8_t));
static_assert(std::is_trivially_copyable_v<Vaxstatus>);

namespace Vaxstat {
  inline const Vaxstatus none{trait_name_to_id(Vaxstatus::names, "none").value()};
  inline const Vaxstatus first{trait_name_to_id(Vaxstatus::names, "first").value()};
  inline const Vaxstatus full{trait_name_to_id(Vaxstatus::names, "full").value()};
  inline const Vaxstatus booster{trait_name_to_id(Vaxstatus::names, "booster").value()};
  inline const Vaxstatus exhausted{trait_name_to_id(Vaxstatus::names, "exhausted").value()};
} // namespace Vaxstat

//
// All six progression outcomes are valid zero-based parameter indices.
// Note:  not used in PopData; not associated with any Histories vector
// Not compliant with the Trait concept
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

// do_progression maps outcomes 1..4 to Condition IDs 2..5 (nil..severe).

//
// length of time being infected, per each infection incidence
// has no string representation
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

//
// Ring
//
struct Ring {
  uint8_t v{};
  inline static std::vector<std::string> names;
  inline static uint16_t count{0};

  constexpr Ring() noexcept = default;
  explicit Ring(std::string_view name) {
    const auto value = trait_name_to_id(names, std::string{name}, true);
    if (!value || *value == 0) {
      throw std::invalid_argument(fmt::format("Unknown Ring name '{}'", name));
    }
    v = *value;
  }
  template <std::integral I>
  explicit Ring(I value) {
    if (value <= 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Ring value");
    }
    v = static_cast<uint8_t>(value);
  }
  
  constexpr Ring& operator=(uint8_t value) noexcept { v = value; return *this; }

  std::string show() const {
    if (static_cast<size_t>(v) < names.size() && !names[v].empty()) {
      return names[v];
    }
    return fmt::format("{}", static_cast<unsigned int>(v));
  }

  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Ring&) const noexcept = default;
  constexpr auto operator<=>(const Ring&) const noexcept = default;
};

//
// template for Traitday, with single member int16_t, no names array
//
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
// runtime building of trait classes
//

//
// Variant -- create instances at runtime
// this trait has history vectors and history total vectors
//
struct Variant {
  uint8_t v{};  // will take on values 0..number of variants:  effectively 1-indexed
  inline static std::vector<std::string> names;
  inline static uint16_t count{0};

  Variant() = default;
  template <std::integral I>
  explicit Variant(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Variant value");
    }
    v = static_cast<uint8_t>(value);
  }
  explicit Variant(std::string_view name) {
    const auto value = trait_name_to_id(names, std::string{name}, true);
    if (!value) {
      throw std::invalid_argument(fmt::format("Unknown Variant name '{}'", name));
    }
    v = *value;
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Variant &) const = default;
};

//
// this trait has history vectors and history total vectors
//
struct Vax {
  uint8_t v{};
  inline static std::vector<std::string> names;
  inline static uint16_t count{0};

  Vax() = default;
  template <std::integral I>
  explicit Vax(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid Vax value");
    }
    v = static_cast<uint8_t>(value);
  }
  explicit Vax(std::string_view name) {
    const auto value = trait_name_to_id(names, std::string{name}, true);
    if (!value) {
      throw std::invalid_argument(fmt::format("Unknown Vax name '{}'", name));
    }
    v = *value;
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const Vax &) const = default;
};

//
// SDCase
//
struct SDCase {
  uint8_t v{};
  inline static std::vector<std::string> names;

  SDCase() = default;
  template <std::integral I>
  explicit SDCase(I value) {
    if (value < 0 || static_cast<uintmax_t>(value) >= names.size()) {
      throw std::out_of_range("Invalid SDCase value");
    }
    v = static_cast<uint8_t>(value);
  }
  explicit SDCase(std::string_view name) {
    const auto value = trait_name_to_id(names, std::string{name}, true);
    if (!value) {
      throw std::invalid_argument(fmt::format("Unknown SDCase name '{}'", name));
    }
    v = *value;
  }

  // view into the static names table: no copy; valid while names is not modified
  std::string_view show() const noexcept {
    return v < names.size() ? std::string_view{names[v]} : std::string_view{};
  }
  constexpr operator uint8_t() const noexcept { return v; }
  constexpr bool operator==(const SDCase &) const = default;
};


//
// template for Histday, 
// members:
//      array of simulation values of type T and  
//      uint16_t count
//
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


/*
cautions for other uses of Histarray template and follow-on changes:
this way does seem a bit simpler.  it requires a change in disease_modeling for values tracked there (the static_cast) and it requires a change in the anonymous function in pop_serialize.cpp to use the trait type and the show method fot that type.  I can make the subsequent changes.   the use of the template assumes that the structure of the replaced structs are identical, but some of the other code has drifted a little.

Yes, those are the two kinds of change, and each conversion needs the same pair. Some drift to check as you convert the remaining structs:

- Element type of set(). Callers pass int or int16_t today. With T = Recovday and the others, each call needs an explicit wrap like Recovday{...}. make_well in disease_modeling.cpp is the likely one for RecovdayHist.
- latest() when empty. The long-form structs return 0, and the template returns T{}. Those are the same for Traitday, since T{} has v == 0. But any caller that does arithmetic on latest() or stores it in an int will need .v.
- render_history lambdas in pop_serialize.cpp, around lines 80, 95, 119 and 132: switch the parameter to the trait type and return .show().
- Test helpers. The generic check_scalar_history_* in test_traits.cpp already handles both element types, so RecovdayHist, TestdayHist and VaxdayHist will pass through it unchanged.
- Member drift. If any long-form struct gained an extra member or a different show() format, the template would silently drop it. Diff each one against Histarray before deleting it.


❯ I think the fixed names grouping will be able to share with the runtime registry grouping--the difference will be an extra step to set the names table using a little loader function (that doesn't read anything).

  Ran 1 shell command

Merging the two groups works, but a runtime loader for the fixed names would break the named constants:

inline const Status INFECTIOUS{"infectious"};   // traits.h:209

These constants are built from their names during static initialization, before main starts. If Status::names only gets filled when a loader runs later, resolve_name finds nothing and silently returns value_or(0). INFECTIOUS, UNEXPOSED, MILD and the rest would all equal none, with no error. Tests that use these traits without running setup first would hit the same problem.

Safer alternative: fill the table where it's declared, from the tag, instead of in a loader:

template <typename Tag>
struct NamedTrait {
  uint8_t v{};
  inline static std::vector<std::string> names = Tag::initial_names();  // {} for registry traits
  ...
};

- Fixed-name traits get a full table during static initialization, as they do today. The rule that inline variables in one header initialize in order still holds.
- Registry traits start with an empty table and get filled by the existing loaders.
- The one cost is that names stops being const for the fixed traits. A Tag::fixed flag could make the registry loaders refuse to register names for those traits.

Other differences to settle before merging:

┌────────────────────────┬─────────────────────────────────────────────┬────────────────────────────────────────────┐
│                        │          Fixed (Status and others)          │         Registry (Vax and others)          │
├────────────────────────┼─────────────────────────────────────────────┼────────────────────────────────────────────┤
│ Constructor taking a   │ implicit; an unknown name silently gives 0  │ explicit; an unknown name throws           │
│ string                 │                                             │                                            │
├────────────────────────┼─────────────────────────────────────────────┼────────────────────────────────────────────┤
│ count member           │ static const, set from names                │ Vax keeps its own mutable count, which may │
│                        │                                             │  not match names                           │
├────────────────────────┼─────────────────────────────────────────────┼────────────────────────────────────────────┤
│ Compile-time counts    │ Agegrp and Condition need them for          │ none                                       │
│                        │ progression array sizes                     │                                            │
└────────────────────────┴─────────────────────────────────────────────┴────────────────────────────────────────────┘

The implicit string constructor is what makes inline const Status INFECTIOUS{"infectious"} work. A shared template that copies the registry's explicit + throw behaviour needs a different way to build those constants, such as by number or through a consteval lookup on the tag.

Cogitated for 19s · done 10:28 PM

❯ I think I can do it.   the other Trait structs don't "know" where their names vector values come from--it's exogenous to the struct itself--it's done by the constructor call that accepts a string.  the setup code can make those calls based on the enums, by moving the enums out of those structs.

  Ran 1 shell command

That plan works if the named constants are built from the enums, not from strings. Today they look up their names at static initialization:

inline const Status INFECTIOUS{"infectious"};   // needs names already filled

Once the names are filled later by setup, that lookup finds nothing and silently gives 0. Built from the enum instead, the constant no longer depends on the names table:

enum class StatusId : uint8_t { none, unexposed, infectious, recovered, dead };
inline constexpr Status INFECTIOUS{StatusId::infectious};   // constexpr constructor, no names check

That needs one constructor taking the enum, constexpr and unchecked, separate from the integer and string constructors that do check.

Points in your favour
- All four fixed tables already use valid identifiers (age0_19, infectious, mild, booster). So magic_enum::enum_names<E>() can produce them exactly and in the same order.
- magic_enum::enum_count<E>() is constexpr, so the compile-time counts for Agegrp and Condition can come from the enum.

Risks
- show(), the string constructor and the bounds-checked integer constructor only work after the names have been loaded. Every test group that uses these traits without running setup needs the loader call, most simply in a guard like the existing VariantNamesGuard.
- Vaxstatus::count = names.size(), while Status::count = names.size() - 1. Whichever rule the template adopts, one of the two will change.
- In Condition, index 0 is "error" and 1 is "uninfected", but design/data-structures.md says 0 is "uninfected". Either the table or the doc is wrong.

Cooked for 18s · done 10:31 PM

❯ risk 1 show()--yeah, there is no difference. show is only called during serialization, long after the names have been loaded, however the names got loaded.  same as before making the change to the templated approach.
  risk 2:  Vaxstatus--the shift to using count rather than names.size() -1 was never made for this trait struct so it has to change to be consistent with the others
  risk 3:  the doc is wrong.
*/

//
// RecovdayHist
//
struct RecovdayHist {
  std::array<int16_t, 16> arr{};
  uint16_t count{};

  void set(int16_t day) {
    if (count < arr.size()) {
      arr[count] = day;
    } else {
      std::shift_left(arr.begin(), arr.end(), 1);
      arr.back() = day;
    }
    ++count;
  }

  size_t stored_count() const {
    return std::min<size_t>(count, arr.size());
  }

  int16_t latest() const {
    if (count == 0) return 0;
    return count >= arr.size() ? arr.back() : arr[zidx(count)];
  }

  std::string show() const {
    const auto entry_count = stored_count();
    if (entry_count == 0) return "";
    std::vector<int16_t> rendered(arr.begin(), arr.begin() + entry_count);
    return fmt::format("{}", fmt::join(rendered, "|"));
  }
};

//
// TestdayHist
//
struct TestdayHist {
  std::array<int16_t, 16> arr{};
  uint16_t count{};

  void set(int16_t day) {
    if (count < arr.size()) {
      arr[count] = day;
    } else {
      std::shift_left(arr.begin(), arr.end(), 1);
      arr.back() = day;
    }
    ++count;
  }

  size_t stored_count() const {
    return std::min<size_t>(count, arr.size());
  }

  int16_t latest() const {
    if (count == 0) return 0;
    return count >= arr.size() ? arr.back() : arr[zidx(count)];
  }

  std::string show() const {
    const auto entry_count = stored_count();
    if (entry_count == 0) return "";
    std::vector<int16_t> rendered(arr.begin(), arr.begin() + entry_count);
    return fmt::format("{}", fmt::join(rendered, "|"));
  }
};

//
// VaxdayHist
//
struct VaxdayHist {
  std::array<int16_t, 16> arr{};
  uint16_t count{};

  void set(int16_t day) {
    if (count < arr.size()) {
      arr[count] = day;
    } else {
      std::shift_left(arr.begin(), arr.end(), 1);
      arr.back() = day;
    }
    ++count;
  }

  size_t stored_count() const {
    return std::min<size_t>(count, arr.size());
  }

  int16_t latest() const {
    if (count == 0) return 0;
    return count >= arr.size() ? arr.back() : arr[zidx(count)];
  }

  std::string show() const {
    const auto entry_count = stored_count();
    if (entry_count == 0) return "";
    std::vector<int16_t> rendered(arr.begin(), arr.begin() + entry_count);
    return fmt::format("{}", fmt::join(rendered, "|"));
  }
};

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
